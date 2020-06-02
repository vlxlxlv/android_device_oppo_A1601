#define LOG_TAG "android.hardware.power@1.0-service.A1601"

#include "Power.h"

#include <hidl/HidlTransportSupport.h>
#include <log/log.h>

using android::sp;
using android::status_t;
using android::hardware::configureRpcThreadpool;
using android::hardware::joinRpcThreadpool;
using android::hardware::power::V1_0::IPower;
using android::hardware::power::V1_0::implementation::Power;

int main() {
    configureRpcThreadpool(1, true /* callerWillJoin */);

    sp<IPower> service = new Power();
    status_t status = service->registerAsService();
    if (status != android::OK) {
        ALOGE("Failed to register IPower service: %d", status);
        return 1;
    }

    ALOGI("Power HAL 1.0 (A1601 DT2W) ready");
    joinRpcThreadpool();
    return 1;
}
