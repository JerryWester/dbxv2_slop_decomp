#include "Game/Battle/MobShareStateTimeStopDamage.h"

#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

const int BAD_STATUS_TIME_STOP = 0x1f;    // GUESS: name
const int BAC_TIME_STOP_RELEASE = 0x8e;  // GUESS: name

struct TimeStopVfxParam {
    TimeStopVfxParam() {
        m_effectId00 = 0;
        m_owner08 = nullptr;
        m_pos10 = Eva::EmMathConst::vW;
        m_dir20 = Eva::EmMathConst::vY;
        m_rot30 = Eva::EmMathConst::vW;
        m_scale40 = Eva::EmMathConst::vOne;
        m_unk54 = 0.0f;
        m_unk50 = 0;
        m_unk58 = 0;
        m_unk5c = 0;
        m_unk60 = 0;
        m_unk64 = -1;
        m_unk68 = 0;
        Eva::EmVector zero;
        zero.x = 0.0f;
        zero.y = 0.0f;
        zero.z = 0.0f;
        zero.w = 0.0f;
        m_unk70 = zero;
    }

    int m_effectId00;         // +0x00
    int m_pad04;              // +0x04
    void* m_owner08;          // +0x08 (&Mob::m_vfxOwner9e0)
    Eva::EmVector m_pos10;    // +0x10
    Eva::EmVector m_dir20;    // +0x20
    Eva::EmVector m_rot30;    // +0x30
    Eva::EmVector m_scale40;  // +0x40
    int m_unk50;              // +0x50
    float m_unk54;            // +0x54
    uint16_t m_unk58;         // +0x58
    uint16_t m_pad5a;         // +0x5a
    uint32_t m_unk5c;         // +0x5c
    uint32_t m_unk60;         // +0x60
    int m_unk64;              // +0x64
    int m_unk68;              // +0x68
    int m_pad6c;              // +0x6c
    Eva::EmVector m_unk70;    // +0x70
};
static_assert(sizeof(TimeStopVfxParam) == 0x80, "TimeStopVfxParam size");

struct TimeStopAura;
struct TimeStopStatusObj;

struct TimeStopBody {
    void SetFrozen(int frozen, int a2) {
        typedef void (__fastcall *Fn)(TimeStopBody*, int, int);
        reinterpret_cast<Fn>((*reinterpret_cast<void***>(this))[0x1a8 / 8])(this, frozen, a2);
    }
};


extern "C" {
extern void* g_141568368;              // vfx manager
extern void* g_14157f980;              // camera effect manager

void sub_140963930(void* manager, MobVfxOwner* owner, unsigned int mask, int arg3);
void sub_14079c2e0(void* manager, MobVfxOwner* owner);
void SpawnBattleVfx(void* vfxMgr, const TimeStopVfxParam* param, int a3, int a4, int a5, int a6, int a7);  // 0x140965080
void MobClearBadStatus(Mob* mob, int statusId);                       // 0x1400c3b90
void MobPlayAction(Mob* mob, int bacId);                              // 0x1400c3be0
int IsMobRemote(Mob* mob);                                            // 0x1400d02d0
void MobStopFreezeEnd(Mob* mob);                                      // 0x1400d5630
void MobStopFreezeBegin(Mob* mob);                                    // 0x1400d55a0
void MobSetAnimSpeed(Mob* mob, float speed);                          // 0x1400d70a0
void MobSetBadStatus(Mob* mob, int statusId);                         // 0x1400da8c0
void MobStopMotion(Mob* mob);                                         // 0x1400d9910
void MobAuraSet(TimeStopAura* aura, int a2, int a3);                  // 0x140102af0
void MobAuraHide(TimeStopAura* aura);                                 // 0x1401025c0
void MobAuraPause(TimeStopAura* aura);                                // 0x1401027b0
void MobAuraShow(TimeStopAura* aura);                                 // 0x140102950
void MobStatusClear(TimeStopStatusObj* obj);                          // 0x14011ccb0
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(mob) + offset);
}
inline bool AuraActive(Mob* mob) {
    return (MobField<uint8_t>(mob, 0xb0) & 0x10) != 0 || MobField<int>(MobField<Mob*>(mob, 0xa00), 0xc) >= 0;
}

}  // namespace

// 0x140137b40
MobShareStateTimeStopDamageBase::MobShareStateTimeStopDamageBase(Mob* mob, int stateId, int flags, const char*)
    : MobStateShareBase(mob, stateId, flags) {
    m_pulseTime28 = static_cast<int>(g_timeStopPulseInterval141487e70 * 65536.0f);
    m_pulseNow2c = 1;
}

// Folds with MobShareStateKuzureDown::OnEnter (0x140130100).
void MobShareStateTimeStopDamageBase::OnEnter() {
    MobStateShareBase::OnEnter();
}

// Folds with the shared empty body 0x14001f580.
void MobShareStateTimeStopDamageBase::Reset() {
}

// 0x140137b80
void MobShareStateTimeStopDamage::SetTimeStopEffect(int on) {
    if (on == 1) {
        sub_140963930(g_141568368, m_mob08->GetVfxOwner(), 0x10e4, -1);
        {
            TimeStopVfxParam param;
            param.m_effectId00 = -1;
            param.m_owner08 = m_mob08->GetVfxOwner();
            SpawnBattleVfx(g_141568368, &param, 0, 1, 1, 1, -1);
            SpawnBattleVfx(g_141568368, &param, 0, 2, 1, 1, -1);
        }
        sub_14079c2e0(g_14157f980, m_mob08->GetVfxOwner());
        MobAuraPause(MobField<TimeStopAura*>(m_mob08, 0xa00));
        MobSetBadStatus(m_mob08, BAD_STATUS_TIME_STOP);
    } else {
        MobClearBadStatus(m_mob08, BAD_STATUS_TIME_STOP);
    }
}

// 0x140137d20
void MobShareStateTimeStopDamage::OnExit() {
    MobClearBadStatus(m_mob08, BAD_STATUS_TIME_STOP);
    if (AuraActive(m_mob08)) {
        MobAuraShow(MobField<TimeStopAura*>(m_mob08, 0xa00));
    }
    MobSetAnimSpeed(m_mob08, m_savedAnimSpeed34);
    MobStopFreezeEnd(m_mob08);
    TimeStopBody* body = MobField<TimeStopBody*>(m_mob08, 0x4d8);
    if (body != nullptr) {
        body->SetFrozen(0, 0);
    }
    TimeStopStatusObj* status = MobField<TimeStopStatusObj*>(m_mob08, 0x11a8);
    if (status != nullptr) {
        MobStatusClear(status);
    }
    if (m_keepStopped38 == 0) {
        ReleaseTimeStop();
    }
}

// 0x140137dd0
void MobShareStateTimeStopDamageRelease::OnExit() {
    ReleaseTimeStop();
}

// 0x140137df0
void MobShareStateTimeStopDamage::OnEnter() {
    MobStateShareBase::OnEnter();
    m_stopTime30 = static_cast<int>(MobField<float>(m_mob08, 0x1df0) * 65536.0f);
    m_savedAnimSpeed34 = MobField<float>(m_mob08, 0x12c8);
    m_keepStopped38 = 0;
    MobAuraSet(MobField<TimeStopAura*>(m_mob08, 0xa00), 1, 1);
    if (AuraActive(m_mob08)) {
        MobAuraHide(MobField<TimeStopAura*>(m_mob08, 0xa00));
    }
    SetTimeStopEffect(1);
    MobSetAnimSpeed(m_mob08, 0.0f);
    MobField<Eva::EmVector>(m_mob08, 0x1a90) = Eva::EmMathConst::vW;
    MobField<Eva::EmVector>(m_mob08, 0x1aa0) = Eva::EmMathConst::vW;
    MobStopMotion(m_mob08);
    TimeStopBody* body = MobField<TimeStopBody*>(m_mob08, 0x4d8);
    if (body != nullptr) {
        body->SetFrozen(1, 0);
    }
    m_mob08->vf78(-1, 0);
    if (MobField<int>(m_mob08, 0x287c) >= 0) {
        MobStopFreezeBegin(m_mob08);
        Command* command = MobField<Command*>(m_mob08, 0x4e8);
        if (command != nullptr) {
            command->ResetBcmState();
        }
    }
    IsMobRemote(m_mob08);
}

// 0x140137f30
void MobShareStateTimeStopDamageRelease::OnEnter() {
    MobStateShareBase::OnEnter();
    MobPlayAction(m_mob08, BAC_TIME_STOP_RELEASE);
    IsMobRemote(m_mob08);
}

// 0x140137f60
int MobShareStateTimeStopDamage::OnUpdate(float dt) {
    if (IsMobRemote(m_mob08) != 0) {
        return 0;
    }
    int step = static_cast<int>(static_cast<int64_t>(dt * 3932160.0f));
    UpdatePulse(step);
    m_mob08->vf78(-1, 0);
    int next = CheckCancelTransition();
    if (next != 0) {
        return next;
    }
    if (m_stopTime30 <= 0) {
        return CheckMovementOrIdle(0, 0);
    }
    if (m_mob08->vf62() != 0) {
        return CheckMovementOrIdle(0, 0);
    }
    m_stopTime30 -= step;
    return 0;
}

// 0x140138040
int MobShareStateTimeStopDamageRelease::OnUpdate(float dt) {
    if (IsMobRemote(m_mob08) == 0) {
        UpdatePulse(static_cast<int>(static_cast<int64_t>(dt * 3932160.0f)));
        int next = CheckCancelTransition();
        if (next != 0) {
            return next;
        }
        if (GetMobAction()->IsCurrentAnimFinished() != 0) {
            return CheckMovementOrIdle(0, 0);
        }
        if (m_mob08->vf62() != 0) {
            return CheckMovementOrIdle(0, 0);
        }
    }
    return 0;
}

// 0x140138100
void MobShareStateTimeStopDamage::Reset() {
    m_stopTime30 = 0;
    m_savedAnimSpeed34 = 0.0f;
    m_keepStopped38 = 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
