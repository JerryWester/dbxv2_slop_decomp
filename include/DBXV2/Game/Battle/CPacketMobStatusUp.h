#pragma once
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packets of one battle network event. Each wraps a fixed-size payload; the
// constructor from a payload and the destructor are called out of line by the
// event. GUESS: payload type names (their layouts belong to the event).
struct MobStatusUpData;  // 0x18 bytes

// CPacketMobStatusUp : NetPacketBase (vtable dat_140f91840).
class CPacketMobStatusUp : public NetPacketBase {
public:
    CPacketMobStatusUp(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketMobStatusUp(const MobStatusUpData* data);
    ~CPacketMobStatusUp() override;
    static CPacketMobStatusUp* Create(const void* data, int size);
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
