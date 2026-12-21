#include "Game/Battle/MobShareStateCmnReaction.h"

#include <cstdint>

#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

extern "C" {
extern void* g_141568368;  // vfx manager
extern void* g_14157f980;  // camera effect manager

void MobPlayAction(Mob* mob, int bacId);                                             // 0x1400c3be0
int IsMobRemote(Mob* mob);                                                           // 0x1400d02d0
void MobSetHitstopFlash(Mob* mob, float frames);                                             // 0x1400d5390
void MobSetFaceDir(Mob* mob, const Eva::EmVector* dir, int flag);                    // 0x1400d8e90
void sub_14079c2e0(void* manager, MobVfxOwner* owner);
void sub_140963930(void* manager, MobVfxOwner* owner, unsigned int mask, int arg3);
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<std::uint8_t*>(mob) + offset);
}

inline int IsRemoteControlled(Mob* mob) {
    return IsMobRemote(mob) != 0 && MobField<int>(mob, 0x273c) == 1;
}

}  // namespace

// 0x140124ce0
void MobShareStateCmnReaction::OnEnter() {
    MobStateShareBase::OnEnter();
    Mob* mob = m_mob08;
    int bacId = static_cast<int>(MobField<float>(mob, 0x1df0));  // the hit names the action
    if (!IsRemoteControlled(mob)) {
        MobPlayAction(m_mob08, bacId);
    }
    m_knockedOut28 = m_mob08->vf62();
    m_falls2c = 0;
    if (MobField<int>(m_mob08, 0x1288) == 0xc2) {
        m_falls2c = 1;
        if (MobField<Mob*>(m_mob08, 0x1e20) != nullptr) {
            Eva::EmVector blow = MobField<Eva::EmVector>(m_mob08, 0x1d70);
            Eva::EmVector dir(-blow.x, -blow.y, -blow.z, -blow.w);
            MobSetFaceDir(m_mob08, &dir, 1);
        }
    }
    sub_140963930(g_141568368, m_mob08->GetVfxOwner(), 0x10e4, -1);
    sub_14079c2e0(g_14157f980, m_mob08->GetVfxOwner());
}

// 0x140124e00
int MobShareStateCmnReaction::OnUpdate(float) {
    if (IsRemoteControlled(m_mob08)) {
        return 0;
    }
    int next = CheckCancelTransition();
    if (next != 0) {
        return next;
    }
    if (m_knockedOut28 != 0 && m_falls2c != 0) {
        MobSetHitstopFlash(m_mob08, 45.0f);
        return MOB_STATE_FLOAT_DOWN;
    }
    if (GetMobAction()->IsCurrentAnimFinished() != 0) {
        if (m_knockedOut28 != 0) {
            return MOB_STATE_DOWN;
        }
        if (m_falls2c != 0) {
            return MOB_STATE_WAKEUP;
        }
        if (GetMobAction()->IsCurrentAnimFinished() != 0) {
            return CheckMovementOrIdle(0, 0);
        }
    }
    return 0;
}

// 0x140124ee0
void MobShareStateCmnReaction::Reset() {
    m_knockedOut28 = 0;
    m_falls2c = 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
