#include "Game/Battle/CPacketMobStateJustGuard.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketMobStateJustGuard::CPacketMobStateJustGuard(const MobStateJustGuardData* data) : NetPacketBase(data, 0xc) {
}

CPacketMobStateJustGuard::~CPacketMobStateJustGuard() {
}

CPacketMobStateJustGuard* CPacketMobStateJustGuard::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketMobStateJustGuard(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
