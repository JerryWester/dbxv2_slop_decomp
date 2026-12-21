#include "Game/Battle/MobShareStateUseItemZenoh.h"

#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

const int BAC_USE_ITEM = 0x28;  // GUESS: name; the next id when the item's byte +0x2d is 1

struct UseItemData {
    unsigned char m_pad00[0x2d];
    unsigned char m_target2d;  // +0x2d (GUESS: 1 when it also affects allies)
};

extern "C" {
extern void* g_hudManager_14157f0b8;

UseItemData* MobGetUsedItem(Mob* mob);           // 0x1400c8290
void MobPlayAction(Mob* mob, int bacId);         // 0x1400c3be0
int IsMobRemote(Mob* mob);                       // 0x1400d02d0
void sub_140178b10(void* manager, int mobIndex);
}

inline int IsRemoteControlled(Mob* mob) {
    return IsMobRemote(mob) != 0 && *reinterpret_cast<int*>(reinterpret_cast<unsigned char*>(mob) + 0x273c) == 1;
}

}  // namespace

// 0x140139a60
void MobShareStateUseItemZenoh::OnEnter() {
    MobStateShareBase::OnEnter();
    sub_140178b10(g_hudManager_14157f0b8, m_mob08->GetIndex());
    if (IsRemoteControlled(m_mob08)) {
        return;
    }
    UseItemData* item = MobGetUsedItem(m_mob08);
    if (item != nullptr) {
        MobPlayAction(m_mob08, BAC_USE_ITEM + (item->m_target2d == 1 ? 1 : 0));
    }
}

// Folds with MobShareStateUseItem::OnUpdate (0x140139a00).
int MobShareStateUseItemZenoh::OnUpdate(float) {
    if (IsRemoteControlled(m_mob08)) {
        return 0;
    }
    if (reinterpret_cast<MobAction*>(reinterpret_cast<unsigned char*>(m_mob08) + 0x11d0)->IsCurrentAnimFinished() != 0) {
        return CheckMovementOrIdle(0, 0);
    }
    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
