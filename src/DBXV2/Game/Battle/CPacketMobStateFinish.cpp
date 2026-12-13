#include "Game/Battle/CPacketMobStateFinish.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketMobStateFinish::CPacketMobStateFinish(const MobStateFinishData* data) : NetPacketBase(data, 0x10) {
}

CPacketMobStateFinish::~CPacketMobStateFinish() {
}

CPacketMobStateFinish* CPacketMobStateFinish::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketMobStateFinish(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
