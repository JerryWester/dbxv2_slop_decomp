#include "Game/Battle/NeGbbSelectableSkillSync.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketGbbSelectableSkillSync::CPacketGbbSelectableSkillSync(const GbbSelectableSkillSyncData* data)
    : NetPacketBase(data, sizeof(GbbSelectableSkillSyncData)) {
}

// External in the event TU; inlined into the packet deleting wrapper with /Ob2 (#906).
CPacketGbbSelectableSkillSync::~CPacketGbbSelectableSkillSync() {
}

CPacketGbbSelectableSkillSync* CPacketGbbSelectableSkillSync::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbSelectableSkillSync(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
