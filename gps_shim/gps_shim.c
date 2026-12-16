/*
 * gps.mt6572: hands the stock MediaTek GPS HAL to Nougat's GnssLocationProvider.
 *
 * The Kis's GPS HAL is the KitKat blob /system/lib/hw/gps.default.so. MediaTek built it against
 * their own gps.h, whose GpsCallbacks has an extra member: an AT-command test callback after
 * nmea_cb. Every callback after it sits one slot later than in AOSP:
 *
 *   offset   AOSP                    MediaTek KitKat
 *     20     set_capabilities_cb     test_cb
 *     24     acquire_wakelock_cb     set_capabilities_cb
 *     28     release_wakelock_cb     acquire_wakelock_cb
 *     32     create_thread_cb        release_wakelock_cb
 *     36     request_utc_time_cb     create_thread_cb
 *     40     -                       request_utc_time_cb
 *
 * Given AOSP callbacks, the blob's init() calls request_utc_time_cb as if it created its worker
 * thread, then waits forever for that thread to say it is ready. That blocks system_server's
 * background thread, and GnssLocationProvider's wake lock is never released, so the phone never
 * sleeps. This module wraps the blob and gives init() the callbacks in MediaTek's order.
 * The GpsInterface itself matches AOSP for every call Nougat makes (MediaTek only appends three
 * test calls after get_extension), and the only extension, gps-xtra, uses AOSP's layout.
 */
#define LOG_TAG "gps_shim"

#include <dlfcn.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <cutils/log.h>
#include <hardware/gps.h>
#include <hardware/hardware.h>

#define REAL_HAL "/system/lib/hw/gps.default.so"
static const char *const hal_sockets[] = { "/data/server", "/data/misc/codec_sock" };

typedef void (*mtk_gps_test_callback)(void *result);

typedef struct {
    size_t size;
    gps_location_callback location_cb;
    gps_status_callback status_cb;
    gps_sv_status_callback sv_status_cb;
    gps_nmea_callback nmea_cb;
    mtk_gps_test_callback test_cb;
    gps_set_capabilities set_capabilities_cb;
    gps_acquire_wakelock acquire_wakelock_cb;
    gps_release_wakelock release_wakelock_cb;
    gps_create_thread create_thread_cb;
    gps_request_utc_time request_utc_time_cb;
} MtkGpsCallbacks;

static struct hw_module_t *real_module;
static const GpsInterface *real_iface;
static GpsInterface shim_iface;
static MtkGpsCallbacks mtk_callbacks;

static void shim_test_cb(void *result)
{
    (void)result;
}

static int shim_init(GpsCallbacks *callbacks)
{
    memset(&mtk_callbacks, 0, sizeof(mtk_callbacks));
    mtk_callbacks.size = sizeof(mtk_callbacks);
    mtk_callbacks.location_cb = callbacks->location_cb;
    mtk_callbacks.status_cb = callbacks->status_cb;
    mtk_callbacks.sv_status_cb = callbacks->sv_status_cb;
    mtk_callbacks.nmea_cb = callbacks->nmea_cb;
    mtk_callbacks.test_cb = shim_test_cb;
    mtk_callbacks.set_capabilities_cb = callbacks->set_capabilities_cb;
    mtk_callbacks.acquire_wakelock_cb = callbacks->acquire_wakelock_cb;
    mtk_callbacks.release_wakelock_cb = callbacks->release_wakelock_cb;
    mtk_callbacks.create_thread_cb = callbacks->create_thread_cb;
    mtk_callbacks.request_utc_time_cb = callbacks->request_utc_time_cb;
    /*
     * The blob binds Unix sockets at fixed paths without removing stale ones first. Its worker
     * thread exits when bind fails with EADDRINUSE, and init() then waits forever for it:
     * system_server's watchdog kills it every minute (black screen). On Oreo the HAL lives in
     * the gnss service, which outlives system_server, so a file from an earlier run is always
     * there. init.mt6572.rc also removes them at boot: one left by system (KitKat, Nougat) in
     * sticky /data/misc cannot be removed by the gps user.
     */
    for (size_t i = 0; i < sizeof(hal_sockets) / sizeof(hal_sockets[0]); i++) {
        if (unlink(hal_sockets[i]) && errno != ENOENT)
            ALOGW("unlink %s: %s", hal_sockets[i], strerror(errno));
    }
    int ret = real_iface->init((GpsCallbacks *)&mtk_callbacks);
    ALOGI("init: %d", ret);
    return ret;
}

static const GpsInterface *shim_get_gps_interface(struct gps_device_t *dev)
{
    struct gps_device_t *real_dev = (struct gps_device_t *)dev->common.reserved[0];
    if (!real_iface) {
        real_iface = real_dev->get_gps_interface(real_dev);
        if (!real_iface)
            return NULL;
        /* Copy only the AOSP part: the blob's table is larger (size 52). */
        memcpy(&shim_iface, real_iface, sizeof(shim_iface));
        shim_iface.size = sizeof(shim_iface);
        shim_iface.init = shim_init;
    }
    return &shim_iface;
}

static int shim_close(struct hw_device_t *device)
{
    struct gps_device_t *dev = (struct gps_device_t *)device;
    struct hw_device_t *real_dev = (struct hw_device_t *)dev->common.reserved[0];
    if (real_dev && real_dev->close)
        real_dev->close(real_dev);
    free(dev);
    return 0;
}

static int shim_open(const struct hw_module_t *module, const char *name, struct hw_device_t **device)
{
    if (!real_module) {
        void *handle = dlopen(REAL_HAL, RTLD_NOW);
        if (!handle) {
            ALOGE("dlopen %s failed: %s", REAL_HAL, dlerror());
            return -EINVAL;
        }
        real_module = (struct hw_module_t *)dlsym(handle, HAL_MODULE_INFO_SYM_AS_STR);
        if (!real_module || !real_module->methods || !real_module->methods->open) {
            ALOGE("%s has no usable %s", REAL_HAL, HAL_MODULE_INFO_SYM_AS_STR);
            real_module = NULL;
            dlclose(handle);
            return -EINVAL;
        }
        real_module->dso = handle;
    }

    struct hw_device_t *real_dev = NULL;
    int ret = real_module->methods->open(real_module, name, &real_dev);
    if (ret || !real_dev)
        return ret ? ret : -EINVAL;

    struct gps_device_t *dev = calloc(1, sizeof(*dev));
    if (!dev) {
        if (real_dev->close)
            real_dev->close(real_dev);
        return -ENOMEM;
    }
    dev->common.tag = HARDWARE_DEVICE_TAG;
    dev->common.version = real_dev->version;
    dev->common.module = (struct hw_module_t *)module;
    dev->common.close = shim_close;
    dev->common.reserved[0] = (uint32_t)real_dev;
    dev->get_gps_interface = shim_get_gps_interface;
    *device = &dev->common;
    ALOGI("using %s", REAL_HAL);
    return 0;
}

static struct hw_module_methods_t shim_methods = {
    .open = shim_open,
};

struct hw_module_t HAL_MODULE_INFO_SYM = {
    .tag = HARDWARE_MODULE_TAG,
    .module_api_version = 1,
    .hal_api_version = 0,
    .id = GPS_HARDWARE_MODULE_ID,
    .name = "MediaTek KitKat GPS HAL shim",
    .author = "kis2max-port-kit",
    .methods = &shim_methods,
};
