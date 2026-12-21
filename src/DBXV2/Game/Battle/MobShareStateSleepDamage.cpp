#include "Game/Battle/MobShareStateSleepDamage.h"

#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

// Sleep (GUESS: names).
const int BAC_SLEEP = 0xb5;       // 0xb6 in the air
const int BAC_SLEEP_WAKE = 0x53;
const int BAD_STATUS_SLEEP = 0xf;

struct SleepAura;
struct SleepStatusObj;

extern "C" {
extern void* g_141568368;  // vfx manager

void sub_140963930(void* manager, MobVfxOwner* owner, unsigned int mask, int arg3);
void MobClearBadStatus(Mob* mob, int statusId);         // 0x1400c3b90
void MobPlayAction(Mob* mob, int bacId);                // 0x1400c3be0
int IsMobRemote(Mob* mob);                              // 0x1400d02d0
void MobSetBadStatus(Mob* mob, int statusId);           // 0x1400da8c0
void MobSetPitch(Mob* mob, float pitch, int flag);      // 0x1400e7950
void MobAuraSet(SleepAura* aura, int a2, int a3);       // 0x140102af0
void MobAuraHide(SleepAura* aura);                      // 0x1401025c0
void MobAuraShow(SleepAura* aura);                      // 0x140102950
void MobStatusEnd(SleepStatusObj* obj);                 // 0x14011cc80
void MobStatusBegin(SleepStatusObj* obj);               // 0x14011cc90
void MobStatusClear(SleepStatusObj* obj);               // 0x14011ccb0
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(mob) + offset);
}
inline int IsRemoteControlled(Mob* mob) {
    return IsMobRemote(mob) != 0 && MobField<int>(mob, 0x273c) == 1;
}
inline bool AuraActive(Mob* mob) {
    return (MobField<uint8_t>(mob, 0xb0) & 0x10) != 0 || MobField<int>(MobField<Mob*>(mob, 0xa00), 0xc) >= 0;
}
// Current action frame, from the 16.16 counter at Mob+0x12a0.
inline float ActionFrame(Mob* mob) {
    int fixed = MobField<int>(mob, 0x12a0);
    return static_cast<float>(fixed & 0xffff) * (1.0f / 65536.0f) + static_cast<float>(fixed >> 16);
}
inline void StepTimer(int& timer, float dt) {
    timer -= static_cast<int>(static_cast<int64_t>(dt * 3932160.0f));
}

}  // namespace

// 0x140135460
void MobShareStateSleepDamage::OnExit() {
    MobClearBadStatus(m_mob08, BAD_STATUS_SLEEP);
    if (AuraActive(m_mob08)) {
        MobAuraShow(MobField<SleepAura*>(m_mob08, 0xa00));
    }
    SleepStatusObj* status = MobField<SleepStatusObj*>(m_mob08, 0x11a8);
    if (status != nullptr) {
        MobStatusEnd(status);
        MobStatusClear(status);
    }
}

// 0x1401354d0
void MobShareStateSleepDamage::OnEnter() {
    MobStateShareBase::OnEnter();
    MobAuraSet(MobField<SleepAura*>(m_mob08, 0xa00), 1, 1);
    SleepStatusObj* status = MobField<SleepStatusObj*>(m_mob08, 0x11a8);
    if (status != nullptr) {
        MobStatusBegin(status);
    }
    sub_140963930(g_141568368, m_mob08->GetVfxOwner(), 0xffffffff, -1);
    MobSetBadStatus(m_mob08, BAD_STATUS_SLEEP);
    if (IsRemoteControlled(m_mob08)) {
        return;
    }
    MobPlayAction(m_mob08, BAC_SLEEP + ((MobField<uint32_t>(m_mob08, 0x54) & 0x30) != 0 ? 1 : 0));
    m_sleepTime28 = static_cast<int>(MobField<float>(m_mob08, 0x1df0) * 65536.0f);
    m_waking2c = 0;
    MobSetPitch(m_mob08, 0.0f, 0);
    if (AuraActive(m_mob08)) {
        MobAuraHide(MobField<SleepAura*>(m_mob08, 0xa00));
    }
}

// 0x1401355e0
int MobShareStateSleepDamage::OnUpdate(float dt) {
    if (IsRemoteControlled(m_mob08)) {
        return 0;
    }
    if (IsMobRemote(m_mob08) != 0) {
        return 0;
    }
    int next = CheckCancelTransition();
    if (next != 0) {
        return next;
    }
    if (GetMobAction()->IsCurrentAnimFinished() != 0) {
        return CheckMovementOrIdle(0, 0);
    }
    // The sleep timer runs once the fall-asleep part (138 frames) is over.
    if (ActionFrame(m_mob08) >= 138.0f) {
        if (m_sleepTime28 <= 0 && m_waking2c == 0) {
            MobPlayAction(m_mob08, BAC_SLEEP_WAKE);
            m_waking2c = 1;
        }
        StepTimer(m_sleepTime28, dt);
    }
    return 0;
}

// 0x1401356e0
void MobShareStateSleepDamage::Reset() {
    m_waking2c = 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
