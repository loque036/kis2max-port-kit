/*
 * Minimal vendor Wi-Fi HAL for the MT6572 built-in Wi-Fi (KitKat kernel).
 *
 * The KitKat-era MediaTek driver offers no vendor HAL (no gscan, RTT,
 * logger, ...), but android.hardware.wifi@1.0-service refuses to start
 * without a function table. This fills in just what the service needs to
 * bring up the chip and find wlan0: a global handle, an event loop that
 * ends on cleanup, the interface list and an empty feature set. Every
 * other entry keeps its "not supported" stub; scanning and connecting go
 * through wpa_supplicant (nl80211) as usual.
 */

#include <dirent.h>
#include <net/if.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#include "hardware_legacy/wifi_hal.h"

struct wifi_info {
    pthread_mutex_t lock;
    pthread_cond_t cond;
    bool cleanup;
    wifi_cleaned_up_handler cleaned_up_handler;
};

struct wifi_interface_info {
    char name[IFNAMSIZ + 1];
    wifi_handle handle;
};

#define MAX_IFACES 16

/* Interface handles stay valid for the life of the process: the service
 * keeps the pointers it got from wifi_get_ifaces(). */
static pthread_mutex_t g_iface_lock = PTHREAD_MUTEX_INITIALIZER;
static wifi_interface_info g_ifaces[MAX_IFACES];
static wifi_interface_handle g_iface_list[MAX_IFACES];
static int g_num_ifaces;

static wifi_error mt_initialize(wifi_handle *handle) {
    if (!handle) return WIFI_ERROR_INVALID_ARGS;
    wifi_info *info = static_cast<wifi_info *>(calloc(1, sizeof(wifi_info)));
    if (!info) return WIFI_ERROR_OUT_OF_MEMORY;
    pthread_mutex_init(&info->lock, nullptr);
    pthread_cond_init(&info->cond, nullptr);
    *handle = info;
    return WIFI_SUCCESS;
}

static void mt_cleanup(wifi_handle handle, wifi_cleaned_up_handler handler) {
    if (!handle) return;
    pthread_mutex_lock(&handle->lock);
    handle->cleaned_up_handler = handler;
    handle->cleanup = true;
    pthread_cond_broadcast(&handle->cond);
    pthread_mutex_unlock(&handle->lock);
}

/* Runs on the service's event-loop thread until wifi_cleanup(). */
static void mt_event_loop(wifi_handle handle) {
    if (!handle) return;
    pthread_mutex_lock(&handle->lock);
    while (!handle->cleanup) pthread_cond_wait(&handle->cond, &handle->lock);
    wifi_cleaned_up_handler handler = handle->cleaned_up_handler;
    pthread_mutex_unlock(&handle->lock);

    if (handler) handler(handle);

    pthread_mutex_lock(&g_iface_lock);
    for (int i = 0; i < g_num_ifaces; i++) {
        if (g_ifaces[i].handle == handle) g_ifaces[i].handle = nullptr;
    }
    pthread_mutex_unlock(&g_iface_lock);

    pthread_cond_destroy(&handle->cond);
    pthread_mutex_destroy(&handle->lock);
    free(handle);
}

static wifi_error mt_get_ifaces(wifi_handle handle, int *num_ifaces,
                                wifi_interface_handle **ifaces) {
    if (!handle || !num_ifaces || !ifaces) return WIFI_ERROR_INVALID_ARGS;

    DIR *dir = opendir("/sys/class/net");
    if (!dir) return WIFI_ERROR_UNKNOWN;

    pthread_mutex_lock(&g_iface_lock);
    int n = 0;
    struct dirent *de;
    while ((de = readdir(dir)) != nullptr && n < MAX_IFACES) {
        if (de->d_name[0] == '.' || strcmp(de->d_name, "lo") == 0) continue;
        if (strlen(de->d_name) > IFNAMSIZ) continue;

        int slot = -1;
        for (int i = 0; i < g_num_ifaces; i++) {
            if (strcmp(g_ifaces[i].name, de->d_name) == 0) {
                slot = i;
                break;
            }
        }
        if (slot < 0) {
            if (g_num_ifaces >= MAX_IFACES) continue;
            slot = g_num_ifaces++;
            strncpy(g_ifaces[slot].name, de->d_name, IFNAMSIZ);
            g_ifaces[slot].name[IFNAMSIZ] = '\0';
        }
        g_ifaces[slot].handle = handle;
        g_iface_list[n++] = &g_ifaces[slot];
    }
    closedir(dir);

    *num_ifaces = n;
    *ifaces = g_iface_list;
    pthread_mutex_unlock(&g_iface_lock);
    return WIFI_SUCCESS;
}

static wifi_error mt_get_iface_name(wifi_interface_handle iface, char *name,
                                    size_t size) {
    if (!iface || !name || size == 0) return WIFI_ERROR_INVALID_ARGS;
    strncpy(name, iface->name, size - 1);
    name[size - 1] = '\0';
    return WIFI_SUCCESS;
}

static wifi_error mt_get_supported_feature_set(wifi_interface_handle iface,
                                               feature_set *set) {
    if (!set) return WIFI_ERROR_INVALID_ARGS;
    *set = 0;
    return WIFI_SUCCESS;
}

static wifi_error mt_get_logger_supported_feature_set(
        wifi_interface_handle iface, unsigned int *support) {
    if (!support) return WIFI_ERROR_INVALID_ARGS;
    *support = 0;
    return WIFI_SUCCESS;
}

static wifi_error copy_string(const char *s, char *buffer, int buffer_size) {
    if (!buffer || buffer_size <= 0) return WIFI_ERROR_INVALID_ARGS;
    strncpy(buffer, s, buffer_size - 1);
    buffer[buffer_size - 1] = '\0';
    return WIFI_SUCCESS;
}

static wifi_error mt_get_driver_version(wifi_interface_handle iface,
                                        char *buffer, int buffer_size) {
    return copy_string("mt6572-wmt", buffer, buffer_size);
}

static wifi_error mt_get_firmware_version(wifi_interface_handle iface,
                                          char *buffer, int buffer_size) {
    return copy_string("unknown", buffer, buffer_size);
}

wifi_error init_wifi_vendor_hal_func_table(wifi_hal_fn *fn) {
    if (!fn) return WIFI_ERROR_UNKNOWN;
    fn->wifi_initialize = mt_initialize;
    fn->wifi_cleanup = mt_cleanup;
    fn->wifi_event_loop = mt_event_loop;
    fn->wifi_get_ifaces = mt_get_ifaces;
    fn->wifi_get_iface_name = mt_get_iface_name;
    fn->wifi_get_supported_feature_set = mt_get_supported_feature_set;
    fn->wifi_get_logger_supported_feature_set =
            mt_get_logger_supported_feature_set;
    fn->wifi_get_driver_version = mt_get_driver_version;
    fn->wifi_get_firmware_version = mt_get_firmware_version;
    return WIFI_SUCCESS;
}
