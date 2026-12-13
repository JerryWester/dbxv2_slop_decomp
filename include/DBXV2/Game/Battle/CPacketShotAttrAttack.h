#pragma once
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packets of one battle network event. Each wraps a fixed-size payload; the
// constructor from a payload and the destructor are called out of line by the
// event. GUESS: payload type names (their layouts belong to the event).
struct ShotAttrAttackData;  // 0x18 bytes

// CPacketShotAttrAttack : NetPacketBase (vtable dat_140f93408).
class CPacketShotAttrAttack : public NetPacketBase {
public:
    CPacketShotAttrAttack(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketShotAttrAttack(const ShotAttrAttackData* data);
    ~CPacketShotAttrAttack() override;
    static CPacketShotAttrAttack* Create(const void* data, int size);
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
