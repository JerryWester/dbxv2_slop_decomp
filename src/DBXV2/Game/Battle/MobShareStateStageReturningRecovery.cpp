#include "Game/Battle/MobShareStateStageReturningRecovery.h"
#include <cstdint>
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

// The gauges at Mob+0xb0 (GUESS: names, shared with MobShareStateWakeup).
struct ReturnStatusBlock {
    unsigned char m_unknown00[0x50];
    float m_health50;
    float m_maxHealth54;
    float m_value58;
    float m_value5c;
    unsigned char m_unknown60[0xac - 0x60];
    float m_valueAc;
    unsigned char m_unknownB0[0xbc - 0xb0];
    float m_staminaBc;
    float m_maxStaminaC0;
    unsigned char m_unknownC4[0xd8 - 0xc4];
    float m_valueD8;
    unsigned char m_unknownDc[0x340 - 0xdc];
};
struct ReturnGlobalRates {
    unsigned char m_unknown00[0xf8];
    float m_returnTimeF8;
};
struct ReturnRateHolder {
    const ReturnGlobalRates* Get();  // sub_1402f5220 (GUESS: name)
};
struct ReturnBattleMgr {
    unsigned char m_unknown0000[0x6f28];
    int m_gateBusy6f28;
};

extern "C" {
extern ReturnRateHolder* g_mobRateHolder141568320;  // 0x141568320
extern ReturnBattleMgr* g_battleMgr1415681c0;       // 0x1415681c0
extern void* g_guardEvent14157f0b8;                 // 0x14157f0b8

int IsMobRemote(Mob* mob);                                                // 0x1400d02d0
void NotifyBossWakeup(void* mgr, int mobIdx);                             // 0x1401793e0
std::uint64_t MobGetStatusFlags(Mob* mob);                                // 0x1400c8b00
void MobSetGrounded(Mob* mob);                                            // 0x1400d0ed0
void MobPlayAction(Mob* mob, int bacId);                                  // 0x1400c3be0
void MobClearStageReturnVfx(Mob* mob);                                    // 0x1400d6f10 (GUESS: name)
void MobSetStageReturnVfx(Mob* mob, int on, float time, float duration);  // 0x1400d9d50 (GUESS: name)
void MobStatusBlockNormalize(ReturnStatusBlock* status);                  // 0x1401184e0
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<std::uint8_t*>(mob) + offset);
}
inline unsigned int& MobFlags60(Mob* mob) {
    return MobField<unsigned int>(mob, 0x60);
}
inline int IsRemoteControlled(Mob* mob) {
    return IsMobRemote(mob) != 0 && MobField<int>(mob, 0x273c) == 1;
}
// Which way round the fighter lies: by the action, else by its posture.
inline int IsLyingOnBack(Mob* mob) {
    int bac = MobField<int>(mob, 0x1288);
    if (bac == 0xdc || bac == 0xde) {
        return 1;
    }
    if (bac == 0xdd || bac == 0xdf) {
        return 0;
    }
    return MobField<int>(mob, 0x8c) == 1;
}

}  // namespace

// 0x140136230
void MobShareStateStageReturningRecovery::OnEnter() {
    MobStateShareBase::OnEnter();
    int bac = MobField<int>(m_mob08, 0x6698);
    if (bac >= 0 && MobField<int>(m_mob08, 0x1288) != bac) {
        MobPlayAction(m_mob08, bac);
    }
    m_duration30 = 0.0f;
    m_time34 = 0.0f;
    if ((MobFlags60(m_mob08) & 0x2000) != 0) {
        if (g_mobRateHolder141568320 != nullptr) {
            m_duration30 = g_mobRateHolder141568320->Get()->m_returnTimeF8;
        }
    }
    MobFlags60(m_mob08) &= ~0x2000;
    m_wait2c = 1.5f;
    m_phase28 = 0;
    MobField<int>(m_mob08, 0x6698) = -1;
    MobClearStageReturnVfx(m_mob08);
}

// 0x1401362c0
int MobShareStateStageReturningRecovery::OnUpdate(float dt) {
    if (IsRemoteControlled(m_mob08)) {
        return 0;
    }
    if (IsMobRemote(m_mob08) != 0) {
        return 0;
    }
    ReturnBattleMgr* battle = g_battleMgr1415681c0;
    if ((MobField<std::uint8_t>(m_mob08, 0x54) & 0x30) != 0) {
        MobSetGrounded(m_mob08);
    }
    if (battle->m_gateBusy6f28 != 0) {
        return 0;
    }
    if (m_mob08->vf62() != 0) {
        switch (m_phase28) {
        case 0:
            m_time34 += dt;
            if (m_time34 >= m_duration30) {
                MobClearStageReturnVfx(m_mob08);
                m_phase28 = 1;
            } else {
                MobSetStageReturnVfx(m_mob08, 1, m_time34, m_duration30);
            }
            break;
        case 1:
            m_wait2c -= dt;
            if (m_wait2c <= 0.0f) {
                m_phase28 = 2;
            }
            break;
        case 2: {
            NotifyBossWakeup(g_guardEvent14157f0b8, m_mob08->GetIndex());
            int onBack = IsLyingOnBack(m_mob08);
            std::uint64_t hover = MobGetStatusFlags(m_mob08) & 0x10u;
            int bac;
            if (onBack != 0) {
                bac = 0x53;
                if (hover != 0) {
                    bac = 0xca;
                }
            } else {
                if (hover != 0) {
                    bac = 0xcb;
                } else {
                    bac = 0x54;
                }
            }
            MobPlayAction(m_mob08, bac);
            m_phase28 = 3;
            break;
        }
        case 3:
            if (GetMobAction()->IsCurrentAnimFinished() != 0) {
                m_phase28 = 4;
            }
            break;
        case 4: {
            m_mob08->vf60();
            MobFlags60(m_mob08) &= ~0x400u;
            // Back to full health and stamina.
            ReturnStatusBlock status = MobField<ReturnStatusBlock>(m_mob08, 0xb0);
            status.m_value58 = 0.0f;
            status.m_value5c = 0.0f;
            status.m_valueD8 = -1.0f;
            status.m_health50 = status.m_maxHealth54;
            status.m_staminaBc = status.m_maxStaminaC0;
            status.m_valueAc = 0.0f;
            MobStatusBlockNormalize(&status);
            MobField<ReturnStatusBlock>(m_mob08, 0xb0) = status;
            return MOB_STATE_FW;
        }
        }
        return 0;
    }
    return MOB_STATE_WAKEUP;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
