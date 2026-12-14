#include "Game/Battle/CPacketMobStatusUp.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketMobStatusUp::CPacketMobStatusUp(const MobStatusUpData* data) : NetPacketBase(data, 0x18) {
}

CPacketMobStatusUp::~CPacketMobStatusUp() {
}

CPacketMobStatusUp* CPacketMobStatusUp::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketMobStatusUp(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
