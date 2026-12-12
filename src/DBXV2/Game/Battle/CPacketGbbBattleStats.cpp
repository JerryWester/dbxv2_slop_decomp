#include "Game/Battle/NeGbbBattleStats.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketGbbBattleStats::CPacketGbbBattleStats(const GbbBattleStatsData* data)
    : NetPacketBase(data, sizeof(GbbBattleStatsData)) {
}

// vf04 calls this out of line; the packet TU inlines it into its deleting
// wrapper with /Ob2 (#848/#897).
CPacketGbbBattleStats::~CPacketGbbBattleStats() {
}

CPacketGbbBattleStats* CPacketGbbBattleStats::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbBattleStats(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
