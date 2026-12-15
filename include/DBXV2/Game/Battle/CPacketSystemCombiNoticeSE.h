#pragma once
#include "Game/Battle/INetworkEvent.h"

namespace XG { namespace Game { namespace Battle {

// RTTI: CPacketSystemCombiNoticeSE : NetPacketBase : INetPacket.
// Borrows its payload. The existing CombiNoticeSEData receive view does not
// establish the original nominal payload type or all field meanings.
class CPacketSystemCombiNoticeSE : public NetPacketBase {
public:
    CPacketSystemCombiNoticeSE(const void* data, int size) : NetPacketBase(data, size) {}
    ~CPacketSystemCombiNoticeSE() override {}
    // Existing folded validator at 0x14020ef10, shared with Combination packets.
    int vf01() override;
    static CPacketSystemCombiNoticeSE* Create(const void* data, int size);
};
static_assert(sizeof(CPacketSystemCombiNoticeSE) == 0x18, "observed allocation");

}}}
