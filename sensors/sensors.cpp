/*
 * Open-source MTK sensors-1.0 HAL (sensors.mt6755.so) for OPPO A1601
 * Reads struct sensor_event from /dev/m_{acc,mag,als,ps}_misc and controls
 * /sys/class/sensor/m_{acc,mag,als,ps}_misc/{active,batch,flush}.
 */
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>

#include <hardware/hardware.h>
#include <hardware/sensors.h>
#include <log/log.h>

#undef LOG_TAG
#define LOG_TAG "MtkSensors10"

struct mtk_sensor_event {
    int64_t time_stamp;
    int8_t handle;
    int8_t flush_action;
    int8_t status;
    int8_t reserved;
    int32_t word[6];
} __attribute__((packed));

enum {
    ID_ACC = 0,
    ID_MAG = 1,
    ID_ALS = 2,
    ID_PS  = 3,
    NUM_SENSORS = 4,
};

static const struct sensor_t kSensorList[NUM_SENSORS] = {
    {
        .name = "LIS3DH / BMI160 Accelerometer",
        .vendor = "OPPO / MTK",
        .version = 1,
        .handle = ID_ACC,
        .type = SENSOR_TYPE_ACCELEROMETER,
        .maxRange = 39.2266f,
        .resolution = 0.00981f,
        .power = 0.25f,
        .minDelay = 10000,
        .fifoReservedEventCount = 0,
        .fifoMaxEventCount = 0,
        .stringType = SENSOR_STRING_TYPE_ACCELEROMETER,
        .requiredPermission = "",
        .maxDelay = 200000,
        .flags = SENSOR_FLAG_CONTINUOUS_MODE,
    },
    {
        .name = "AKM09911 Magnetometer",
        .vendor = "AKM / MTK",
        .version = 1,
        .handle = ID_MAG,
        .type = SENSOR_TYPE_MAGNETIC_FIELD,
        .maxRange = 4912.0f,
        .resolution = 0.15f,
        .power = 0.25f,
        .minDelay = 20000,
        .fifoReservedEventCount = 0,
        .fifoMaxEventCount = 0,
        .stringType = SENSOR_STRING_TYPE_MAGNETIC_FIELD,
        .requiredPermission = "",
        .maxDelay = 200000,
        .flags = SENSOR_FLAG_CONTINUOUS_MODE,
    },
    {
        .name = "APDS9921 Light Sensor",
        .vendor = "Avago / MTK",
        .version = 1,
        .handle = ID_ALS,
        .type = SENSOR_TYPE_LIGHT,
        .maxRange = 65535.0f,
        .resolution = 1.0f,
        .power = 0.15f,
        .minDelay = 0,
        .fifoReservedEventCount = 0,
        .fifoMaxEventCount = 0,
        .stringType = SENSOR_STRING_TYPE_LIGHT,
        .requiredPermission = "",
        .maxDelay = 0,
        .flags = SENSOR_FLAG_ON_CHANGE_MODE,
    },
    {
        .name = "APDS9921 Proximity Sensor",
        .vendor = "Avago / MTK",
        .version = 1,
        .handle = ID_PS,
        .type = SENSOR_TYPE_PROXIMITY,
        .maxRange = 5.0f,
        .resolution = 5.0f,
        .power = 0.15f,
        .minDelay = 0,
        .fifoReservedEventCount = 0,
        .fifoMaxEventCount = 0,
        .stringType = SENSOR_STRING_TYPE_PROXIMITY,
        .requiredPermission = "",
        .maxDelay = 0,
        .flags = SENSOR_FLAG_ON_CHANGE_MODE | SENSOR_FLAG_WAKE_UP,
    },
};

struct SensorChannel {
    const char *dev_path;
    const char *active_path;
    const char *batch_path;
    const char *flush_path;
    int fd;
};

struct MtkSensorsCtx {
    sensors_poll_device_1_t device;
    SensorChannel ch[NUM_SENSORS];
};

static int write_sysfs(const char *path, const char *val) {
    int fd = open(path, O_WRONLY);
    if (fd < 0) {
        ALOGE("open(%s) failed: %s", path, strerror(errno));
        return -errno;
    }
    ssize_t n = write(fd, val, strlen(val));
    int err = (n < 0) ? -errno : 0;
    close(fd);
    return err;
}

static int64_t get_boot_ns() {
    struct timespec ts;
    clock_gettime(CLOCK_BOOTTIME, &ts);
    return (int64_t)ts.tv_sec * 1000000000LL + ts.tv_nsec;
}

static int mtk_activate(struct sensors_poll_device_t *dev, int handle, int enabled) {
    MtkSensorsCtx *ctx = reinterpret_cast<MtkSensorsCtx *>(dev);
    if (handle < 0 || handle >= NUM_SENSORS) return -EINVAL;
    ALOGI("activate handle=%d en=%d", handle, enabled);
    return write_sysfs(ctx->ch[handle].active_path, enabled ? "1" : "0");
}

static int mtk_set_delay(struct sensors_poll_device_t *dev, int handle, int64_t ns) {
    MtkSensorsCtx *ctx = reinterpret_cast<MtkSensorsCtx *>(dev);
    if (handle < 0 || handle >= NUM_SENSORS) return -EINVAL;
    char buf[64];
    snprintf(buf, sizeof(buf), "%d,0,%lld,0", handle, (long long)ns);
    return write_sysfs(ctx->ch[handle].batch_path, buf);
}

static int mtk_batch(struct sensors_poll_device_1 *dev, int handle, int flags,
                     int64_t sampling_period_ns, int64_t max_report_latency_ns) {
    MtkSensorsCtx *ctx = reinterpret_cast<MtkSensorsCtx *>(dev);
    if (handle < 0 || handle >= NUM_SENSORS) return -EINVAL;
    char buf[96];
    snprintf(buf, sizeof(buf), "%d,%d,%lld,%lld", handle, flags,
             (long long)sampling_period_ns, (long long)max_report_latency_ns);
    return write_sysfs(ctx->ch[handle].batch_path, buf);
}

static int mtk_flush(struct sensors_poll_device_1 *dev, int handle) {
    MtkSensorsCtx *ctx = reinterpret_cast<MtkSensorsCtx *>(dev);
    if (handle < 0 || handle >= NUM_SENSORS) return -EINVAL;
    return write_sysfs(ctx->ch[handle].flush_path, "1");
}

static int mtk_poll(struct sensors_poll_device_t *dev, sensors_event_t *data, int count) {
    MtkSensorsCtx *ctx = reinterpret_cast<MtkSensorsCtx *>(dev);
    struct pollfd pfds[NUM_SENSORS];
    int nfds = 0;
    int map[NUM_SENSORS];

    for (int i = 0; i < NUM_SENSORS; i++) {
        if (ctx->ch[i].fd >= 0) {
            pfds[nfds].fd = ctx->ch[i].fd;
            pfds[nfds].events = POLLIN;
            pfds[nfds].revents = 0;
            map[nfds] = i;
            nfds++;
        }
    }
    if (nfds == 0) {
        usleep(100000);
        return 0;
    }

    int ret;
    do {
        ret = poll(pfds, nfds, -1);
    } while (ret < 0 && errno == EINTR);
    if (ret <= 0) return 0;

    int out = 0;
    for (int i = 0; i < nfds && out < count; i++) {
        if (!(pfds[i].revents & POLLIN)) continue;
        int id = map[i];
        struct mtk_sensor_event ev;
        ssize_t n = read(pfds[i].fd, &ev, sizeof(ev));
        if (n < (ssize_t)sizeof(ev)) continue;

        sensors_event_t *dst = &data[out];
        memset(dst, 0, sizeof(*dst));
        dst->version = sizeof(sensors_event_t);
        dst->timestamp = (ev.time_stamp > 0) ? ev.time_stamp : get_boot_ns();

        if (ev.flush_action == 1 /* FLUSH_ACTION */) {
            dst->sensor = 0;
            dst->type = SENSOR_TYPE_META_DATA;
            dst->meta_data.what = META_DATA_FLUSH_COMPLETE;
            dst->meta_data.sensor = id;
            out++;
            continue;
        }

        dst->sensor = id;
        dst->type = kSensorList[id].type;
        if (id == ID_ACC) {
            dst->acceleration.x = ev.word[0] / 1000.0f;
            dst->acceleration.y = ev.word[1] / 1000.0f;
            dst->acceleration.z = ev.word[2] / 1000.0f;
            dst->acceleration.status = ev.status ? ev.status : SENSOR_STATUS_ACCURACY_MEDIUM;
        } else if (id == ID_MAG) {
            dst->magnetic.x = ev.word[0] / 100.0f;
            dst->magnetic.y = ev.word[1] / 100.0f;
            dst->magnetic.z = ev.word[2] / 100.0f;
            dst->magnetic.status = ev.status ? ev.status : SENSOR_STATUS_ACCURACY_MEDIUM;
        } else if (id == ID_ALS) {
            dst->light = (float)ev.word[0];
        } else if (id == ID_PS) {
            dst->distance = (ev.word[0] == 0) ? 0.0f : 5.0f;
        }
        out++;
    }
    return out;
}

static int mtk_close(struct hw_device_t *dev) {
    MtkSensorsCtx *ctx = reinterpret_cast<MtkSensorsCtx *>(dev);
    for (int i = 0; i < NUM_SENSORS; i++) {
        if (ctx->ch[i].fd >= 0) close(ctx->ch[i].fd);
    }
    delete ctx;
    return 0;
}

static int open_sensors(const struct hw_module_t *module, const char *, struct hw_device_t **device) {
    MtkSensorsCtx *ctx = new MtkSensorsCtx();
    memset(ctx, 0, sizeof(*ctx));

    ctx->device.common.tag = HARDWARE_DEVICE_TAG;
    ctx->device.common.version = SENSORS_DEVICE_API_VERSION_1_3;
    ctx->device.common.module = const_cast<hw_module_t *>(module);
    ctx->device.common.close = mtk_close;
    ctx->device.activate = mtk_activate;
    ctx->device.setDelay = mtk_set_delay;
    ctx->device.poll = mtk_poll;
    ctx->device.batch = mtk_batch;
    ctx->device.flush = mtk_flush;

    ctx->ch[ID_ACC] = { "/dev/m_acc_misc", "/sys/class/sensor/m_acc_misc/accactive",
                        "/sys/class/sensor/m_acc_misc/accbatch", "/sys/class/sensor/m_acc_misc/accflush", -1 };
    ctx->ch[ID_MAG] = { "/dev/m_mag_misc", "/sys/class/sensor/m_mag_misc/magactive",
                        "/sys/class/sensor/m_mag_misc/magbatch", "/sys/class/sensor/m_mag_misc/magflush", -1 };
    ctx->ch[ID_ALS] = { "/dev/m_als_misc", "/sys/class/sensor/m_als_misc/alsactive",
                        "/sys/class/sensor/m_als_misc/alsbatch", "/sys/class/sensor/m_als_misc/alsflush", -1 };
    ctx->ch[ID_PS]  = { "/dev/m_ps_misc",  "/sys/class/sensor/m_ps_misc/psactive",
                        "/sys/class/sensor/m_ps_misc/psbatch",  "/sys/class/sensor/m_ps_misc/psflush",  -1 };

    for (int i = 0; i < NUM_SENSORS; i++) {
        ctx->ch[i].fd = open(ctx->ch[i].dev_path, O_RDONLY | O_NONBLOCK);
        ALOGI("open(%s) -> fd=%d (%s)", ctx->ch[i].dev_path, ctx->ch[i].fd,
              ctx->ch[i].fd < 0 ? strerror(errno) : "OK");
    }

    *device = &ctx->device.common;
    return 0;
}

static int get_sensors_list(struct sensors_module_t *, struct sensor_t const **list) {
    *list = kSensorList;
    return NUM_SENSORS;
}

static int set_operation_mode(unsigned int mode) {
    return (mode == 0) ? 0 : -EINVAL;
}

static struct hw_module_methods_t sensors_module_methods = {
    .open = open_sensors,
};

struct sensors_module_t HAL_MODULE_INFO_SYM = {
    .common = {
        .tag = HARDWARE_MODULE_TAG,
        .version_major = 1,
        .version_minor = 0,
        .id = SENSORS_HARDWARE_MODULE_ID,
        .name = "MTK sensors-1.0 HAL for OPPO A1601",
        .author = "OPPO A1601",
        .methods = &sensors_module_methods,
    },
    .get_sensors_list = get_sensors_list,
    .set_operation_mode = set_operation_mode,
};
