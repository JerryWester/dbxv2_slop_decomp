#pragma once
#include "Game/Battle/INetworkEvent.h"

namespace XG { namespace Game { namespace Battle {

// RTTI: CPacketSystemCombiHud : NetPacketBase : INetPacket.
// Borrows its payload. The existing CombiHudData receive view does not
// establish the original nominal payload type or all field meanings.
class CPacketSystemCombiHud : public NetPacketBase {
public:
    CPacketSystemCombiHud(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketSystemCombiHud(const void* data);
    ~CPacketSystemCombiHud() override;
    // Existing folded validator at 0x14020ef10, shared with Combination packets.
    int vf01() override;
    static CPacketSystemCombiHud* Create(const void* data, int size);
};
static_assert(sizeof(CPacketSystemCombiHud) == 0x18, "observed allocation");

}}}
