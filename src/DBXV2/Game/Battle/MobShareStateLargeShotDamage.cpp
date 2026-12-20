#include "Game/Battle/MobShareStateLargeShotDamage.h"

#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

// Knocked back by a large shot (GUESS: name).
const int BAC_LARGE_SHOT_DAMAGE = 0x126;

extern "C" {
extern void* g_141568368;  // vfx manager
extern void* g_14157f980;

void sub_140963930(void* manager, MobVfxOwner* owner, unsigned int mask, int arg3);
void sub_14079c2e0(void* manager, MobVfxOwner* owner);
void MobPlayAction(Mob* mob, int bacId);                  // 0x1400c3be0
int IsMobRemote(Mob* mob);                                // 0x1400d02d0
void MobApplyStaminaBreak(Mob* mob, float value, int flag);  // 0x1400d8f50
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(mob) + offset);
}
inline int IsRemoteControlled(Mob* mob) {
    return IsMobRemote(mob) != 0 && MobField<int>(mob, 0x273c) == 1;
}
inline int MobIsStaminaEmpty(Mob* mob) {
    typedef int (__fastcall *Fn)(Mob*, int);
    return reinterpret_cast<Fn>((*reinterpret_cast<void***>(mob))[0x100 / 8])(mob, -1);
}

}  // namespace

// 0x140130190
void MobShareStateLargeShotDamage::OnExit() {
    MobVfxOwner* owner = m_mob08->GetVfxOwner();
    if (owner != nullptr) {
        sub_140963930(g_141568368, owner, 1, -1);
        sub_14079c2e0(g_14157f980, owner);
    }
}

// 0x1401301e0
void MobShareStateLargeShotDamage::OnEnter() {
    MobStateShareBase::OnEnter();
    if (IsRemoteControlled(m_mob08)) {
        return;
    }
    if (MobIsStaminaEmpty(m_mob08) != 0 && m_mob08->Func0CFFE0() == 0) {
        MobApplyStaminaBreak(m_mob08, -1.0f, 0);
    }
    if (MobField<int>(m_mob08, 0x1288) != BAC_LARGE_SHOT_DAMAGE) {
        MobPlayAction(m_mob08, BAC_LARGE_SHOT_DAMAGE);
    }
}

// 0x140130270
int MobShareStateLargeShotDamage::OnUpdate(float dt) {
    if (IsMobRemote(m_mob08) != 0) {
        return 0;
    }
    MobAction* action = GetMobAction();
    if (action->m_actionIdB8 != BAC_LARGE_SHOT_DAMAGE) {
        return MOB_STATE_FW;
    }
    if (action->IsCurrentAnimFinished() != 0) {
        return 0x1f;
    }
    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
