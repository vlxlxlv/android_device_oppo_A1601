#define LOG_TAG "android.hardware.power@1.0-service.A1601"

#include "Power.h"

#include <android-base/file.h>
#include <log/log.h>
#include <cerrno>
#include <cstring>

namespace android {
namespace hardware {
namespace power {
namespace V1_0 {
namespace implementation {

static constexpr const char* kTapToWakeNode = "/proc/touchpanel/double_tap_enable";

Return<void> Power::setInteractive(bool /*interactive*/) {
    return Void();
}

Return<void> Power::powerHint(PowerHint /*hint*/, int32_t /*data*/) {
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
