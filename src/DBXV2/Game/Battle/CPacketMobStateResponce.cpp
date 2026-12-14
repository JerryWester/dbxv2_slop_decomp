#include "Game/Battle/CPacketMobStateResponce.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketMobStateResponce::CPacketMobStateResponce(const MobStateResponceData* data) : NetPacketBase(data, 0x8) {
}

CPacketMobStateResponce::~CPacketMobStateResponce() {
}

CPacketMobStateResponce* CPacketMobStateResponce::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketMobStateResponce(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
