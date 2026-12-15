#pragma once
#include "Game/Battle/INetworkEvent.h"

namespace XG { namespace Game { namespace Battle {

// RTTI: CPacketShotCancel : NetPacketBase : INetPacket.
// Recovered base prefix and lifetime methods; full allocation extent and the
// nominal payload type remain under review. The constructor borrows 24 bytes.
class CPacketShotCancel : public NetPacketBase {
public:
    explicit CPacketShotCancel(const void* data);
    ~CPacketShotCancel() override;
    // Slot 1 inherits NetPacketBase::vf01 at 0x1401ff590.
};

}}}
