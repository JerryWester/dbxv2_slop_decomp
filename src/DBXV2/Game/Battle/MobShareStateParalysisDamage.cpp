#include "Game/Battle/MobShareStateParalysisDamage.h"

#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

// Paralysis (GUESS: names).
const int BAC_PARALYSIS_LOOP = 0xb7;
const int BAC_PARALYSIS_END = 0xb8;
const int BAD_STATUS_PARALYSIS = 0x10;

struct ParalysisAura;

struct ParalysisStatusObj {
    uint8_t m_pad00[0xd0];
    int m_active0d0;  // +0xd0
};

extern "C" {
extern void* g_141568368;  // vfx manager

void sub_140963930(void* manager, MobVfxOwner* owner, unsigned int mask, int arg3);
void* GetBattleVoiceMgr();                                         // 0x140064940
void GetStatusTimeScale(void* mgr, Mob* mob, float* scale);        // 0x140064f30
void MobClearBadStatus(Mob* mob, int statusId);                    // 0x1400c3b90
void MobPlayAction(Mob* mob, int bacId);                           // 0x1400c3be0
int IsMobRemote(Mob* mob);                                         // 0x1400d02d0
void MobSetAirborne(Mob* mob);                                     // 0x1400da800
void MobSetBadStatus(Mob* mob, int statusId);                      // 0x1400da8c0
void MobAuraSet(ParalysisAura* aura, int a2, int a3);              // 0x140102af0
void MobAuraUpdate810(ParalysisAura* aura);                        // 0x140102810
void ParalysisStatusEnd(ParalysisStatusObj* obj);                  // 0x14011ccd0
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(mob) + offset);
}
inline int IsRemoteControlled(Mob* mob) {
    return IsMobRemote(mob) != 0 && MobField<int>(mob, 0x273c) == 1;
}

}  // namespace

// 0x1401311a0
void MobShareStateParalysisDamage::OnExit() {
    MobClearBadStatus(m_mob08, BAD_STATUS_PARALYSIS);
    if ((MobField<uint8_t>(m_mob08, 0xb0) & 0x10) != 0 || MobField<int>(MobField<Mob*>(m_mob08, 0xa00), 0xc) >= 0) {
        MobAuraUpdate810(MobField<ParalysisAura*>(m_mob08, 0xa00));
    }
    ParalysisStatusObj* status = MobField<ParalysisStatusObj*>(m_mob08, 0x11a8);
    if (status->m_active0d0 != 0) {
        ParalysisStatusEnd(status);
    }
}

// 0x140131210
void MobShareStateParalysisDamage::OnEnter() {
    MobStateShareBase::OnEnter();
    m_paralysisTime28 = 0;
    MobAuraSet(MobField<ParalysisAura*>(m_mob08, 0xa00), 1, 1);
    sub_140963930(g_141568368, m_mob08->GetVfxOwner(), 0xffffffff, -1);
    MobSetBadStatus(m_mob08, BAD_STATUS_PARALYSIS);
    if (IsRemoteControlled(m_mob08)) {
        return;
    }
    m_paralysisTime28 = static_cast<int>(MobField<float>(m_mob08, 0x1df0) * 65536.0f);
    MobSetAirborne(m_mob08);
    MobPlayAction(m_mob08, BAC_PARALYSIS_LOOP);
}

// 0x1401312d0
int MobShareStateParalysisDamage::OnUpdate(float dt) {
    if (IsMobRemote(m_mob08) != 0) {
        return 0;
    }
    int next = CheckCancelTransition();
    if (next != 0) {
        return next;
    }
    if (GetMobAction()->m_actionIdB8 == BAC_PARALYSIS_END && GetMobAction()->IsCurrentAnimFinished() != 0) {
        return CheckMovementOrIdle(0, 0);
    }
    if (GetMobAction()->m_actionIdB8 == BAC_PARALYSIS_LOOP) {
        if (m_paralysisTime28 <= 0) {
            MobPlayAction(m_mob08, BAC_PARALYSIS_END);
            return 0;
        }
        float scale = 1.0f;
        void* mgr = GetBattleVoiceMgr();
        if (mgr != nullptr) {
            GetStatusTimeScale(mgr, m_mob08, &scale);
        }
        m_paralysisTime28 -= static_cast<int>(static_cast<int64_t>(dt / scale * 3932160.0f));
    }
    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
