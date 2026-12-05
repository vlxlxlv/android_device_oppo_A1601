// Adapted from ibilux/android_device_tree_hermes,
// commit 3bd392ae2b1f6038617e6f5c32ca0ab705174f35,
// mtk/graphics/ui_ext/lib/IDumpTunnel.cpp.
// Keep the original descriptor and transaction layout for libgui_ext.
#include "IDumpTunnel.h"
#include <binder/Parcel.h>

namespace android {
class BpDumpTunnel : public BpInterface<IDumpTunnel> {
public:
    explicit BpDumpTunnel(const sp<IBinder>& binder)
        : BpInterface<IDumpTunnel>(binder) {}

    status_t kickDump(String8& result, const char* prefix) override {
        Parcel data, reply;
        data.writeInterfaceToken(IDumpTunnel::getInterfaceDescriptor());
        data.writeString8(result);
        data.writeCString(prefix);
        status_t status = remote()->transact(DUMPTUNNEL_DUMP, data, &reply);
        if (status != NO_ERROR) return status;
        result = reply.readString8();
        return reply.readInt32();
    }
};

IMPLEMENT_META_INTERFACE(DumpTunnel, "DumpTunnel");

status_t BnDumpTunnel::onTransact(uint32_t code, const Parcel& data,
                                Parcel* reply, uint32_t flags) {
    if (code != DUMPTUNNEL_DUMP)
        return BBinder::onTransact(code, data, reply, flags);
    CHECK_INTERFACE(IDumpTunnel, data, reply);
    String8 result = data.readString8();
    const char* prefix = data.readCString();
    status_t status = kickDump(result, prefix);
    reply->writeString8(result);
    reply->writeInt32(status);
    return NO_ERROR;
}
} // namespace android
