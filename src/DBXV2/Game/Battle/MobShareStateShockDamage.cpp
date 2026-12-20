#include "Game/Battle/MobShareStateShockDamage.h"

#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

// Electric shock (GUESS: names).
const int BAC_SHOCK_DAMAGE = 0xb3;
const int BAD_STATUS_SHOCK = 0xe;

struct ShockAura;
struct ShockStatusObj;

extern "C" {
extern void* g_141568368;  // vfx manager

void sub_140963930(void* manager, MobVfxOwner* owner, unsigned int mask, int arg3);
void MobClearBadStatus(Mob* mob, int statusId);                  // 0x1400c3b90
void MobPlayAction(Mob* mob, int bacId);                         // 0x1400c3be0
int IsMobLocal(Mob* mob);                                        // 0x1400d0210
int IsMobRemote(Mob* mob);                                       // 0x1400d02d0
void MobSetAirborne(Mob* mob);                                   // 0x1400da800
void MobSetBadStatus(Mob* mob, int statusId);                    // 0x1400da8c0
void MobAuraSet(ShockAura* aura, int a2, int a3);                // 0x140102af0
void MobAuraUpdate810(ShockAura* aura);                          // 0x140102810
void ShockStatusEnd(ShockStatusObj* obj);                        // 0x14011cc80
void ShockStatusBegin(ShockStatusObj* obj);                      // 0x14011cc90
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(mob) + offset);
}
inline int IsRemoteControlled(Mob* mob) {
    return IsMobRemote(mob) != 0 && MobField<int>(mob, 0x273c) == 1;
}

}  // namespace

// 0x1401334d0
void MobShareStateShockDamage::OnExit() {
    MobClearBadStatus(m_mob08, BAD_STATUS_SHOCK);
    if ((MobField<uint8_t>(m_mob08, 0xb0) & 0x10) != 0 || MobField<int>(MobField<Mob*>(m_mob08, 0xa00), 0xc) >= 0) {
        MobAuraUpdate810(MobField<ShockAura*>(m_mob08, 0xa00));
    }
    ShockStatusObj* status = MobField<ShockStatusObj*>(m_mob08, 0x11a8);
    if (status != nullptr) {
        ShockStatusEnd(status);
    }
}

// 0x140133530
void MobShareStateShockDamage::OnEnter() {
    MobStateShareBase::OnEnter();
    m_shockTime28 = 0;
    MobAuraSet(MobField<ShockAura*>(m_mob08, 0xa00), 1, 1);
    ShockStatusObj* status = MobField<ShockStatusObj*>(m_mob08, 0x11a8);
    if (status != nullptr) {
        ShockStatusBegin(status);
    }
    sub_140963930(g_141568368, m_mob08->GetVfxOwner(), 0xffffffff, -1);
    MobSetBadStatus(m_mob08, BAD_STATUS_SHOCK);
    if (IsRemoteControlled(m_mob08)) {
        return;
    }
    m_shockTime28 = static_cast<int>(MobField<float>(m_mob08, 0x1df0) * 65536.0f);
    MobSetAirborne(m_mob08);
    MobPlayAction(m_mob08, BAC_SHOCK_DAMAGE);
}

// 0x140133600
int MobShareStateShockDamage::OnUpdate(float dt) {
    if (IsRemoteControlled(m_mob08)) {
        return 0;
    }
    int next = CheckCancelTransition();
    if (next != 0) {
        return next;
    }
    if (GetMobAction()->IsCurrentAnimFinished() != 0) {
        return CheckMovementOrIdle(0, 0);
    }
    if (IsMobLocal(m_mob08) != 0 && GetMobAction()->m_actionIdB8 == BAC_SHOCK_DAMAGE) {
        if (m_shockTime28 <= 0) {
            return CheckMovementOrIdle(0, 0);
        }
        m_shockTime28 -= static_cast<int>(static_cast<int64_t>(dt * 3932160.0f));
    }
    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
