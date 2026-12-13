#include "Game/Battle/CPacketMobStateTimeStopDamage.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketMobStateTimeStopDamage::CPacketMobStateTimeStopDamage(const MobStateTimeStopDamageData* data) : NetPacketBase(data, 0xc) {
}

CPacketMobStateTimeStopDamage::~CPacketMobStateTimeStopDamage() {
}

CPacketMobStateTimeStopDamage* CPacketMobStateTimeStopDamage::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketMobStateTimeStopDamage(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
