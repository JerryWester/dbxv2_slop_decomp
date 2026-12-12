#include "Game/Battle/NeGbbStats.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketGbbStats::CPacketGbbStats(const GbbStatsData* data)
    : NetPacketBase(data, sizeof(GbbStatsData)) {
}

// The retail deleting destructor 0x140217940 inlines this body while vf04 calls the
// out-of-line copy 0x140217930; one unit at /Ob1 cannot give both. Inline is kept
// because the deleting destructor was exact first (see issue #806).
CPacketGbbStats::~CPacketGbbStats() {
}

CPacketGbbStats* CPacketGbbStats::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbStats(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
