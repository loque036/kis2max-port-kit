/*
 * audio.primary.mt6572: hands the stock MediaTek audio HAL to Nougat's AudioFlinger.
 *
 * The Kis's real audio HAL is the KitKat blob /system/lib/libaudio.primary.default.so. It registers
 * itself as hardware module id "libaudio" (MediaTek's KitKat framework asked for that), but Nougat
 * looks up "audio" and refuses a module whose id does not match. This module has the right id and
 * passes open() straight through to the blob's own module, so the blob does all the work.
 */
#define LOG_TAG "audio_shim"

#include <dlfcn.h>
#include <errno.h>
#include <string.h>

#include <cutils/log.h>
#include <hardware/audio.h>
#include <hardware/hardware.h>

#define REAL_HAL "/system/lib/libaudio.primary.default.so"

static struct hw_module_t *real_module;

static int shim_open(const struct hw_module_t *module, const char *name, struct hw_device_t **device)
{
    (void)module;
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
        ALOGI("using %s (%s, id %s)", REAL_HAL, real_module->name, real_module->id);
    }
    return real_module->methods->open(real_module, name, device);
}

static struct hw_module_methods_t shim_methods = {
    .open = shim_open,
};

struct audio_module HAL_MODULE_INFO_SYM = {
    .common = {
        .tag = HARDWARE_MODULE_TAG,
        .module_api_version = AUDIO_MODULE_API_VERSION_0_1,
        .hal_api_version = HARDWARE_HAL_API_VERSION,
        .id = AUDIO_HARDWARE_MODULE_ID,
        .name = "MT6572 audio HAL shim",
        .author = "kis2max",
        .methods = &shim_methods,
    },
};
