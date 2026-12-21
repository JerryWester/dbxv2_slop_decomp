#include "Game/Battle/MobShareStateJustGuard.h"
#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

// 16.16 fixed-point frames per second: 60.0f * 65536.0f = 3932160.0f (0x4a700000).
static const float kFixedFramesPerSec = 3932160.0f;

struct JustGuardVfxParam {
    JustGuardVfxParam() {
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
static_assert(sizeof(JustGuardVfxParam) == 0x80, "JustGuardVfxParam size");

extern "C" {
extern void* g_vfxMgr141568368;                                                       // 0x141568368
extern void* g_guardEvent14157f0b8;                                                   // 0x14157f0b8

Eva::EmVector* MobGetCenterPos(Mob* mob, Eva::EmVector* outPos);                      // 0x1400c8550
void SpawnBattleVfx(void* vfxMgr, const JustGuardVfxParam* param, int a3, int a4, int a5, int a6, int a7);  // 0x140965080
void MobSoundPlay(void* sound9d8, int a2, int seId, int a4);                          // 0x1401162c0
void NotifyJustGuard(void* mgr, int mobIndex);                                        // 0x140178c80
void MobOnJustGuardStart(Mob* mob);                                                   // 0x1400d9910
void MobSetHitstopFlash(Mob* mob, float frames);                                      // 0x1400d5390
int IsMobRemote(Mob* mob);                                                            // 0x1400d02d0
void MobAddKi(Mob* mob, float amount, int flag);                                      // 0x1400c0c90
void MobPlayAction(Mob* mob, int bacId);                                              // 0x1400c3be0
}

inline uint32_t& MobFlags78(Mob* mob) {
    return *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(mob) + 0x78);
}
inline Command* MobCommand(Mob* mob) {
    return *reinterpret_cast<Command**>(reinterpret_cast<uint8_t*>(mob) + 0x4e8);
}
inline void* MobSound9D8(Mob* mob) {
    return *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(mob) + 0x9d8);
}
inline void* MobVfxOwner9E0(Mob* mob) {
    return reinterpret_cast<uint8_t*>(mob) + 0x9e0;
}
inline MobAction* MobActionPtr(Mob* mob) {
    return reinterpret_cast<MobAction*>(reinterpret_cast<uint8_t*>(mob) + 0x11d0);
}
inline int& MobAnimTimeScale12C8(Mob* mob) {
    return *reinterpret_cast<int*>(reinterpret_cast<uint8_t*>(mob) + 0x12c8);
}
inline Mob* MobLastAttacker1E20(Mob* mob) {
    return *reinterpret_cast<Mob**>(reinterpret_cast<uint8_t*>(mob) + 0x1e20);
}
inline float& MobJustGuardGrace1E98(Mob* mob) {
    return *reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(mob) + 0x1e98);
}

}  // namespace

// 0x14012fd70
void MobShareStateJustGuard::OnEnter() {
    MobStateShareBase::OnEnter();

    void* vfxMgr = g_vfxMgr141568368;
    JustGuardVfxParam vfxParam;
    Eva::EmVector centerPos;
    vfxParam.m_pos10 = *MobGetCenterPos(m_mob08, &centerPos);
    vfxParam.m_owner08 = MobVfxOwner9E0(m_mob08);
    vfxParam.m_dir20 = Eva::EmMathConst::vW;
    vfxParam.m_effectId00 = 0x20;
    SpawnBattleVfx(vfxMgr, &vfxParam, 0, 0, 0, -1, -1);

    vfxParam.m_effectId00 = 0x244;
    SpawnBattleVfx(vfxMgr, &vfxParam, 1, -1, 0, -1, -1);

    MobSoundPlay(MobSound9D8(m_mob08), 0, 0x35, 0);

    if (MobLastAttacker1E20(m_mob08) != nullptr) {
        NotifyJustGuard(g_guardEvent14157f0b8, m_mob08->GetIndex());
    }

    MobOnJustGuardStart(m_mob08);
    MobFlags78(m_mob08) |= 0x100u;
    MobSetHitstopFlash(m_mob08, 4.0f);

    float grace = 20.0f;
    if (IsMobRemote(m_mob08) != 0) {
        grace = 25.0f;
    }
    MobJustGuardGrace1E98(m_mob08) = grace;

    if (IsMobRemote(m_mob08) == 0) {
        MobAddKi(m_mob08, 100.0f, 0);
        int loopId = GetGuardLoopBacId();
        MobPlayAction(m_mob08, loopId);
        m_freezeTimer28 = 0x40000;
    }
}

// 0x14012ffb0
void MobShareStateJustGuardDamage::OnEnter() {
    MobStateShareBase::OnEnter();
    Mob* mob = m_mob08;
    m_phase28 = 0;
    m_hitstopTimer2c = 0x140000;
    m_savedAnimSpeed30 = MobAnimTimeScale12C8(mob);
    MobAnimTimeScale12C8(mob) = 0;
}

// 0x14012fff0
int MobShareStateJustGuard::OnUpdate(float dt) {
    if (IsMobRemote(m_mob08) != 0) {
        return 0;
    }

    m_freezeTimer28 -= static_cast<int>(static_cast<int64_t>(dt * kFixedFramesPerSec));
    if (m_freezeTimer28 <= 0) {
        if (MobCommand(m_mob08)->vf09() != 0) {
            return MOB_STATE_GUARD;
        }
        return CheckMovementOrIdle(0, 0);
    }

    return 0;
}

// 0x140130070
int MobShareStateJustGuardDamage::OnUpdate(float dt) {
    if (IsMobRemote(m_mob08) != 0) {
        return 0;
    }

    switch (m_phase28) {
        case 0:
            m_hitstopTimer2c -= static_cast<int>(static_cast<int64_t>(dt * kFixedFramesPerSec));
            if (m_hitstopTimer2c <= 0) {
                MobAnimTimeScale12C8(m_mob08) = m_savedAnimSpeed30;
                m_phase28 = 1;
            }
            break;
        case 1:
            if (MobActionPtr(m_mob08)->IsCurrentAnimFinished() != 0) {
                return CheckMovementOrIdle(0, 0);
            }
            break;
    }

    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
