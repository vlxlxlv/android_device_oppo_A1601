// Legacy MTK Binder interface from ibilux/android_device_tree_hermes,
// commit 3bd392ae2b1f6038617e6f5c32ca0ab705174f35,
// mtk/graphics/ui_ext/inc/IDumpTunnel.h (helper loader omitted).
#ifndef A1601_IDUMP_TUNNEL_H
#define A1601_IDUMP_TUNNEL_H

#include <binder/IInterface.h>
#include <utils/String8.h>

namespace android {
class IDumpTunnel : public IInterface {
protected:
    enum { DUMPTUNNEL_DUMP = IBinder::FIRST_CALL_TRANSACTION };
public:
    DECLARE_META_INTERFACE(DumpTunnel);
    virtual status_t kickDump(String8& result, const char* prefix) = 0;
};

class BnDumpTunnel : public BnInterface<IDumpTunnel> {
    status_t onTransact(uint32_t code, const Parcel& data, Parcel* reply,
                       uint32_t flags = 0) override;
};
} // namespace android
#endif
