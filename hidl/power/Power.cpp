/*
 * Copyright (C) 2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "android.hardware.power@1.0-service.A1601"

#include "Power.h"

#include <android-base/file.h>
#include <log/log.h>

#include <algorithm>
#include <cerrno>
#include <cstring>

namespace android {
namespace hardware {
namespace power {
namespace V1_0 {
namespace implementation {

namespace {

constexpr const char* kTapToWakeNode = "/proc/touchpanel/double_tap_enable";
constexpr const char* kPpmMinCoreNode = "/proc/ppm/policy/userlimit_min_cpu_core";
constexpr const char* kPpmMinFreqNode = "/proc/ppm/policy/userlimit_min_cpu_freq";

void writeNode(const char* path, const char* value) {
    if (!android::base::WriteStringToFile(value, path)) {
        ALOGW("Failed to write '%s' to %s: %s", value, path, strerror(errno));
    }
}

}  // namespace

Power::Power() : worker_(&Power::boostWorker, this) {}

Power::~Power() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stop_ = true;
    }
    cv_.notify_one();
    if (worker_.joinable()) {
        worker_.join();
    }
}

void Power::applyBaselineLocked() {
    writeNode(kPpmMinFreqNode, "0 -1");
    writeNode(kPpmMinFreqNode, "1 -1");
    writeNode(kPpmMinCoreNode, interactive_ ? "0 4" : "0 -1");
    writeNode(kPpmMinCoreNode, interactive_ ? "1 2" : "1 -1");
    boostActive_ = false;
    launchActive_ = false;
}

void Power::boostWorker() {
    std::unique_lock<std::mutex> lock(mutex_);
    while (!stop_) {
        if (!boostActive_) {
            cv_.wait(lock, [this] { return stop_ || boostActive_; });
            continue;
        }
        if (cv_.wait_until(lock, boostDeadline_, [this] { return stop_ || !boostActive_; })) {
            continue;
        }
        if (!stop_ && boostActive_ && std::chrono::steady_clock::now() >= boostDeadline_) {
            applyBaselineLocked();
        }
    }
}

Return<void> Power::setInteractive(bool interactive) {
    std::lock_guard<std::mutex> lock(mutex_);
    interactive_ = interactive;
    applyBaselineLocked();
    cv_.notify_one();
    return Void();
}

Return<void> Power::powerHint(PowerHint hint, int32_t data) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!interactive_) {
        return Void();
    }

    const auto now = std::chrono::steady_clock::now();
    switch (hint) {
        case PowerHint::INTERACTION: {
            const int32_t durationMs = data > 0 ? std::clamp(data, 100, 2000) : 500;
            const auto newDeadline = now + std::chrono::milliseconds(durationMs);
            if (!launchActive_) {
                writeNode(kPpmMinFreqNode, "0 1014000");
                writeNode(kPpmMinFreqNode, "1 1430000");
                writeNode(kPpmMinCoreNode, "1 2");
            }
            if (!boostActive_ || newDeadline > boostDeadline_) {
                boostDeadline_ = newDeadline;
                boostActive_ = true;
                cv_.notify_one();
            }
            break;
        }
        case PowerHint::LAUNCH: {
            if (data != 0) {
                launchActive_ = true;
                writeNode(kPpmMinCoreNode, "1 4");
                writeNode(kPpmMinFreqNode, "0 1144000");
                writeNode(kPpmMinFreqNode, "1 1703000");
                boostDeadline_ = now + std::chrono::milliseconds(3000);
                boostActive_ = true;
                cv_.notify_one();
            } else if (launchActive_) {
                applyBaselineLocked();
                cv_.notify_one();
            }
            break;
        }
        default:
            break;
    }
    return Void();
}

Return<void> Power::setFeature(Feature feature, bool activate) {
    if (feature == Feature::POWER_FEATURE_DOUBLE_TAP_TO_WAKE) {
        const char* val = activate ? "1" : "0";
        if (!android::base::WriteStringToFile(val, kTapToWakeNode)) {
            ALOGE("Failed to write %s to %s: %s", val, kTapToWakeNode, strerror(errno));
        } else {
            ALOGI("DT2W set to %s", val);
        }
    }
    return Void();
}

Return<void> Power::getPlatformLowPowerStats(getPlatformLowPowerStats_cb _hidl_cb) {
    hidl_vec<PowerStatePlatformSleepState> states;
    _hidl_cb(states, Status::SUCCESS);
    return Void();
}

}  // namespace implementation
}  // namespace V1_0
}  // namespace power
}  // namespace hardware
}  // namespace android
