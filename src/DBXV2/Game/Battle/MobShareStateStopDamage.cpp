#include "Game/Battle/MobShareStateStopDamage.h"

#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

const int BAD_STATUS_STOP = 0x11;  // GUESS: name

struct StopVfxParam {
    StopVfxParam() {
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
static_assert(sizeof(StopVfxParam) == 0x80, "StopVfxParam size");

struct StopAura;
struct StopStatusObj;

struct StopBody {
    void SetFrozen(int frozen, int a2) {
        typedef void (__fastcall *Fn)(StopBody*, int, int);
        reinterpret_cast<Fn>((*reinterpret_cast<void***>(this))[0x1a8 / 8])(this, frozen, a2);
    }
};

// The battle manager's fighter table.
struct StopBattleMgr {
    std::uint8_t m_pad0000[0x3a58];
    Mob* m_mobs3a58[14];  // +0x3a58
};

struct StopSoundMgr {
    std::uint8_t m_pad000[0x178];
    int m_voice178;  // +0x178
};

extern "C" {
extern void* g_141568368;              // vfx manager
extern void* g_14157f980;              // camera effect manager
extern StopBattleMgr* g_1415681c0;     // battle manager

void sub_140963930(void* manager, MobVfxOwner* owner, unsigned int mask, int arg3);
void sub_14079c2e0(void* manager, MobVfxOwner* owner);
void SpawnBattleVfx(void* vfxMgr, const StopVfxParam* param, int a3, int a4, int a5, int a6, int a7);  // 0x140965080
void MobClearBadStatus(Mob* mob, int statusId);                       // 0x1400c3b90
int MobGetAttackKind(Mob* attacker);                                  // 0x1400c8770
int MobGetAttackVoice(Mob* attacker);                                 // 0x1400c8700
int MobGetControlKind(Mob* mob);                                      // 0x1400c9340
int IsMobRemote(Mob* mob);                                            // 0x1400d02d0
void MobStopFreezeEnd(Mob* mob);                                      // 0x1400d5630
void MobStopFreezeBegin(Mob* mob);                                    // 0x1400d55a0
void MobSetAnimSpeed(Mob* mob, float speed);                          // 0x1400d70a0
void MobSetBadStatus(Mob* mob, int statusId);                         // 0x1400da8c0
void MobStopMotion(Mob* mob);                                         // 0x1400d9910
void MobAuraSet(StopAura* aura, int a2, int a3);                      // 0x140102af0
void MobAuraHide(StopAura* aura);                                     // 0x1401025c0
void MobAuraPause(StopAura* aura);                                    // 0x1401027b0
void MobAuraShow(StopAura* aura);                                     // 0x140102950
void MobStatusEnd(StopStatusObj* obj);                                // 0x14011cc80
void MobStatusBegin(StopStatusObj* obj);                              // 0x14011cc90
void MobStatusClear(StopStatusObj* obj);                              // 0x14011ccb0
void MobSoundPlayAt(StopSoundMgr* sound, int a2, int a3, Eva::EmVector pos, Eva::EmVector dir, int a6);  // 0x140116350
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(mob) + offset);
}
inline int IsRemoteControlled(Mob* mob) {
    return IsMobRemote(mob) != 0 && MobField<int>(mob, 0x273c) == 1;
}
inline int IsCpuControlled(Mob* mob) {
    switch (MobGetControlKind(mob)) {
    case 1:
    case 3:
        return 1;
    default:
        return 0;
    }
}
inline bool AuraActive(Mob* mob) {
    return (MobField<uint8_t>(mob, 0xb0) & 0x10) != 0 || MobField<int>(MobField<Mob*>(mob, 0xa00), 0xc) >= 0;
}

}  // namespace

// 0x1401368a0
void MobShareStateStopDamage::OnExit() {
    MobClearBadStatus(m_mob08, BAD_STATUS_STOP);
    if (AuraActive(m_mob08)) {
        MobAuraShow(MobField<StopAura*>(m_mob08, 0xa00));
    }
    MobSetAnimSpeed(m_mob08, m_savedAnimSpeed2c);
    MobStopFreezeEnd(m_mob08);
    StopBody* body = MobField<StopBody*>(m_mob08, 0x4d8);
    if (body != nullptr) {
        body->SetFrozen(0, 0);
    }
    int attacker = m_attacker38;
    if (attacker > -1 && static_cast<unsigned int>(m_attackerVoice3c) <= 8u && g_1415681c0 != nullptr &&
        static_cast<unsigned int>(attacker) < 14u) {
        Mob* other = g_1415681c0->m_mobs3a58[attacker];
        if (other != nullptr) {
            StopSoundMgr* sound = MobField<StopSoundMgr*>(other, 0x9d8);
            if (sound != nullptr) {
                sound->m_voice178 = m_attackerVoice3c;
                MobSoundPlayAt(sound, 0xa, 3, MobField<Eva::EmVector>(m_mob08, 0x1a70),
                               MobField<Eva::EmVector>(m_mob08, 0x1cd0), 0);
                sound->m_voice178 = -1;
            }
        }
    }
    StopStatusObj* status = MobField<StopStatusObj*>(m_mob08, 0x11a8);
    if (status != nullptr) {
        MobStatusEnd(status);
        MobStatusClear(status);
    }
}

// 0x1401369e0
void MobShareStateStopDamage::OnEnter() {
    MobStateShareBase::OnEnter();
    m_stopTime28 = 0;
    MobAuraSet(MobField<StopAura*>(m_mob08, 0xa00), 1, 1);
    m_stopTime28 = static_cast<int>(MobField<float>(m_mob08, 0x1df0) * 65536.0f);
    m_savedAnimSpeed2c = MobField<float>(m_mob08, 0x12c8);
    if (AuraActive(m_mob08)) {
        MobAuraHide(MobField<StopAura*>(m_mob08, 0xa00));
    }
    StopStatusObj* status = MobField<StopStatusObj*>(m_mob08, 0x11a8);
    if (status != nullptr) {
        MobStatusBegin(status);
    }
    sub_140963930(g_141568368, m_mob08->GetVfxOwner(), 0x10e4, -1);
    {
        StopVfxParam param;
        param.m_effectId00 = -1;
        param.m_owner08 = m_mob08->GetVfxOwner();
        SpawnBattleVfx(g_141568368, &param, 0, 1, 1, 1, -1);
        SpawnBattleVfx(g_141568368, &param, 0, 2, 1, 1, -1);
    }
    sub_14079c2e0(g_14157f980, m_mob08->GetVfxOwner());
    MobAuraPause(MobField<StopAura*>(m_mob08, 0xa00));
    MobSetBadStatus(m_mob08, BAD_STATUS_STOP);
    MobSetAnimSpeed(m_mob08, 0.0f);
    MobField<Eva::EmVector>(m_mob08, 0x1a90) = Eva::EmMathConst::vW;
    MobField<Eva::EmVector>(m_mob08, 0x1aa0) = Eva::EmMathConst::vW;
    MobStopMotion(m_mob08);
    StopBody* body = MobField<StopBody*>(m_mob08, 0x4d8);
    if (body != nullptr) {
        body->SetFrozen(1, 0);
    }
    m_attacker38 = -1;
    m_attackerVoice3c = -1;
    Mob* attacker = MobField<Mob*>(m_mob08, 0x1e20);
    if (attacker != nullptr && MobGetAttackKind(attacker) == 0x5aa) {
        m_attacker38 = MobField<int>(attacker, 0x44);
        m_attackerVoice3c = MobGetAttackVoice(attacker);
    }
    m_mob08->vf78(-1, 0);
    if (MobField<int>(m_mob08, 0x287c) >= 0) {
        MobStopFreezeBegin(m_mob08);
        Command* command = MobField<Command*>(m_mob08, 0x4e8);
        if (command != nullptr) {
            command->ResetBcmState();
        }
    }
    if (IsRemoteControlled(m_mob08)) {
        return;
    }
    m_mash34 = MobField<float>(m_mob08, 0x1df4);
    m_canMash30 = m_mash34 > 0.0f;
}

// 0x140136d00
int MobShareStateStopDamage::OnUpdate(float dt) {
    if (IsMobRemote(m_mob08) != 0) {
        return 0;
    }
    int next = CheckCancelTransition();
    if (next != 0) {
        return next;
    }
    int timeLeft = m_stopTime28;
    if (m_canMash30 != 0) {
        float mash;
        if (IsCpuControlled(m_mob08) != 0) {
            mash = MobField<Eva::EmRandom>(m_mob08, 0x90).GetFlt() * 0.166f;
        } else {
            mash = MobField<Command*>(m_mob08, 0x4e8)->vf35();
        }
        m_mash34 -= mash;
        if (m_mash34 < 0.0f) {
            return CheckMovementOrIdle(0, 0);
        }
    }
    if (timeLeft <= 0) {
        return CheckMovementOrIdle(0, 0);
    }
    if (m_mob08->vf62() != 0) {
        return CheckMovementOrIdle(0, 0);
    }
    m_stopTime28 -= static_cast<int>(static_cast<int64_t>(dt * 3932160.0f));
    return 0;
}

// 0x140136e00
void MobShareStateStopDamage::Reset() {
    m_attacker38 = -1;
    m_attackerVoice3c = -1;
    m_savedAnimSpeed2c = 0.0f;
    m_canMash30 = 0;
    m_mash34 = 0.0f;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
