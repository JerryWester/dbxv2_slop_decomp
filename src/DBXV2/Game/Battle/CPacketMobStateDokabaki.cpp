#include "Game/Battle/CPacketMobStateDokabaki.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketMobStateDokabaki::CPacketMobStateDokabaki(const MobStateDokabakiData* data) : NetPacketBase(data, 0xc) {
}

CPacketMobStateDokabaki::~CPacketMobStateDokabaki() {
}

CPacketMobStateDokabaki* CPacketMobStateDokabaki::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketMobStateDokabaki(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
