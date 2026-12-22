#include "Game/Battle/MobShareStateStageReturningPrepare.h"
#include <cstdint>
#include "Game/Battle/Mob.h"
#include "Game/Quest/AreaChange.h"
#include "Game/Quest/Cast/EventCast.h"

namespace XG {
namespace Game {

void sub_140032a20(char* output, const char* format, ...);

namespace Battle {

namespace {

// GUESS: names of the views below; only the members this state touches.
struct FadeColor {
    explicit FadeColor(unsigned int value) : m_value(value) {}
    unsigned int m_value;
};
struct ReturnQuestSystem {
    int GetTeamArea(int team);                                      // sub_14080e7e0
    int GetTeamPrevArea(int team);                                  // sub_14080e810
    void FadeOut(const FadeColor& color, float frames, int flags);  // sub_1408101d0
    void FadeIn(const FadeColor& color, float frames, int flags);   // sub_140810240
    int IsFading();                                                 // sub_14080f270
    int IsRunning();                                                // sub_14080f230
    void SetWait(float frames);                                     // sub_140812690
    void SetMode(int mode);                                         // sub_1408126b0

    unsigned char m_unknown000[0x908];
    Quest::AreaChange* m_areaChange908;
};
struct ReturnLocalView {
    int GetLocal();  // nt_training_qol_140092050
};
struct ReturnBattleSlot {
    unsigned char m_unknown00[0xf8];
    int m_teamF8;
    unsigned char m_unknownFC[0x1f0 - 0xfc];
};
struct ReturnBattleMgr {
    int IsInterrupted();  // sub_140155e60 (GUESS: name)
    Mob* GetMob(unsigned int index) { return index < 14 ? m_mobs3a58[static_cast<int>(index)] : nullptr; }

    union {
        ReturnBattleSlot m_slots[14];
        struct {
            unsigned char m_unknown0000[0x7c];
            ReturnLocalView m_view7c;
        };
    };
    unsigned char m_unknown1b20[0x3a58 - 0x1b20];
    Mob* m_mobs3a58[14];
    unsigned char m_unknown3ac8[0x6f20 - 0x3ac8];
    int m_gateOwner6f20;
    int m_unknown6f24;
    int m_gateBusy6f28;
};
struct ReturnCamera {
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual void vf14() = 0;
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual void vf17() = 0;
    virtual void vf18() = 0;
    virtual void vf19() = 0;
    virtual void vf20() = 0;
    virtual void vf21() = 0;
    virtual void vf22() = 0;
    virtual void vf23() = 0;
    virtual void vf24() = 0;
    virtual void vf25() = 0;
    virtual void vf26(int arg) = 0;  // [26] +0xd0
};
struct ReturnCameraManager {
    int GetMode(int index);              // sub_1400b9260 (GUESS: name)
    ReturnCamera* GetCamera(int index);  // sub_1400b9ec0
    void SetTarget(Mob* mob);            // sub_1400b8ca0
};
struct ReturnLockOn {
    void Reset();  // sub_140110e60
};

extern "C" {
extern ReturnQuestSystem* g_questSystem1415681b8;  // 0x1415681b8
extern ReturnBattleMgr* g_battleMgr1415681c0;      // 0x1415681c0
extern ReturnCameraManager* g_cameraManager;       // 0x14157f168
extern unsigned int g_fadeBlack1414c1dbc;          // 0x1414c1dbc

Quest::Cast::EventCast* FindQuestCast(Mob* mob);  // 0x1408147f0
int IsMobRemote(Mob* mob);                        // 0x1400d02d0
int MobIsCameraOwner(Mob* mob);                   // 0x1400d0230 (GUESS: name)
int MobGetArea(Mob* mob);                         // 0x1400c95f0
void MobClearStageReturnVfx(Mob* mob);            // 0x1400d6f10 (GUESS: name)
void MobSetGrounded(Mob* mob);                    // 0x1400d0ed0
void MobPlayAction(Mob* mob, int bacId);          // 0x1400c3be0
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
// The lying actions of the two postures lead to their loops (GUESS).
inline int GetLyingLoop(int bac) {
    if (bac == 0xde) {
        bac = 0xdc;
    } else if (bac == 0xdf) {
        bac = 0xdd;
    }
    return bac;
}
// "GBB_START_nn", nn being the fighter's place in its team.
inline std::string GetStartName(Mob* const& mob) {
    ReturnBattleMgr* mgr = g_battleMgr1415681c0;
    int team = mgr->m_slots[static_cast<unsigned int>(mob->GetIndex())].m_teamF8;
    std::string name("");
    int count = 0;
    for (int i = 0; i < 14; ++i) {
        if (static_cast<unsigned int>(i) == static_cast<unsigned int>(mob->GetIndex())) {
            break;
        }
        if (team == mgr->m_slots[i].m_teamF8) {
            ++count;
        }
    }
    char number[4];
    sub_140032a20(number, "%02d", count);
    name = "GBB_START_";
    name += number;
    return name;
}

}  // namespace

// 0x140135ba0
void MobShareStateStageReturningPrepare::OnEnter() {
    MobStateShareBase::OnEnter();

    ReturnQuestSystem* quest = g_questSystem1415681b8;
    int team = g_battleMgr1415681c0->m_slots[static_cast<unsigned int>(m_mob08->GetIndex())].m_teamF8;
    m_area28 = quest->GetTeamArea(team);
    m_startName30 = GetStartName(m_mob08);

    int prevArea = quest->GetTeamPrevArea(team);
    if (MobGetArea(m_mob08) == prevArea) {
        MobFlags60(m_mob08) |= 0x2000;
    } else {
        MobFlags60(m_mob08) &= ~0x2000;
    }
    m_changesArea60 = MobGetArea(m_mob08) != m_area28;
    m_fadeColor50 = g_fadeBlack1414c1dbc;
    m_fadeOutFrames54 = 120.0f;
    m_fadeInFrames58 = 120.0f;
    MobField<int>(m_mob08, 0x6698) = -1;
    m_phase5c = 0;
    MobFlags60(m_mob08) |= 0x400;
    MobClearStageReturnVfx(m_mob08);
}

// 0x140135e00
int MobShareStateStageReturningPrepare::OnUpdate(float dt) {
    (void)dt;
    if (IsRemoteControlled(m_mob08)) {
        return 0;
    }
    if (IsMobRemote(m_mob08) != 0) {
        return 0;
    }
    ReturnBattleMgr* battle = g_battleMgr1415681c0;
    ReturnQuestSystem* quest = g_questSystem1415681b8;
    if ((MobField<std::uint8_t>(m_mob08, 0x54) & 0x30) != 0) {
        MobSetGrounded(m_mob08);
    }
    if (battle->IsInterrupted() != 0) {
        return 0;
    }
    if (battle->m_gateBusy6f28 != 0) {
        return 0;
    }
    if (m_mob08->vf62() == 0) {
        return MOB_STATE_WAKEUP;
    }

    switch (m_phase5c) {
    case 0:
        if (MobIsCameraOwner(m_mob08) == 0) {
            Quest::Cast::EventCast* cast = FindQuestCast(m_mob08);
            if (cast == nullptr) {
                return 0;
            }
            if (m_changesArea60 != 0) {
                cast->vf15(cast->GetCharaCode(), m_area28, 1, 1);
                m_phase5c = 2;
                break;
            }
            int owner = battle->m_gateOwner6f20;
            if (owner == cast->GetCharaCode()) {
                cast->SetName(m_startName30.c_str(), 1);
            }
            return MOB_STATE_STAGE_RETURNING_RECOVERY;
        }
        if (m_changesArea60 != 0) {
            MobField<int>(m_mob08, 0x6698) = GetLyingLoop(MobField<int>(m_mob08, 0x1288));
            m_phase5c = 1;
            return 0;
        }
        m_phase5c = 3;
        break;
    case 1:
        quest->m_areaChange908->SetupFade(m_mob08->GetIndex(), m_area28, m_startName30.c_str(), 3, 2, 2.0f, 2.0f, -1, -1);
        m_phase5c = 2;
        break;
    case 3:
        quest->FadeIn(FadeColor(m_fadeColor50), m_fadeInFrames58, 0x3f);
        m_phase5c = 4;
        break;
    case 4:
        if (quest->IsFading() != 0) {
            m_phase5c = 5;
        }
        break;
    case 5: {
        quest->SetWait(0.0f);
        quest->FadeOut(FadeColor(m_fadeColor50), m_fadeOutFrames54, 0x3f);
        Quest::Cast::EventCast* cast = FindQuestCast(m_mob08);
        if (cast != nullptr) {
            cast->SetName(m_startName30.c_str(), 1);
            MobPlayAction(m_mob08, GetLyingLoop(MobField<int>(m_mob08, 0x1288)));
            MobSetGrounded(m_mob08);
            cast->ResetMotion();
        }
        MobField<ReturnLockOn>(m_mob08, 0x1fd0).Reset();
        MobField<MobWaterSurface>(m_mob08, 0x1cf0).Reset();
        MobField<MobSub1D04>(m_mob08, 0x1d04).Reset();
        ReturnCameraManager* manager = g_cameraManager;
        if (manager != nullptr && manager->GetMode(0) == 0) {
            ReturnCamera* camera = manager->GetCamera(0);
            if (camera != nullptr) {
                camera->vf26(0);
                camera->vf01();
            }
            Mob* local = battle->GetMob(battle->m_view7c.GetLocal());
            if (local != nullptr && local->GetIndex() == m_mob08->GetIndex()) {
                manager->SetTarget(local);
            }
        }
        m_phase5c = 6;
        break;
    }
    case 6:
        if (quest->IsRunning() != 0) {
            quest->SetMode(0x2a);
            return MOB_STATE_STAGE_RETURNING_RECOVERY;
        }
        break;
    }
    return 0;
}

// 0x1401361e0
void MobShareStateStageReturningPrepare::Reset() {
    m_area28 = 0;
    m_startName30 = "";
    m_fadeColor50 = g_fadeBlack1414c1dbc;
    m_fadeOutFrames54 = 0.0f;
    m_fadeInFrames58 = 0.0f;
    m_phase5c = 0;
    m_changesArea60 = 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
