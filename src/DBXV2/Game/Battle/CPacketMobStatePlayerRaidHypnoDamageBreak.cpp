#include "Game/Battle/CPacketMobStatePlayerRaidHypnoDamageBreak.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketMobStatePlayerRaidHypnoDamageBreak::CPacketMobStatePlayerRaidHypnoDamageBreak(const MobStatePlayerRaidHypnoDamageBreakData* data) : NetPacketBase(data, 0xc) {
}

CPacketMobStatePlayerRaidHypnoDamageBreak::~CPacketMobStatePlayerRaidHypnoDamageBreak() {
}

CPacketMobStatePlayerRaidHypnoDamageBreak* CPacketMobStatePlayerRaidHypnoDamageBreak::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketMobStatePlayerRaidHypnoDamageBreak(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
