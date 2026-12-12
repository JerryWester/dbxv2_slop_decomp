#include "Game/Battle/NeGbbSelectableSkillChange.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketGbbSelectableSkillChange::CPacketGbbSelectableSkillChange(const GbbSelectableSkillChangeData* data)
    : NetPacketBase(data, sizeof(GbbSelectableSkillChangeData)) {
}

CPacketGbbSelectableSkillChangeSynced::CPacketGbbSelectableSkillChangeSynced(
    const GbbSelectableSkillChangeSyncedData* data)
    : NetPacketBase(data, sizeof(GbbSelectableSkillChangeSyncedData)) {
}

// External to the event/notice TUs; inlined into packet wrappers with /Ob2 (#912).
CPacketGbbSelectableSkillChange::~CPacketGbbSelectableSkillChange() {
}

CPacketGbbSelectableSkillChangeSynced::~CPacketGbbSelectableSkillChangeSynced() {
}

CPacketGbbSelectableSkillChange* CPacketGbbSelectableSkillChange::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbSelectableSkillChange(data, size);
}

CPacketGbbSelectableSkillChangeSynced* CPacketGbbSelectableSkillChangeSynced::Create(const void* data,
                                                                                     int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbSelectableSkillChangeSynced(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
