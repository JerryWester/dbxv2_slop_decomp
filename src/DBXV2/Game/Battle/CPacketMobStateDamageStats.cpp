#include "Game/Battle/CPacketMobStateDamageStats.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketMobStateDamageStats::CPacketMobStateDamageStats(const MobStateDamageStatsData* data) : NetPacketBase(data, 0x1c) {
}

CPacketMobStateDamageStats::~CPacketMobStateDamageStats() {
}

CPacketMobStateDamageStats* CPacketMobStateDamageStats::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketMobStateDamageStats(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
