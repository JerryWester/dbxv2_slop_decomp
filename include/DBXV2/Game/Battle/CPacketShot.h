#pragma once
#include "Game/Battle/INetworkEvent.h"

namespace XG { namespace Game { namespace Battle {

// RTTI: CPacketShot : NetPacketBase : INetPacket.
// Borrows its payload; the original nominal type and field meanings are unknown.
class CPacketShot : public NetPacketBase {
public:
    CPacketShot(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketShot(const void* data);
    ~CPacketShot() override;
    // Slot 1 inherits NetPacketBase::vf01 at 0x1401ff590.
    static CPacketShot* Create(const void* data, int size);
};
static_assert(sizeof(CPacketShot) == 0x18, "observed allocation");

}}}
