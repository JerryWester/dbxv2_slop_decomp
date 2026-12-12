#include "Game/Battle/NeGbbCauseDamageStats.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketGbbCauseDamageStats::CPacketGbbCauseDamageStats(const GbbCauseDamageStatsData* data)
    : NetPacketBase(data, sizeof(GbbCauseDamageStatsData)) {
}

// vf04 calls this out of line; the packet TU inlines it into its deleting
// wrapper with /Ob2 (#848/#898).
CPacketGbbCauseDamageStats::~CPacketGbbCauseDamageStats() {
}

CPacketGbbCauseDamageStats* CPacketGbbCauseDamageStats::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbCauseDamageStats(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
