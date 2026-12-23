/*
 * Sensors HAL 1.3 on top of the stock KitKat MediaTek HAL (sensors.default.so, device version 0).
 *
 * Android 8.1 aborts on sensors HALs older than 1.3. hw_get_module() finds this library first
 * (sensors.<ro.hardware>), it opens the stock one and adds what 1.3 needs: batch(), flush() with its
 * "flush complete" event, and the newer sensor_t fields (string type, reporting mode, wake-up flag).
 *
 * If the stock HAL cannot be opened there are simply no sensors: the framework waits for this
 * service at boot, so it must always come up.
 */
#define LOG_TAG "sensors_shim"
#include <dlfcn.h>
#include <errno.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include <hardware/hardware.h>
#include <hardware/sensors.h>
#include <log/log.h>

#define STOCK_HAL "/system/lib/hw/sensors.default.so"
#define MAX_SENSORS 16
#define QUEUE_SIZE 256
#define READ_BATCH 16

static struct sensors_module_t *stock_module;
static struct sensors_poll_device_t *stock_dev;
static struct sensor_t sensors[MAX_SENSORS];
static int64_t periods[MAX_SENSORS];
static bool active[MAX_SENSORS];
static int num_sensors;

static pthread_mutex_t list_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t ctl_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t q_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t q_data = PTHREAD_COND_INITIALIZER;
static pthread_cond_t q_space = PTHREAD_COND_INITIALIZER;
static sensors_event_t queue[QUEUE_SIZE];
static int q_head, q_count;

static int index_of(int handle)
{
    int i;
    for (i = 0; i < num_sensors; i++)
        if (sensors[i].handle == handle)
            return i;
    return -1;
}

static void queue_event(const sensors_event_t *ev)
{
    pthread_mutex_lock(&q_lock);
    while (q_count == QUEUE_SIZE)
        pthread_cond_wait(&q_space, &q_lock);
    queue[(q_head + q_count++) % QUEUE_SIZE] = *ev;
    pthread_cond_signal(&q_data);
    pthread_mutex_unlock(&q_lock);
}

static int64_t now_ns(clockid_t clock)
{
    struct timespec ts;
    clock_gettime(clock, &ts);
    return ts.tv_sec * 1000000000LL + ts.tv_nsec;
}

/* The framework wants CLOCK_BOOTTIME; the stock HAL may stamp events with CLOCK_MONOTONIC. */
static int64_t to_boottime(int64_t t)
{
    int64_t mono = now_ns(CLOCK_MONOTONIC), boot = now_ns(CLOCK_BOOTTIME);
    if (llabs(mono - t) < llabs(boot - t))
        t += boot - mono;
    return t;
}

static void *reader(void *arg)
{
    sensors_event_t ev[READ_BATCH];
    int i, k, n;

    while (1) {
        memset(ev, 0, sizeof(ev));
        n = stock_dev->poll(stock_dev, ev, READ_BATCH);
        if (n <= 0) {
            if (n < 0 && n != -EINTR)
                ALOGE("stock poll: %d", n);
            usleep(20000);
            continue;
        }
        for (i = 0; i < n; i++) {
            k = index_of(ev[i].sensor);
            if (k < 0)
                continue;
            ev[i].version = sizeof(sensors_event_t);
            ev[i].type = sensors[k].type;
            ev[i].timestamp = to_boottime(ev[i].timestamp);
            queue_event(&ev[i]);
        }
    }
    return NULL;
}

static int shim_poll(struct sensors_poll_device_t *dev, sensors_event_t *data, int count)
{
    int n = 0;

    if (count <= 0)
        return -EINVAL;
    pthread_mutex_lock(&q_lock);
    while (q_count == 0)
        pthread_cond_wait(&q_data, &q_lock);
    while (n < count && q_count > 0) {
        data[n++] = queue[q_head];
        q_head = (q_head + 1) % QUEUE_SIZE;
        q_count--;
    }
    pthread_cond_signal(&q_space);
    pthread_mutex_unlock(&q_lock);
    return n;
}

static int shim_activate(struct sensors_poll_device_t *dev, int handle, int enabled)
{
    int k = index_of(handle), ret;

    if (k < 0)
        return -EINVAL;
    pthread_mutex_lock(&ctl_lock);
    ret = stock_dev->activate(stock_dev, handle, enabled);
    ALOGI("activate %s %d: %d", sensors[k].name, enabled, ret);
    if (ret >= 0) {
        ret = 0;
        active[k] = enabled;
        if (enabled && periods[k] > 0)
            stock_dev->setDelay(stock_dev, handle, periods[k]);
    }
    pthread_mutex_unlock(&ctl_lock);
    return ret;
}

static int set_period(int handle, int64_t ns)
{
    int k = index_of(handle);
    int64_t min;

    if (k < 0)
        return -EINVAL;
    min = sensors[k].minDelay > 0 ? sensors[k].minDelay * 1000LL : 10000000LL;
    pthread_mutex_lock(&ctl_lock);
    periods[k] = ns < min ? min : ns;
    /* The stock HAL takes a delay only for a sensor that is on; activate() repeats it. */
    if (active[k])
        stock_dev->setDelay(stock_dev, handle, periods[k]);
    pthread_mutex_unlock(&ctl_lock);
    return 0;
}

static int shim_set_delay(struct sensors_poll_device_t *dev, int handle, int64_t ns)
{
    return set_period(handle, ns);
}

static int shim_batch(struct sensors_poll_device_1 *dev, int handle, int flags, int64_t period,
                      int64_t max_latency)
{
    return set_period(handle, period);
}

static int shim_flush(struct sensors_poll_device_1 *dev, int handle)
{
    sensors_event_t ev;
    int k = index_of(handle);

    if (k < 0 || !active[k])
        return -EINVAL;
    memset(&ev, 0, sizeof(ev));
    ev.version = META_DATA_VERSION;
    ev.type = SENSOR_TYPE_META_DATA;
    ev.meta_data.what = META_DATA_FLUSH_COMPLETE;
    ev.meta_data.sensor = handle;
    queue_event(&ev);
    return 0;
}

static int shim_close(struct hw_device_t *dev)
{
    return 0; /* one device for the life of the service: the reader thread keeps using it */
}

static void load_stock(void)
{
    void *lib = dlopen(STOCK_HAL, RTLD_NOW);
    const struct sensor_t *list = NULL;
    struct hw_device_t *dev = NULL;
    int i, n, ret;

    if (!lib) {
        ALOGE("%s", dlerror());
        return;
    }
    stock_module = (struct sensors_module_t *)dlsym(lib, HAL_MODULE_INFO_SYM_AS_STR);
    if (!stock_module) {
        ALOGE("%s has no module info", STOCK_HAL);
        return;
    }
    ret = stock_module->common.methods->open(&stock_module->common, SENSORS_HARDWARE_POLL, &dev);
    if (ret || !dev) {
        ALOGE("cannot open the stock HAL: %d", ret);
        return;
    }
    stock_dev = (struct sensors_poll_device_t *)dev;
    n = stock_module->get_sensors_list(stock_module, &list);
    for (i = 0; i < n && num_sensors < MAX_SENSORS; i++) {
        struct sensor_t *s = &sensors[num_sensors];
        *s = list[i];
        s->fifoReservedEventCount = s->fifoMaxEventCount = 0;
        s->requiredPermission = "";
        s->maxDelay = 0;
        s->flags = SENSOR_FLAG_CONTINUOUS_MODE;
        memset(s->reserved, 0, sizeof(s->reserved));
        switch (s->type) {
        case SENSOR_TYPE_ACCELEROMETER:
            s->stringType = SENSOR_STRING_TYPE_ACCELEROMETER;
            if (s->minDelay <= 0) /* 0 would mean "reports on change" */
                s->minDelay = 10000;
            break;
        case SENSOR_TYPE_LIGHT:
            s->stringType = SENSOR_STRING_TYPE_LIGHT;
            s->flags = SENSOR_FLAG_ON_CHANGE_MODE;
            s->minDelay = 0;
            break;
        case SENSOR_TYPE_PROXIMITY:
            s->stringType = SENSOR_STRING_TYPE_PROXIMITY;
            s->flags = SENSOR_FLAG_ON_CHANGE_MODE | SENSOR_FLAG_WAKE_UP;
            s->minDelay = 0;
            break;
        default: /* the phone has no others; the stock list names some that do not exist */
            ALOGI("skip %s (type %d)", s->name, s->type);
            continue;
        }
        ALOGI("sensor %d: %s type %d minDelay %d", s->handle, s->name, s->type, s->minDelay);
        num_sensors++;
    }
}

static int shim_open(const struct hw_module_t *module, const char *id, struct hw_device_t **device)
{
    static struct sensors_poll_device_1 dev;
    static bool ready;
    pthread_t thread;

    if (strcmp(id, SENSORS_HARDWARE_POLL))
        return -EINVAL;
    pthread_mutex_lock(&list_lock);
    if (!ready) {
        load_stock();
        dev.common.tag = HARDWARE_DEVICE_TAG;
        dev.common.version = SENSORS_DEVICE_API_VERSION_1_3;
        dev.common.module = (struct hw_module_t *)module;
        dev.common.close = shim_close;
        dev.activate = shim_activate;
        dev.setDelay = shim_set_delay;
        dev.poll = shim_poll;
        dev.batch = shim_batch;
        dev.flush = shim_flush;
        if (num_sensors > 0 && pthread_create(&thread, NULL, reader, NULL))
            ALOGE("no reader thread");
        ready = true;
    }
    pthread_mutex_unlock(&list_lock);
    *device = &dev.common;
    return 0;
}

static int shim_list(struct sensors_module_t *module, struct sensor_t const **list)
{
    *list = sensors;
    return num_sensors;
}

static struct hw_module_methods_t methods = {
    .open = shim_open,
};

struct sensors_module_t HAL_MODULE_INFO_SYM = {
    .common = {
        .tag = HARDWARE_MODULE_TAG,
        .version_major = 1,
        .version_minor = 0,
        .id = SENSORS_HARDWARE_MODULE_ID,
        .name = "MT6572 KitKat sensors HAL shim",
        .author = "loque036",
        .methods = &methods,
    },
    .get_sensors_list = shim_list,
};
