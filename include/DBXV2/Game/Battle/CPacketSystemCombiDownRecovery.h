#pragma once
#include "Game/Battle/INetworkEvent.h"

namespace XG { namespace Game { namespace Battle {

// RTTI: CPacketSystemCombiDownRecovery : NetPacketBase : INetPacket.
// Borrows a 16-byte payload. Its receive-side prefix is CombiDownRecoveryData;
// the original nominal payload type and remaining field meanings are unknown.
class CPacketSystemCombiDownRecovery : public NetPacketBase {
public:
    CPacketSystemCombiDownRecovery(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketSystemCombiDownRecovery(const void* data);
    ~CPacketSystemCombiDownRecovery() override;
    // Existing folded validator at 0x14020ef10, shared with Combination packets.
    int vf01() override;
    static CPacketSystemCombiDownRecovery* Create(const void* data, int size);
};
static_assert(sizeof(CPacketSystemCombiDownRecovery) == 0x18, "observed allocation");

}}}
