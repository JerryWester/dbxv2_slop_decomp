#include "Game/Battle/CPacketShotAttrAttack.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketShotAttrAttack::CPacketShotAttrAttack(const ShotAttrAttackData* data) : NetPacketBase(data, 0x18) {
}

CPacketShotAttrAttack::~CPacketShotAttrAttack() {
}

CPacketShotAttrAttack* CPacketShotAttrAttack::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketShotAttrAttack(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
