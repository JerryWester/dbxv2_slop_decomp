#pragma once
#include "Game/Battle/INetworkEvent.h"

namespace XG { namespace Game { namespace Battle {

// RTTI: CPacketSystemCombiNetDisconnectReq : NetPacketBase : INetPacket.
// Borrows its payload. The existing CombiNetDisconnectData receive view does not
// establish the original nominal payload type or all field meanings.
class CPacketSystemCombiNetDisconnectReq : public NetPacketBase {
public:
    CPacketSystemCombiNetDisconnectReq(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketSystemCombiNetDisconnectReq(const void* data);
    ~CPacketSystemCombiNetDisconnectReq() override;
    // Existing folded validator at 0x14020ef10, shared with Combination packets.
    int vf01() override;
    static CPacketSystemCombiNetDisconnectReq* Create(const void* data, int size);
};
static_assert(sizeof(CPacketSystemCombiNetDisconnectReq) == 0x18, "observed allocation");

}}}
