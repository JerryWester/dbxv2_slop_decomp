#pragma once
#include "Game/Battle/INetworkEvent.h"

namespace XG { namespace Game { namespace Battle {

// RTTI: CPacketSystemCombiNetDisconnectNtc : NetPacketBase : INetPacket.
// Borrows its payload. The existing CombiNetDisconnectData receive view does not
// establish the original nominal payload type or all field meanings.
class CPacketSystemCombiNetDisconnectNtc : public NetPacketBase {
public:
    CPacketSystemCombiNetDisconnectNtc(const void* data, int size) : NetPacketBase(data, size) {}
    ~CPacketSystemCombiNetDisconnectNtc() override {}
    // Existing folded validator at 0x14020ef10, shared with Combination packets.
    int vf01() override;
    static CPacketSystemCombiNetDisconnectNtc* Create(const void* data, int size);
};
static_assert(sizeof(CPacketSystemCombiNetDisconnectNtc) == 0x18, "observed allocation");

}}}
