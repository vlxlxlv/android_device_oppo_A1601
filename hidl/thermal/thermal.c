/*
 * Copyright (C) 2016 The Android Open Source Project
 * Copyright (C) 2026 The LineageOS Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include <hardware/thermal.h>

#ifndef THERMAL_SYSFS_ROOT
#define THERMAL_SYSFS_ROOT "/sys/devices/virtual/thermal"
#endif

/* Discover by driver type: zone numbering is not part of the kernel ABI. */
static const struct {
    const char *name;
    enum temperature_type type;
} sensors[] = {
    { "mtktscpu", DEVICE_TEMPERATURE_CPU },
    { "mtktsbattery", DEVICE_TEMPERATURE_BATTERY },
};

#define SENSOR_COUNT (sizeof(sensors) / sizeof(sensors[0]))

static FILE *open_attribute(const char *zone, const char *attribute)
{
    char path[PATH_MAX];
    int length = snprintf(path, sizeof(path), "%s/%s/%s", THERMAL_SYSFS_ROOT,
                          zone, attribute);
    if (length < 0 || (size_t)length >= sizeof(path))
        return NULL;
    return fopen(path, "re");
}

static bool read_number(const char *zone, const char *attribute, long *value)
{
    FILE *file = open_attribute(zone, attribute);
    if (!file)
        return false;
    bool valid = fscanf(file, "%ld", value) == 1;
    fclose(file);
    return valid && *value != -127000; /* MTK's unavailable-sensor value. */
}

static bool read_type(const char *zone, const char *attribute, char value[64])
{
    FILE *file = open_attribute(zone, attribute);
    if (!file)
        return false;
    bool valid = fscanf(file, "%63s", value) == 1;
    fclose(file);
    return valid;
}

static bool is_zone(const char *name)
{
    const char prefix[] = "thermal_zone";
    if (strncmp(name, prefix, sizeof(prefix) - 1))
        return false;
    const char *suffix = name + sizeof(prefix) - 1;
    if (!*suffix)
        return false;
    for (; *suffix; ++suffix) {
        if (!isdigit((unsigned char)*suffix))
            return false;
    }
    return true;
}

static void read_temperature(const char *zone, temperature_t *temperature)
{
    long value;
    if (read_number(zone, "temp", &value))
        temperature->current_value = value / 1000.0f;

    /* For these MTK drivers trip 0 is the sysrst slot, even with type active.
     * A zone with no configured trips (the default battery policy) has no
     * trip_point_0_temp. Do not invent a threshold from an unused profile. */
    if (read_number(zone, "trip_point_0_temp", &value) && value > 0)
        temperature->shutdown_threshold = value / 1000.0f;

    if (temperature->type != DEVICE_TEMPERATURE_CPU)
        return;

    /* CPU power-limit trips occupy the remaining slots. Read the active
     * policy, including its 65 C default, instead of hardcoding a CPU limit. */
    for (unsigned int trip = 1; trip < 10; ++trip) {
        char attribute[32];
        char type[64];
        snprintf(attribute, sizeof(attribute), "trip_point_%u_type", trip);
        if (!read_type(zone, attribute, type) ||
            (strcmp(type, "active") && strcmp(type, "passive")))
            continue;
        snprintf(attribute, sizeof(attribute), "trip_point_%u_temp", trip);
        if (!read_number(zone, attribute, &value) || value <= 0)
            continue;
        float threshold = value / 1000.0f;
        if (temperature->throttling_threshold == UNKNOWN_TEMPERATURE ||
            threshold < temperature->throttling_threshold)
            temperature->throttling_threshold = threshold;
    }
}

static ssize_t get_temperatures(thermal_module_t *module, temperature_t *list, size_t size)
{
    (void)module;
    if (!list)
        return SENSOR_COUNT;

    for (size_t i = 0; i < SENSOR_COUNT && i < size; ++i) {
        list[i] = (temperature_t) {
            .name = sensors[i].name,
            .type = sensors[i].type,
            .current_value = UNKNOWN_TEMPERATURE,
            .throttling_threshold = UNKNOWN_TEMPERATURE,
            .shutdown_threshold = UNKNOWN_TEMPERATURE,
            .vr_throttling_threshold = UNKNOWN_TEMPERATURE,
        };
    }

    DIR *directory = opendir(THERMAL_SYSFS_ROOT);
    if (!directory)
        return -errno;

    struct dirent *entry;
    while ((entry = readdir(directory))) {
        char type[64];
        if (!is_zone(entry->d_name) || !read_type(entry->d_name, "type", type))
            continue;
        for (size_t i = 0; i < SENSOR_COUNT && i < size; ++i) {
            if (!strcmp(type, sensors[i].name))
                read_temperature(entry->d_name, &list[i]);
        }
    }
    closedir(directory);
    return SENSOR_COUNT;
}

static ssize_t get_cpu_usages(thermal_module_t *module, cpu_usage_t *list)
{
    (void)module;
    (void)list;
    return -ENOSYS;
}

static ssize_t get_cooling_devices(thermal_module_t *module, cooling_device_t *list, size_t size)
{
    (void)module;
    (void)list;
    (void)size;
    /* This board has no fan; MTK power-limit states are not fan RPM values. */
    return 0;
}

static struct hw_module_methods_t thermal_module_methods = {
    .open = NULL,
};

thermal_module_t HAL_MODULE_INFO_SYM = {
    .common = {
        .tag = HARDWARE_MODULE_TAG,
        .module_api_version = THERMAL_HARDWARE_MODULE_API_VERSION_0_1,
        .hal_api_version = HARDWARE_HAL_API_VERSION,
        .id = THERMAL_HARDWARE_MODULE_ID,
        .name = "MTK CPU and battery thermal HAL",
        .author = "The LineageOS Project",
        .methods = &thermal_module_methods,
    },
    .getTemperatures = get_temperatures,
    .getCpuUsages = get_cpu_usages,
    .getCoolingDevices = get_cooling_devices,
};
