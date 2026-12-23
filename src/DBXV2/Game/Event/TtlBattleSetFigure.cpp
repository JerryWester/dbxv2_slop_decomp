#include "Game/Event/TtlBattleSetFigure.h"
#include <algorithm>
#include <cstring>
#include "Game/Battle/NeTTLEmotion.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Common/InputMgr.h"
#include "Game/Common/Scene.h"
#include "Game/Common/TtlCommonTimer.h"
#include "Game/Common/TtlSoundUtil.h"
#include "Game/Vfx/TtlVfxUtil.h"
#include "XG/Heap.h"

int sub_1402ed9e0(int key);
int sub_1402eef50(int pad, int mask);

namespace XG {
namespace Job {

inline Helper::~Helper() { Clear(); }

}  // namespace Job

namespace Game {
namespace Battle {

// NeTTLEmotion::m_enabled60, private there.
struct TtlEmotionSwitch {
    void SetEnabled(int enabled);  // 0x14059ed30
};

}  // namespace Battle

namespace Common {

float GetRenderFrameRate();  // 0x1402a7150

}  // namespace Common

namespace Vfx {

extern TtlVfxUtil* g_14158f3a8;

}  // namespace Vfx

namespace Event {

// Keeps the figures' places on the stage. GUESS.
struct TtlPlaceView {
    void Func89CB80();                                          // 0x14089cb80
    void Func89CFE0(int mob);                                   // 0x14089cfe0
    void Func89D0A0(int mob, const Eva::EmVector& offset);      // 0x14089d0a0
};
extern TtlPlaceView* g_14158f3b0;

struct TtlUnk14157f958 {
    void Func7F9880();  // 0x1407f9880
    void Func7F9950();  // 0x1407f9950
};
extern TtlUnk14157f958* g_14157f958;

void Func89B120();                                        // 0x14089b120
void Func89B140();                                        // 0x14089b140
void Func89B160();                                        // 0x14089b160
Eva::EmVector Func89D2E0(int unk0, int updates, int unk2);  // 0x14089d2e0
void Func89D3E0(int unk0, int updates);                   // 0x14089d3e0
void Func89D580();                                        // 0x14089d580
void Func89F010(int mob, int unk1);                       // 0x14089f010
void Func89F260(int mob, int unk1);                       // 0x14089f260
void Func89FB50(int updates, float unk1);                 // 0x14089fb50
void Func89FEF0(int mob, const Eva::EmVector& offset);    // 0x14089fef0

int IsPosition(int position);                 // 0x14090a1d0
int GetOtherTeam(int team);                   // 0x14090a450
int IsMainSkill(int index);                   // folded with GetOtherTeam
int IsFigure(int mob);                        // 0x14090a4f0
int GetPlaceAt(int team, int position);       // 0x14090b650
int GetTeamOfPlace(int place);                // 0x14090b7f0
int Func90B8F0(int place);                    // 0x14090b8f0
int Func90B900(int position);                 // 0x14090b900
int Func90B920(int position);                 // 0x14090b920
int IsBench(int place);                       // 0x14090bba0
int Func90BBC0(int position);                 // 0x14090bbc0
int Func90BBE0(int position);                 // 0x14090bbe0
int Func90D010(int team);                     // 0x14090d010

int IsDecidePressed(int pad);  // 0x1408d6b40
int IsCancelPressed(int pad);  // 0x1408d6ba0
int IsReadyPressed(int pad);   // 0x1408d6bd0
int IsCardPressed(int pad);    // 0x1408d6c00

enum { SKILL_FIXED = 4, SKILL_NO_SECOND_ACTION = 26, SKILL_SMALL_TEAM = 39 };
enum { PAD_UP = 0x1000, PAD_DOWN = 0x2000, PAD_LEFT = 0x4000, PAD_RIGHT = 0x8000, PAD_LOCK = 0x2000000 };
enum { KEY_UP = 0xc8, KEY_LEFT = 0xcb, KEY_RIGHT = 0xcd, KEY_DOWN = 0xd0 };
enum { kPlacesOfTeam = 12, kPaletteOfFigures = 0x21 };

enum EffectIndex {
    VFX_CURSOR = 0x37,
    VFX_CURSOR_BENCH = 0x38,
    VFX_COMBO = 0x39,
    VFX_COMBO_LAST = 0x3e,
    VFX_PUT_DOWN = 0x3f,
    VFX_RANGE_MAIN = 0x4e,
    VFX_RANGE_OTHER = 0x54,
    VFX_RANGE_LAST = 0x59,
    VFX_COLUMN = 0x5a,
    VFX_ROW = 0x5d,
    VFX_COLUMN_ACTIVE = 0x5f,
    VFX_ROW_ACTIVE = 0x60,
    VFX_LINE_LAST = 0x60,
    VFX_COLUMN_ARROW = 0x61,
    VFX_ROW_ARROW_PAIR = 0x64,
    VFX_ROW_ARROW = 0x6a,
    VFX_ARROW_LAST = 0x6c,
    VFX_ACTIVE = 0x6d,
    VFX_ACTIVE_LAST = 0x78
};

// The place that the cursor reaches from each place, or -1.
static const int s_up[] = {-1, -1, 1, 2, -1, 4, 20, 19, 18, 6, 7, 8, -1, 14, 15, -1, 17, -1, 21, 22, 23, -1, -1, -1};
static const int s_down[] = {-1, 2, 3, -1, 5, -1, 9, 10, 11, -1, -1, -1, -1, -1, 13, 14, -1, 16, 8, 7, 6, 18, 19, 20};
static const int s_left[] = {-1, 8, 11, 11, 1, 2, -1, 6, 7, -1, 9, 10, -1, 16, 17, 17, -1, -1, 19, 20, 13, 22, 23, 14};
static const int s_right[] = {-1, 4, 5, 5, -1, -1, 7, 8, 1, 10, 11, 2, -1, 20, 23, 23, 13, 14, -1, 18, 19, -1, 21, 22};

static const Eva::EmVector s_carried(0.0f, 0.75f, 0.0f, 0.0f);

// Times in updates.
static int s_pick_time = 5;
static int s_place_time = 3;
static int s_switch_delay = 10;
static int s_switch_time = 60;
static int s_decided_time = 20;
static float s_combo_camera = -5.0f;
static int s_combo_light_time = 8;
static int s_combo_time = 10;
static int s_combo_length = 60;
static unsigned int s_combo_extra = 0;

// GUESS: the three free helpers. Retail expands them in some callers and calls
// the members that wrap them in others.
static __forceinline void PlaceFigureAt(int mob, int place, const Eva::EmVector& offset) {
    if (mob == -1) return;
    TtlBattleLogic* logic = g_141581440;
    logic->GetFigure(mob)->SetPlace(place);
    Func89FEF0(mob, offset);
    TtlPlaceView* view = g_14158f3b0;
    view->Func89CFE0(mob);
    view->Func89D0A0(mob, offset);
    logic->Func91BED0();
}

static __forceinline int FindFigureAt(int place) {
    for (TtlFigure& figure : g_141581440->GetAllFigures()) {
        if (figure.GetPlace() == place) return figure.GetMob();
    }
    return -1;
}

// Whether a figure other than the carried one is there.
static __forceinline int IsPlaceOccupied(int place) {
    TtlBattleLogic* logic = g_141581440;
    int picked = logic->GetPicked();
    for (TtlFigure& figure : logic->GetAllFigures()) {
        if (figure.GetMob() != picked && figure.GetPlace() == place) return 1;
    }
    return 0;
}

// Whether the fighter of a team only allows two figures on the field.
static inline int IsSmallTeam(int team) {
    TtlBattleLogic* logic = g_141581440;
    TtlFigure* figure = logic->GetFigure(logic->GetMobIndex(team));
    return figure->HasSkill(SKILL_SMALL_TEAM);
}

// Moves a place with the direction keys.
struct TtlCursorMover {
    int Move(int pad, int* place);  // 0x1408f6dd0
};

int TtlCursorMover::Move(int pad, int* place) {
    int moved = 0;
    Singleton<Common::InputMgr>::GetInstancePtr()->GetScanKeys(0);
    if (sub_1402eef50(pad, PAD_UP) || sub_1402ed9e0(KEY_UP)) {
        int next = s_up[*place];
        if (next != -1) {
            *place = next;
            moved = 1;
        }
    } else if (sub_1402eef50(pad, PAD_DOWN) || sub_1402ed9e0(KEY_DOWN)) {
        int next = s_down[*place];
        if (next != -1) {
            *place = next;
            moved = 1;
        }
    } else if (sub_1402eef50(pad, PAD_LEFT) || sub_1402ed9e0(KEY_LEFT)) {
        int next = s_left[*place];
        if (next != -1) {
            *place = next;
            moved = 1;
        }
    } else if (sub_1402eef50(pad, PAD_RIGHT) || sub_1402ed9e0(KEY_RIGHT)) {
        int next = s_right[*place];
        if (next != -1) {
            *place = next;
            moved = 1;
        }
    }
    return moved;
}

IPhase* TtlBattleSetFigure::Create(int mode) {
    return XG_NEW TtlBattleSetFigure();
}

TtlBattleSetFigure::TtlBattleSetFigure()
    : m_finished(0), m_team(0), m_confirm_step(0), m_other_decided(0), m_active{{0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}},
      m_column_marks{-1, -1, -1, -1, -1, -1}, m_row_marks{-1, -1, -1, -1, -1, -1}, m_shown_mob(-1),
      m_from_place(-1), m_pick_explained(0), m_put_explained(0) {
    SetState(nullptr);
    Singleton<Battle::NeTTLEmotion>::GetInstancePtr()->vf01();
    reinterpret_cast<Battle::TtlEmotionSwitch*>(Singleton<Battle::NeTTLEmotion>::GetInstancePtr())->SetEnabled(1);
}

inline TtlBattleSetFigure::~TtlBattleSetFigure() {
    reinterpret_cast<Battle::TtlEmotionSwitch*>(Singleton<Battle::NeTTLEmotion>::GetInstancePtr())->SetEnabled(0);
}

void TtlBattleSetFigure::Start() {
    if (Battle::g_14157f0b0->IsConnected()) {
        SetState(&TtlBattleSetFigure::StateSendReady);
    } else {
        SetState(&TtlBattleSetFigure::StateBegin);
    }
}

// Takes the edge off the figure that was carried.
inline void TtlBattleSetFigure::ClearEdge() {
    Common::Scene* scene = Singleton<Common::Scene>::GetInstancePtr();
    Common::HUDCharaEdgeParam param;
    scene->GetHUDCharaEdge(param);
    for (int i = 0; i < TtlBattleSystem::kMobCount; ++i) param.flags[i] = 0;
    param.enable = 0;
    param.mode = 0;
    scene->SetHUDCharaEdge(param);
}

void TtlBattleSetFigure::Finish() {
    Vfx::TtlVfxUtil* vfx = Vfx::g_14158f3a8;
    for (unsigned int i = VFX_COLUMN; i <= VFX_ARROW_LAST; ++i) vfx->Stop(i, 0);
    Func89D580();
    Singleton<Common::TtlCommonTimer>::GetInstancePtr()->Reset();
    g_141581440->SetPicked(-1);
    ClearEdge();
}

static inline void HideMarks() {
    Vfx::TtlVfxUtil* vfx = Vfx::g_14158f3a8;
    for (unsigned int i = VFX_COLUMN; i <= VFX_LINE_LAST; ++i) vfx->SetVisible(i, 0);
    for (unsigned int i = VFX_COLUMN_ARROW; i <= VFX_ARROW_LAST; ++i) vfx->SetVisible(i, 0);
}

// A team that has too many figures on the field may move all of them; the
// figures that do not have to stay are put back on the bench.
void TtlBattleSetFigure::CheckTeam(int team) {
    TtlBattleLogic* logic = g_141581440;
    TtlFigure* leader = logic->GetFigure(logic->GetMobIndex(team));
    size_t limit = leader->HasSkill(SKILL_SMALL_TEAM) ? 2 : 3;
    const std::vector<int>& mobs = logic->GetTeam(team)->GetMobs();
    size_t count = std::count_if(mobs.begin(), mobs.end(), [logic](int mob) {
        return logic->GetFigure(mob)->Func90A1F0();
    });
    if (count <= limit) return;
    size_t fixed_count = std::count_if(mobs.begin(), mobs.end(), [logic](int mob) {
        return logic->GetFigure(mob)->HasSkill(SKILL_FIXED);
    });
    if (limit < fixed_count) {
        for (int mob : mobs) {
            TtlFigure* figure = logic->GetFigure(mob);
            figure->RemoveSkill(SKILL_FIXED);
            Func89F260(mob, 1);
        }
    }
    if (team == 0) {
        for (int i = 0; i < 5; ++i) {
            int mob = i + 1;
            TtlFigure* figure = logic->GetFigure(mob);
            if (figure->Func90A360() && figure->Func90A1F0() && !figure->HasSkill(SKILL_FIXED)) {
                PlaceFigure(mob, mob, Eva::EmMathConst::vZero);
                Common::TtlFigureAction::GetInstance()->Func8A21B0(mob, 2);
            }
        }
    } else if (team == 1) {
        for (int i = 0; i < 5; ++i) {
            int mob = i + 7;
            TtlFigure* figure = logic->GetFigure(mob);
            if (figure->Func90A360() && figure->Func90A1F0() && !figure->HasSkill(SKILL_FIXED)) {
                PlaceFigure(mob, mob + 6, Eva::EmMathConst::vZero);
                Common::TtlFigureAction::GetInstance()->Func8A21B0(mob, 2);
            }
        }
    }
}

void TtlBattleSetFigure::PlaceFigure(int mob, int place, const Eva::EmVector& offset) {
    PlaceFigureAt(mob, place, offset);
}

int TtlBattleSetFigure::FindFigure(int place) { return FindFigureAt(place); }

int TtlBattleSetFigure::GetFigureAtCursor() {
    return FindFigureAt(g_141581440->GetTeam(m_team)->GetPlace());
}

int TtlBattleSetFigure::IsOccupied(int place) { return IsPlaceOccupied(place); }

int TtlBattleSetFigure::IsLocked(int place) {
    if (IsOccupied(place)) {
        int mob = -1;
        TtlBattleLogic* logic = g_141581440;
        for (TtlFigure& figure : logic->GetAllFigures()) {
            if (figure.GetPlace() == place) {
                mob = figure.GetMob();
                break;
            }
        }
        if (logic->GetFigure(mob)->HasSkill(SKILL_FIXED)) return 1;
    }
    return 0;
}

void TtlBattleSetFigure::StateSwitchTeam() {
    int end = s_switch_delay + s_switch_time;
    if (GetPrevCount() == 0) {
        Vfx::TtlVfxUtil* vfx = Vfx::g_14158f3a8;
        vfx->Stop(VFX_CURSOR, 1);
        vfx->Stop(VFX_CURSOR_BENCH, 1);
    } else if (GetPrevCount() == s_switch_delay) {
        Func89D3E0(m_team ? 2 : 3, s_switch_time);
        Func89FB50(s_switch_time, 0.0f);
    } else if (GetPrevCount() == end) {
        m_team = m_team == 0;
        Vfx::TtlVfxUtil* vfx = Vfx::g_14158f3a8;
        vfx->Play(VFX_CURSOR, 1);
        vfx->SetFlag0C(VFX_CURSOR);
        vfx->Play(VFX_CURSOR_BENCH, 1);
        vfx->SetFlag0C(VFX_CURSOR_BENCH);
        ShowCursor(g_141581440->GetTeam(m_team)->GetPlace());
        SetState(&TtlBattleSetFigure::StateSelect);
    }
}

void TtlBattleSetFigure::StateSecondActions() {
    int skip = 0;
    if (!m_second_actions.empty()) {
        TtlBattleLogic* logic = g_141581440;
        TtlFigure* figure = logic->GetFigure(m_second_actions.front().m_mob);
        skip = figure->HasSkill(SKILL_NO_SECOND_ACTION);
    }
    if (GetPrevCount() != 0 && !skip) {
        m_player.Update();
        if (m_player.IsFinished()) {
            m_second_actions.pop_front();
            SetState(&TtlBattleSetFigure::StateNextSecond);
        }
    } else {
        m_player.Start(m_second_actions.front(), 1, 0, 0, 0);
    }
}

void TtlBattleSetFigure::StateNextSecond() {
    if (!m_second_actions.empty()) {
        TtlBattleLogic* logic = g_141581440;
        TtlFigure* figure = logic->GetFigure(m_second_actions.front().m_mob);
        if (!figure->HasSkill(SKILL_NO_SECOND_ACTION)) {
            SetState(&TtlBattleSetFigure::StateSecondActions);
            return;
        }
    }
    ShowActions(0, 1);
    SetState(&TtlBattleSetFigure::StateEnd);
}

void TtlBattleSetFigure::StateWaitHud() {
    TtlBattleScene* scene = g_1415681c0->m_scene;
    if (scene == nullptr || (scene->Func1B8FF0() && scene->Func1B9070())) {
        SetState(&TtlBattleSetFigure::StateShowCombos);
    }
}

// Asks whether the places are final. The time that is left raises the energy.
void TtlBattleSetFigure::StateConfirm() {
    TtlBattleScene* scene = g_1415681c0->m_scene;
    if (scene == nullptr) {
        SetState(&TtlBattleSetFigure::StateWaitDecided);
        return;
    }
    if (GetPrevCount() == 0) m_confirm_step = 0;
    Battle::TtlHudDialog& dialog = scene->m_dialog;
    switch (m_confirm_step) {
        case 0:
            dialog.Open(0);
            scene->m_guide.Set(0);
            ++m_confirm_step;
            break;
        case 1:
            if (dialog.IsFinished()) {
                if (dialog.IsAccepted()) {
                    scene->m_guide.Clear();
                    scene->m_figure_info.SetVisible(0);
                    scene->m_skill_info.SetVisible(0);
                    TtlBattleLogic* logic = g_141581440;
                    if (!logic->GetTeam(m_team)->Func1131A0()) {
                        const Common::TtlFigureAction::Table& times = Common::TtlFigureAction::SingleProc::GetTable();
                        const Common::TtlFigureAction::Table& rates = Common::TtlFigureAction::SingleProc::GetTable();
                        float remaining = static_cast<float>(
                            Singleton<Common::TtlCommonTimer>::GetInstancePtr()->GetRemaining());
                        int time = logic->GetSide() == 1 ? times.m_unk328 : times.m_unk324;
                        remaining /= time * rates.m_unk298;
                        g_141581440->GetTeam(m_team)->Func90CE20(remaining);
                    }
                    Decide();
                } else {
                    SetState(&TtlBattleSetFigure::StateSelect);
                }
            }
            break;
    }
    if (IsState(&TtlBattleSetFigure::StateConfirm) &&
        Singleton<Common::TtlCommonTimer>::GetInstancePtr()->IsFinished()) {
        dialog.Close();
        SetState(&TtlBattleSetFigure::StateTimeUp);
    }
}

void TtlBattleSetFigure::StateCard() {
    Func89B160();
    TtlBattleScene* scene = g_1415681c0->m_scene;
    if (scene != nullptr && !scene->m_card.IsOpen()) {
        if (g_141581440->GetPicked() == -1) {
            SetState(&TtlBattleSetFigure::StateSelect);
            scene->m_guide.Set(1);
        } else {
            SetState(&TtlBattleSetFigure::StateMove);
            scene->m_guide.Set(2);
        }
        Func89B120();
    }
    if (IsState(&TtlBattleSetFigure::StateCard) &&
        Singleton<Common::TtlCommonTimer>::GetInstancePtr()->IsFinished()) {
        if (TtlBattleScene* scene = g_1415681c0->m_scene) {
            if (g_141581440->GetPicked() != -1) CancelMove();
            scene->m_card.Close();
        }
        SetState(&TtlBattleSetFigure::StateTimeUp);
    }
}

// Shows which skills the setup of both teams triggers and sorts the actions
// that follow.
void TtlBattleSetFigure::StateShowCombos() {
    unsigned int end = s_combo_time + s_combo_length + s_combo_extra;
    if (GetPrevCount() == 0) {
        TtlBattleLogic* logic = g_141581440;
        std::deque<TtlEventAction> actions;
        logic->CollectActions(1, &actions);
        m_first_actions.clear();
        m_second_actions.clear();
        logic->Func917780(0);
        logic->Func917780(1);
        for (const TtlEventAction& action : actions) {
            g_141581440->GetFigure(action.m_mob);
            if (action.m_kind == 0) {
                m_first_actions.push_back(action);
            } else {
                m_second_actions.push_back(action);
            }
        }
        Func89D2E0(5, s_combo_time, -1);
        Func89FB50(s_combo_time, s_combo_camera);
        if (m_first_actions.empty() && !m_second_actions.empty()) m_player.Func8A33D0();
    } else if (GetPrevCount() == s_combo_light_time) {
        Func8A2B10(1.0f, 0.8f, 1.0f);
    } else if (GetPrevCount() == s_combo_time) {
        ShowCombo(0, 0);
        ShowCombo(0, 1);
        ShowCombo(0, 2);
        ShowCombo(1, 0);
        ShowCombo(1, 1);
        ShowCombo(1, 2);
        Menu::sub_1408a4a70(0x36);
    } else if (GetPrevCount() > end) {
        for (int i = VFX_COMBO; i <= VFX_COMBO_LAST; ++i) Vfx::g_14158f3a8->Stop(i, 0);
        TtlBattleLogic* logic = g_141581440;
        if (!m_first_actions.empty() || !m_second_actions.empty()) Func8A4340(4);
        if (!logic->Func918710()) {
            SetState(&TtlBattleSetFigure::StateWaitCombos);
        } else {
            SetState(&TtlBattleSetFigure::StateBeginActions);
        }
    }
}

void TtlBattleSetFigure::End() {
    if (g_1415681c0 != nullptr && g_1415681c0->m_scene != nullptr) {
        if (g_1415681c0->m_scene->m_window.IsOpen()) return;
    }
    SetState(nullptr);
    g_141581440->Func91AD70();
    m_finished = 1;
}

void TtlBattleSetFigure::StatePutDown() {
    static int s_end_time = s_place_time + 3;
    if (GetPrevCount() == 0) {
        int mob = g_141581440->GetPicked();
        Common::TtlFigureAction::GetInstance()->Func8A21B0(mob, 2);
    } else if (GetPrevCount() == s_place_time) {
        TtlBattleLogic* logic = g_141581440;
        int place = logic->GetTeam(m_team)->GetPlace();
        int mob = g_141581440->GetPicked();
        logic->GetFigure(mob);
        PlaceFigure(mob, place, Eva::EmMathConst::vZero);
        if (!IsBench(m_from_place) || !IsBench(place)) {
            if (TtlBattleScene* scene = g_1415681c0->m_scene) scene->m_boards[m_team].Func895A40();
        }
        m_from_place = -1;
        logic->SetPicked(-1);
        ClearEdge();
        UpdateActive(m_team, 1);
        UpdateMarks(m_team);
        ShowMarks(m_team);
        Vfx::TtlVfxUtil* vfx = Vfx::g_14158f3a8;
        vfx->Play(VFX_PUT_DOWN, 1);
        {
            Eva::EmVector position;
            position = GetPlacePosition(place);
            vfx->SetPosition(VFX_PUT_DOWN, position);
        }
        Menu::sub_1408a4a70(0x34);
    } else if (GetPrevCount() == s_end_time) {
        if (!m_put_explained && !g_141581440->Func918710()) {
            m_put_explained = 1;
            Singleton<Common::TtlCommonTimer>::GetInstancePtr()->SetPaused(1);
            SetState(&TtlBattleSetFigure::StateWaitPutDown);
        } else {
            SetState(&TtlBattleSetFigure::StateSelect);
        }
    }
}

void TtlBattleSetFigure::StateSendPlaces() {
    float time = g_141581440->GetSyncTime();
    m_places.SetTimeout(static_cast<int>(Common::GetRenderFrameRate() * time));
    m_places.Start();
    Battle::RawPacketTTLFigurePlace packet;
    std::memset(&packet, 0, sizeof(packet));
    packet.m_type = Battle::RawPacketTTLFigurePlace::TYPE;
    packet.m_target = Battle::RawPacketTTL::TARGET_ALL;
    packet.m_session = static_cast<unsigned char>(Battle::NeNetworkManager::GetOwnSession());
    packet.m_data.Clear();
    TtlBattleLogic* logic = g_141581440;
    for (unsigned int i = 0; i < Battle::RawPacketTTLFigurePlace::Data::kPlaceCount; ++i) {
        packet.m_data.m_places[i] = logic->GetFigure(i + 1)->GetPlace();
    }
    packet.m_data.m_time = logic->GetTeam(0)->GetTime();
    m_places.Send(packet);
    if (TtlBattleScene* scene = g_1415681c0->m_scene) {
        scene->m_window.Open(4, 1);
        scene->m_guide.Set(3);
        scene->m_blocker.Set(1);
    }
    SetState(&TtlBattleSetFigure::StateWaitPlaces);
}

void TtlBattleSetFigure::StateWaitPlaces() {
    m_places.Update();
    if (!m_places.IsFinished()) return;
    m_places.Stop();
    if (TtlBattleScene* scene = g_1415681c0->m_scene) {
        scene->m_window.Close(1);
        scene->m_guide.Clear();
        scene->m_blocker.Set(0);
    }
    SetState(&TtlBattleSetFigure::StateReceivePlaces);
}

void TtlBattleSetFigure::StateSendReady() {
    float time = g_141581440->GetSyncTime();
    m_ready.SetTimeout(static_cast<int>(Common::GetRenderFrameRate() * time));
    m_ready.Start();
    {
        Battle::RawPacketTTLReady packet;
        std::memset(&packet, 0, sizeof(packet));
        packet.m_type = Battle::RawPacketTTLReady::TYPE;
        packet.m_target = Battle::RawPacketTTL::TARGET_ALL;
        packet.m_session = static_cast<unsigned char>(Battle::NeNetworkManager::GetOwnSession());
        TtlBattleLogic* logic = g_141581440;
        packet.m_data.Set(1, logic->Func918710(), Singleton<TtlSystemLogicRandom>::GetInstancePtr()->GetSeed());
        m_ready.Send(packet);
    }
    if (g_1415681c0 != nullptr && g_1415681c0->m_scene != nullptr) {
        g_1415681c0->m_scene->m_window.Open(6, 1);
    }
    SetState(&TtlBattleSetFigure::StateWaitReady);
}

void TtlBattleSetFigure::StateWaitReady() {
    m_ready.Update();
    if (!m_ready.IsFinished()) return;
    m_ready.Stop();
    if (g_1415681c0 != nullptr && g_1415681c0->m_scene != nullptr) {
        g_1415681c0->m_scene->m_window.Close(1);
    }
    SetState(&TtlBattleSetFigure::StateBegin);
}

void TtlBattleSetFigure::StateFirstActions() {
    if (GetPrevCount() == 0) {
        const TtlEventAction& action = m_first_actions.front();
        g_141581440->GetFigure(action.m_mob);
        m_player.Start(action, 1, 1, 0, m_first_actions.size() == 1 && !m_second_actions.empty());
    } else {
        m_player.Update();
        if (m_player.IsFinished()) {
            m_first_actions.pop_front();
            SetState(&TtlBattleSetFigure::StateNextFirst);
        }
    }
}

void TtlBattleSetFigure::StateBeginActions() {
    if (!m_first_actions.empty() || !m_second_actions.empty()) ShowActions(1, 0);
    if (m_first_actions.empty()) {
        SetState(&TtlBattleSetFigure::StateNextSecond);
    } else {
        SetState(&TtlBattleSetFigure::StateFirstActions);
    }
}

void TtlBattleSetFigure::StateNextFirst() {
    if (m_first_actions.empty()) {
        SetState(&TtlBattleSetFigure::StateNextSecond);
    } else {
        SetState(&TtlBattleSetFigure::StateFirstActions);
    }
}

// The cursor is free: a figure can be picked up or looked at.
void TtlBattleSetFigure::StateSelect() {
    int pad = m_team != 0;
    TtlBattleScene* scene = g_1415681c0->m_scene;
    if (GetPrevCount() == 0 && scene != nullptr) {
        scene->m_guide.Set(1);
        scene->m_blocker.Set(1);
    }
    if (scene == nullptr || !scene->m_blocker.IsBusy()) {
        if (IsReadyPressed(pad)) {
            if (g_141581440->GetBoard()->CountPlaced(m_team) == 0) {
                if (scene != nullptr) scene->m_window.Open(1, 1);
            } else {
                if (scene != nullptr) scene->m_guide.Clear();
                SetState(&TtlBattleSetFigure::StateConfirm);
            }
        } else if (IsCardPressed(pad)) {
            int mob = GetFigureAtCursor();
            if (mob != -1) {
                TtlFigure* figure = g_141581440->GetFigure(mob);
                if (figure->Func90A360() && figure->Func90A1F0()) {
                    if (TtlBattleScene* scene = g_1415681c0->m_scene) {
                        scene->m_card.Open(mob);
                        scene->m_guide.Clear();
                    }
                    SetState(&TtlBattleSetFigure::StateCard);
                }
            }
        } else if (IsDecidePressed(pad)) {
            PickUp();
        } else if (!sub_1402eef50(pad, PAD_LOCK) && MoveCursor(1)) {
            int mob = GetFigureAtCursor();
            if (mob != -1) {
                TtlFigure* figure = g_141581440->GetFigure(mob);
                if (figure->Func90A360() && figure->Func90A1F0()) {
                    scene->m_figure_info.Show(&mob);
                    int unk = scene->m_figure_info.Func87A4D0();
                    scene->m_skill_info.Show(unk);
                }
            } else {
                scene->m_figure_info.SetVisible(0);
                scene->m_skill_info.SetVisible(0);
            }
            ShowSkills(GetFigureAtCursor());
            Menu::sub_1408a4a70(0x31);
        }
    }
    if (IsState(&TtlBattleSetFigure::StateSelect) &&
        Singleton<Common::TtlCommonTimer>::GetInstancePtr()->IsFinished()) {
        SetState(&TtlBattleSetFigure::StateTimeUp);
    }
    if (!IsState(&TtlBattleSetFigure::StateSelect)) {
        if (scene != nullptr) scene->m_blocker.Set(0);
    }
}

// A figure is carried. It changes places with the one under the cursor.
void TtlBattleSetFigure::StateMove() {
    int pad = m_team != 0;
    TtlBattleScene* scene = g_1415681c0->m_scene;
    if (IsDecidePressed(pad)) {
        TtlBattleLogic* logic = g_141581440;
        int cursor = logic->GetTeam(m_team)->GetPlace();
        int limit = IsSmallTeam(m_team) ? 2 : 3;
        int full = logic->GetBoard()->CountPlaced(m_team) > limit;
        int keeps_count = IsPlaceOccupied(g_141581440->GetTeam(m_team)->GetPlace()) || !IsBench(m_from_place);
        int index = cursor - 1;  // among the places of the bench
        int locked = IsLocked(m_from_place);
        if ((!full || keeps_count == 1 || (index >= 0 && index <= 4)) && !locked) {
            g_141581440->GetPicked();
            SetState(&TtlBattleSetFigure::StatePutDown);
            if (scene != nullptr) {
                scene->m_window.Close(1);
                scene->m_guide.Clear();
            }
        } else if (IsLocked(m_from_place)) {
            if (scene != nullptr) scene->m_window.Open(3, 1);
            int place = m_from_place;
            CancelMove();
            g_141581440->GetTeam(m_team)->SetPlace(place);
            ShowCursor(place);
            ShowSkills(GetFigureAtCursor());
            PickUp();
        } else if (IsSmallTeam(m_team)) {
            if (scene != nullptr) scene->m_window.Open(8, 1);
        } else {
            if (scene != nullptr) scene->m_window.Open(0, 1);
        }
    } else if (IsCancelPressed(pad)) {
        CancelMove();
    } else if (!sub_1402eef50(pad, PAD_LOCK)) {
        if (IsCardPressed(pad)) {
            int mob = g_141581440->GetPicked();
            if (mob != -1) {
                if (TtlBattleScene* scene = g_1415681c0->m_scene) {
                    scene->m_card.Open(mob);
                    scene->m_guide.Clear();
                }
                SetState(&TtlBattleSetFigure::StateCard);
            }
        } else {
            int last = g_141581440->GetTeam(m_team)->GetPlace();
            if (MoveCursor(0)) {
                int picked = g_141581440->GetPicked();
                int mob = FindFigure(m_from_place);
                if (mob != -1 && mob != picked) PlaceFigure(mob, last, Eva::EmMathConst::vZero);
                mob = FindFigure(g_141581440->GetTeam(m_team)->GetPlace());
                if (mob != -1 && mob != picked) PlaceFigure(mob, m_from_place, Eva::EmMathConst::vZero);
                int place = g_141581440->GetTeam(m_team)->GetPlace();
                PlaceFigureAt(g_141581440->GetPicked(), place, s_carried);
                UpdateMarksOf(picked);
                Menu::sub_1408a4a70(0x32);
            }
        }
    }
    if (IsState(&TtlBattleSetFigure::StateMove) &&
        Singleton<Common::TtlCommonTimer>::GetInstancePtr()->IsFinished()) {
        CancelMove();
        SetState(&TtlBattleSetFigure::StateTimeUp);
    }
}

void TtlBattleSetFigure::StatePickedUp() {
    if (GetPrevCount() == 0) return;
    if (GetPrevCount() == s_pick_time) {
        if (!m_pick_explained && !g_141581440->Func918710()) {
            m_pick_explained = 1;
            Singleton<Common::TtlCommonTimer>::GetInstancePtr()->SetPaused(1);
            SetState(&TtlBattleSetFigure::StateWaitPickedUp);
        } else {
            SetState(&TtlBattleSetFigure::StateMove);
        }
    }
}

void TtlBattleSetFigure::StateWaitDecided() {
    if (GetPrevCount() == 0) {
        if (!m_other_decided) PlaceOtherTeam(1);
        TtlBattleLogic* logic = g_141581440;
        if (logic->Func918FC0(1)) {
            const Common::TtlFigureAction::Table& table = Common::TtlFigureAction::SingleProc::GetTable();
            logic->GetTeam(1)->Func90CE20(table.m_unk2cc);
        }
    } else if (GetPrevCount() == s_decided_time) {
        SetState(&TtlBattleSetFigure::StateHideHud);
    }
}

void TtlBattleSetFigure::StateHideHud() {
    Vfx::TtlVfxUtil* vfx = Vfx::g_14158f3a8;
    vfx->Stop(VFX_CURSOR, 1);
    vfx->Stop(VFX_CURSOR_BENCH, 1);
    g_14158f3b0->Func89CB80();
    if (TtlBattleScene* scene = g_1415681c0->m_scene) {
        scene->Func1B90D0(1);
        scene->m_turn.Func8962F0();
        scene->Func1B9250();
    }
    TtlBattleLogic* logic = g_141581440;
    for (int i = 0; i < TtlBattleSystem::kMobCount; ++i) {
        TtlFigure* figure = logic->GetFigure(i);
        if (figure->Func90A360() && figure->Func90A410() && figure->Func90A1F0() && figure->HasSkill(SKILL_FIXED)) {
            Func89F260(i, 1);
        }
    }
    SetState(&TtlBattleSetFigure::StateWaitHud);
}

void TtlBattleSetFigure::StateBegin() {
    m_other_decided = g_141581440->Func919410();
    TtlBattleLogic* logic = g_141581440;
    for (int i = 0; i < TtlBattleSystem::kMobCount; ++i) {
        TtlFigure* figure = logic->GetFigure(i);
        if (figure->Func90A360() && figure->Func90A410() && figure->Func90A1F0() && figure->HasSkill(SKILL_FIXED)) {
            Func89F010(i, 1);
        }
    }
    {
        Vfx::TtlVfxUtil* vfx = Vfx::g_14158f3a8;
        vfx->Play(VFX_CURSOR, 1);
        vfx->SetFlag0C(VFX_CURSOR);
        vfx->Play(VFX_CURSOR_BENCH, 1);
        vfx->SetFlag0C(VFX_CURSOR_BENCH);
    }
    ShowCursor(g_141581440->GetTeam(m_team)->GetPlace());
    CheckTeam(0);
    CheckTeam(1);
    TtlBattleScene* scene = g_1415681c0->m_scene;
    if (scene != nullptr) {
        scene->m_boards[0].Func895950();
        int mob = GetFigureAtCursor();
        if (mob != -1) {
            scene->m_figure_info.Show(&mob);
            int unk = scene->m_figure_info.Func87A4D0();
            scene->m_skill_info.Show(unk);
        }
    }
    if (m_other_decided) {
        TtlBattleLogic* logic = g_141581440;
        if (!Battle::g_14157f0b0->IsConnected() && logic->GetSide() == 0) PlaceOtherTeam(1);
    }
    {
        Vfx::TtlVfxUtil* vfx = Vfx::g_14158f3a8;
        for (unsigned int i = VFX_COLUMN; i <= VFX_LINE_LAST; ++i) {
            vfx->SetFlag0C(i);
            vfx->Play(i, 1);
            vfx->SetVisible(i, 0);
        }
        for (unsigned int i = VFX_COLUMN_ARROW; i <= VFX_ARROW_LAST; ++i) {
            vfx->SetFlag0C(i);
            vfx->Play(i, 1);
            vfx->SetVisible(i, 0);
        }
    }
    UpdateActive(0, 0);
    if (m_other_decided) UpdateActive(1, 0);
    ShowSkills(GetFigureAtCursor());
    Func89B120();
    if (scene != nullptr) {
        Singleton<Common::TtlCommonTimer>::GetInstancePtr()->Start();
        SetState(&TtlBattleSetFigure::StateSelect);
    }
    TtlUnk14157f958* unk = g_14157f958;
    unk->Func7F9880();
    unk->Func7F9950();
}

// Without any figure on the field, the first one is put there.
void TtlBattleSetFigure::StateTimeUp() {
    TtlTeam* team = g_141581440->GetTeam(m_team);
    if (!team->GetFormation()) {
        std::vector<int> targets = team->GetTargets();
        if (!targets.empty()) {
            TtlFigure* figure = g_141581440->GetFigure(targets[0]);
            if (figure != nullptr) {
                int place = GetPlaceAt(m_team, 0);
                PlaceFigureAt(figure->GetMob(), place, Eva::EmMathConst::vZero);
            }
        }
    }
    if (TtlBattleScene* scene = g_1415681c0->m_scene) {
        scene->m_guide.Clear();
        scene->m_figure_info.SetVisible(0);
        scene->m_skill_info.SetVisible(0);
    }
    Decide();
}

void TtlBattleSetFigure::StateWaitPickedUp() {
    if (IsWaitOver(GetPrevCount(), 2)) {
        Singleton<Common::TtlCommonTimer>::GetInstancePtr()->SetPaused(0);
        SetState(&TtlBattleSetFigure::StateMove);
    }
}

void TtlBattleSetFigure::StateWaitPutDown() {
    if (IsWaitOver(GetPrevCount(), 3)) {
        Singleton<Common::TtlCommonTimer>::GetInstancePtr()->SetPaused(0);
        SetState(&TtlBattleSetFigure::StateSelect);
    }
}

void TtlBattleSetFigure::StateWaitCombos() {
    if (IsWaitOver(GetPrevCount(), 4)) SetState(&TtlBattleSetFigure::StateBeginActions);
}

// Puts the carried figure back and the one that took its place as well.
void TtlBattleSetFigure::CancelMove() {
    TtlBattleLogic* logic = g_141581440;
    int picked = logic->GetPicked();
    int mob = FindFigureAt(m_from_place);
    if (mob != -1 && mob != picked) {
        logic->GetFigure(mob);
        PlaceFigure(mob, g_141581440->GetTeam(m_team)->GetPlace(), Eva::EmMathConst::vZero);
    }
    PlaceFigure(picked, m_from_place, Eva::EmMathConst::vZero);
    m_from_place = -1;
    g_141581440->SetPicked(-1);
    SetState(&TtlBattleSetFigure::StateSelect);
    ClearEdge();
    ShowSkills(GetFigureAtCursor());
    UpdateActive(m_team, 0);
    Menu::sub_1408a4a70(3);
}

void TtlBattleSetFigure::PickUp() {
    int mob = GetFigureAtCursor();
    int place = g_141581440->GetTeam(m_team)->GetPlace();
    if (!IsFigure(mob)) return;
    TtlFigure* figure = g_141581440->GetFigure(mob);
    if (figure->GetTeam() != m_team) return;
    TtlBattleScene* scene = g_1415681c0->m_scene;
    if (figure->HasSkill(SKILL_FIXED)) {
        if (scene != nullptr) scene->m_window.Open(2, 1);
        return;
    }
    int picked = figure->GetMob();
    Common::TtlFigureAction::GetInstance()->Func8A21B0(picked, 0);
    m_from_place = place;
    TtlBattleLogic* logic = g_141581440;
    logic->SetPicked(figure->GetMob());
    UpdateMarksOf(figure->GetMob());
    UpdateActive(m_team, 0);
    int cursor = g_141581440->GetTeam(m_team)->GetPlace();
    PlaceFigureAt(g_141581440->GetPicked(), cursor, s_carried);
    SetState(&TtlBattleSetFigure::StatePickedUp);
    {
        int index = g_141581440->GetPicked();
        Common::Scene* view = Singleton<Common::Scene>::GetInstancePtr();
        Common::HUDCharaEdgeParam param;
        view->GetHUDCharaEdge(param);
        if (index != -1) {
            Common::SceneColorPaletteManager& palette =
                Singleton<Common::GameRenderPass>::GetInstancePtr()->GetColorPaletteManager();
            Common::SceneColorPaletteManager::PaletteParam color =
                palette.GetColorPaletteParam(index + kPaletteOfFigures);
            *reinterpret_cast<unsigned int*>(&color.color) = 0xffb0ff49;
            palette.SetColorPaletteParam(index + kPaletteOfFigures, color);
            param.flags[index] = 1;
            param.mode = 1;
            param.enable = 1;
            view->SetHUDCharaEdge(param);
        }
    }
    Menu::sub_1408a4a70(0x33);
    if (scene != nullptr) scene->m_guide.Set(2);
}

// Places the figures of the computer.
void TtlBattleSetFigure::PlaceOtherTeam(int announce) {
    TtlPlacePicker::Result result = *m_picker.Pick(1);
    TtlBattleLogic* logic = g_141581440;
    for (int i = 0; i < 5; ++i) {
        int mob = i + 7;
        if (logic->GetFigure(mob)->Func90A360() && logic->GetFigure(mob)->Func90A1F0()) {
            PlaceFigureAt(mob, mob + 6, Eva::EmMathConst::vZero);
        }
    }
    for (const TtlPlacePicker::Placement& placement : result.m_placements) {
        int place = GetPlaceAt(1, placement.m_position);
        int mob = placement.m_mob;
        PlaceFigureAt(mob, place, Eva::EmMathConst::vZero);
        if (announce) Common::TtlFigureAction::GetInstance()->Func8A21B0(mob, 2);
    }
    if (TtlBattleScene* scene = g_1415681c0->m_scene) {
        scene->m_boards[1].Func895950();
        scene->m_boards[1].Func895A40();
    }
    if (announce) Menu::sub_1408a4a70(0x34);
}

void TtlBattleSetFigure::ShowCursor(int place) {
    int shown = IsBench(place) ? VFX_CURSOR_BENCH : VFX_CURSOR;
    int hidden = IsBench(place) ? VFX_CURSOR : VFX_CURSOR_BENCH;
    float rotation = Func90B8F0(place) ? 0.0f : 3.1415927f;
    Vfx::g_14158f3a8->SetFlag0C(shown);
    Vfx::g_14158f3a8->SetVisible(shown, 1);
    {
        Eva::EmVector position;
        position = GetPlacePosition(place);
        Vfx::g_14158f3a8->SetPosition(shown, position);
    }
    Vfx::g_14158f3a8->SetRotationY(shown, rotation);
    Vfx::g_14158f3a8->SetVisible(hidden, 0);
}

// The current team is done.
void TtlBattleSetFigure::Decide() {
    if (TtlBattleScene* scene = g_1415681c0->m_scene) scene->m_timer.Func894C60(1);
    if (m_shown_mob != -1) {
        for (int i = VFX_RANGE_MAIN; i <= VFX_RANGE_LAST; ++i) Vfx::g_14158f3a8->Stop(i, 0);
        UpdateMarksOf(-1);
        m_shown_mob = -1;
    }
    HideMarks();
    for (int i = VFX_ACTIVE; i <= VFX_ACTIVE_LAST; ++i) Vfx::g_14158f3a8->Stop(i, 0);
    Func89B140();
    TtlBattleLogic* logic = g_141581440;
    if (Battle::g_14157f0b0->IsConnected()) {
        float time = static_cast<float>(Common::TtlFigureAction::SingleProc::GetTable().m_unk328);
        time -= Singleton<Common::TtlCommonTimer>::GetInstancePtr()->GetElapsed();
        g_141581440->Func913990(time);
        SetState(&TtlBattleSetFigure::StateSendPlaces);
    } else if (logic->GetSide() == 2) {
        if (m_team == 0) {
            SetState(&TtlBattleSetFigure::StateSwitchTeam);
        } else {
            SetState(&TtlBattleSetFigure::StateHideHud);
        }
    } else {
        SetState(&TtlBattleSetFigure::StateWaitDecided);
    }
}

// Marks the figures of a column that act together.
void TtlBattleSetFigure::ShowCombo(int team, int column) {
    static const int s_vfx_ids[][kTeamCount] = {{35, 38}, {36, 39}, {37, 40}};
    TtlBattleLogic* logic = g_141581440;
    int back = column + 3;
    int in_front = logic->GetBoard()->Func90B990(team, column);
    int in_back = logic->GetBoard()->Func90B990(team, back);
    int count = (in_back != 0) + (in_front != 0);
    if (count == 0) return;
    int index = VFX_COMBO + team * 3 + column % 3;
    Vfx::TtlVfxOwner* owner = Vfx::g_14158f3a8->GetOwner(index);
    owner->SetFlag0C();
    owner->SetVisible(1);
    int place = GetPlaceAt(team, in_back ? back : column);
    {
        Eva::EmVector position;
        position = GetPlacePosition(place);
        owner->SetPosition(position);
    }
    Eva::EmVector direction = team == 0 ? Eva::EmMathConst::vX : -Eva::EmMathConst::vX;
    Eva::EmVector front = -Eva::EmMathConst::vZ;
    owner->SetRotationY(Vfx::CalcAngleXZ(direction, front));
    int id;
    if (count >= 2) {
        id = s_vfx_ids[0][team];
    } else if (in_front) {
        id = s_vfx_ids[1][team];
    } else {
        id = s_vfx_ids[2][team];
    }
    Vfx::g_14158f3a8->PlayWithId(index, id, 1);
}

// Finds the positions from which the first skill of a figure works and shows
// what has changed.
void TtlBattleSetFigure::UpdateActive(int team, int sound) {
    if (!Func90D010(team)) return;
    TtlBattleLogic* logic = g_141581440;
    std::vector<int> mobs = logic->GetTeam(team)->GetMobs();
    int active[] = {0, 0, 0, 0, 0, 0};
    int other = GetOtherTeam(team);
    for (int mob : mobs) {
        TtlFigure* figure = logic->GetFigure(mob);
        if (mob == g_141581440->GetPicked()) continue;
        TtlSkillRange* range = figure->GetSkillRange(0);
        TtlSkillList* list = figure->GetSkillList(0);
        int id = list->m_ids.empty() ? -1 : list->m_ids.front().m_id;
        TtlSkillTable::Get()->Func907370(id);
        for (const TtlSkillId& skill : figure->GetSkillList(0)->m_ids) {
            const TtlSkillRecord* record = TtlSkillTable::Get()->Find(skill);
            if (!record->m_enabled) continue;
            int position = figure->GetPosition();
            if (range->IsUsed() && IsPosition(position) && range->Contains(TtlBattleLogic::GetOffset(position))) {
                switch (record->m_kind) {
                    case TtlSkillRecord::KIND_ANY:
                        active[position] = 1;
                        break;
                    case TtlSkillRecord::KIND_COLUMN: {
                        int own = figure->GetPosition();
                        int own_team = figure->GetTeam();
                        if (logic->GetBoard()->IsColumnComplete(own_team, own)) active[position] = 1;
                        break;
                    }
                    case TtlSkillRecord::KIND_ROW: {
                        int own = figure->GetPosition();
                        int own_team = figure->GetTeam();
                        if (logic->GetBoard()->IsRowComplete(own_team, own)) active[position] = 1;
                        break;
                    }
                    case TtlSkillRecord::KIND_TEAM3:
                        if (logic->GetTeam(figure->GetTeam())->GetFormation() == 3) active[position] = 1;
                        break;
                    case TtlSkillRecord::KIND_TEAM2:
                        if (logic->GetTeam(figure->GetTeam())->GetFormation() == 2) active[position] = 1;
                        break;
                    case TtlSkillRecord::KIND_TEAM1:
                        if (logic->GetTeam(figure->GetTeam())->GetFormation() == 1) active[position] = 1;
                        break;
                    case TtlSkillRecord::KIND_CORNER:
                        logic->GetBoard();
                        if (Func90B900(figure->GetPosition())) {
                            logic->GetBoard();
                            if (Func90B920(figure->GetPosition())) active[position] = 1;
                        }
                        break;
                }
            }
            if (IsPosition(position) && !active[position]) continue;
            for (const TtlSkillRecord::Condition& condition : record->m_conditions) {
                switch (condition.m_kind) {
                    case TtlSkillRecord::Condition::KIND_OWN:
                        for (int index : logic->GetTeam(team)->GetMobs()) {
                            if (index != figure->GetMob() &&
                                logic->GetFigure(index)->GetCharacter() == condition.m_character) {
                                int own = figure->GetPosition();
                                if (own != -1) {
                                    active[own] = 1;
                                    break;
                                }
                            }
                        }
                        break;
                    case TtlSkillRecord::Condition::KIND_OTHER_TARGETS:
                        for (int index : logic->GetTeam(other)->GetTargets()) {
                            if (logic->GetFigure(index)->GetCharacter() == condition.m_character) {
                                int own = figure->GetPosition();
                                if (own != -1) {
                                    active[own] = 1;
                                    break;
                                }
                            }
                        }
                        break;
                    case TtlSkillRecord::Condition::KIND_OTHER:
                        for (int index : logic->GetTeam(other)->GetMobs()) {
                            if (logic->GetFigure(index)->GetCharacter() == condition.m_character) {
                                int own = figure->GetPosition();
                                if (own != -1) {
                                    active[own] = 1;
                                    break;
                                }
                            }
                        }
                        break;
                    case TtlSkillRecord::Condition::KIND_BOTH: {
                        int teams[] = {team, other};
                        for (int current : teams) {
                            for (int index : logic->GetTeam(current)->GetMobs()) {
                                if (logic->GetFigure(index)->GetCharacter() == condition.m_character) {
                                    int own = figure->GetPosition();
                                    if (own != -1) {
                                        active[own] = 1;
                                        break;
                                    }
                                }
                            }
                        }
                        break;
                    }
                }
            }
        }
    }
    for (int i = 0; i < sizeof(active) / sizeof(active[0]); ++i) {
        int works = active[i];
        if (works == m_active[team][i]) continue;
        int index = VFX_ACTIVE + team * kPositionCount + i;
        Vfx::TtlVfxUtil* vfx = Vfx::g_14158f3a8;
        if (works) {
            int place = GetPlaceAt(team, i);
            vfx->SetFlag0C(index);
            vfx->Play(index, 1);
            Eva::EmVector position;
            position = GetPlacePosition(place);
            vfx->SetPosition(index, position);
            if (sound) Menu::sub_1408a4a70(0x38);
        } else {
            vfx->Stop(index, 1);
        }
        m_active[team][i] = works;
    }
}

// The tables hold the places of the first team; the second one sees the board
// from the other side.
static inline int MirrorPlace(int place) {
    if (GetTeamOfPlace(place) == 0) {
        place += kPlacesOfTeam;
    } else if (GetTeamOfPlace(place) == 1) {
        place -= kPlacesOfTeam;
    }
    return place;
}

int TtlBattleSetFigure::MoveCursor(int anywhere) {
    int pad = m_team != 0;
    int place = g_141581440->GetTeam(m_team)->GetPlace();
    if (m_team == 1) place = MirrorPlace(place);
    TtlCursorMover mover;
    mover.Move(pad, &place);
    if (m_team == 1) place = MirrorPlace(place);
    if (anywhere == 1 || GetTeamOfPlace(place) == m_team) {
        TtlBattleLogic* logic = g_141581440;
        if (place != logic->GetTeam(m_team)->GetPlace()) {
            logic->GetTeam(m_team)->SetPlace(place);
            ShowCursor(place);
            return 1;
        }
    }
    return 0;
}

// Finds the columns and rows that the skills of a team need complete.
void TtlBattleSetFigure::UpdateMarks(int team) {
    TtlBattleLogic* logic = g_141581440;
    int columns[kPositionCount];
    int rows[kPositionCount];
    for (int& mark : columns) mark = MARK_NONE;
    for (int& mark : rows) mark = MARK_NONE;
    std::vector<int> mobs = logic->GetTeam(team)->GetMobs();
    for (int mob : mobs) {
        TtlFigure* figure = logic->GetFigure(mob);
        for (int i = 0; i < 4; ++i) {
            TtlSkillRange* range = figure->GetSkillRange(i);
            TtlSkillList* list = figure->GetSkillList(i);
            int id = list->m_ids.empty() ? -1 : list->m_ids.front().m_id;
            TtlSkillTable::Get()->Func907370(id);
            for (const TtlSkillId& skill : figure->GetSkillList(i)->m_ids) {
                const TtlSkillRecord* record = TtlSkillTable::Get()->Find(skill);
                if (!logic->Func9193F0(figure->GetMob(), i) || !record->m_enabled) continue;
                int position = figure->GetPosition();
                if (!range->IsUsed() || !range->Contains(TtlBattleLogic::GetOffset(position))) continue;
                switch (record->m_kind) {
                    case TtlSkillRecord::KIND_COLUMN: {
                        int own_team = figure->GetTeam();
                        if (logic->GetBoard()->IsColumnComplete(own_team, position)) {
                            int picked = g_141581440->GetPicked();
                            if (IsFigure(picked)) {
                                int other = logic->GetFigure(picked)->GetPosition();
                                if (other != -1 && other % 3 == position % 3) {
                                    columns[position] = MARK_OPEN;
                                    break;
                                }
                            }
                            columns[position] = MARK_ACTIVE;
                        } else if (IsPosition(position)) {
                            columns[position] = MARK_OPEN;
                        }
                        break;
                    }
                    case TtlSkillRecord::KIND_ROW: {
                        int own = figure->GetPosition();
                        int own_team = figure->GetTeam();
                        if (logic->GetBoard()->IsRowComplete(own_team, own)) {
                            int picked = g_141581440->GetPicked();
                            if (IsFigure(picked)) {
                                int other = logic->GetFigure(picked)->GetPosition();
                                if (other != -1 && other / 3 == position / 3) {
                                    rows[position] = MARK_OPEN;
                                    break;
                                }
                            }
                            rows[position] = MARK_ACTIVE;
                        } else if (IsPosition(position)) {
                            rows[position] = MARK_OPEN;
                        }
                        break;
                    }
                }
            }
        }
    }
    for (int i = 0; i < kPositionCount; ++i) {
        if (columns[i] != m_column_marks[i]) m_column_marks[i] = columns[i];
        if (rows[i] != m_row_marks[i]) m_row_marks[i] = rows[i];
    }
}

// Shows the places that the skills of a figure cover; -1 for none.
void TtlBattleSetFigure::ShowSkills(int mob) {
    if (mob == m_shown_mob) return;
    if (m_shown_mob != -1) {
        for (int i = VFX_RANGE_MAIN; i <= VFX_RANGE_LAST; ++i) Vfx::g_14158f3a8->Stop(i, 0);
    }
    if (mob != -1) {
        TtlBattleLogic* logic = g_141581440;
        TtlFigure* figure = logic->GetFigure(mob);
        int team = figure->GetTeam();
        for (int i = 0; i < 4; ++i) {
            TtlSkillRange* range = figure->GetSkillRange(i);
            const TtlSkillRecord* record = figure->GetSkillRecord(i, 0);
            if (!logic->Func9193F0(mob, i) || !record->m_enabled) continue;
            for (int position = 0; position < kPositionCount; ++position) {
                int offset = TtlBattleLogic::GetOffset(position);
                if (!range->IsUsed() || !range->Contains(offset)) continue;
                int index = (IsMainSkill(i) ? VFX_RANGE_MAIN : VFX_RANGE_OTHER) + position;
                int place = GetPlaceAt(team, position);
                Vfx::TtlVfxUtil* vfx = Vfx::g_14158f3a8;
                vfx->SetFlag0C(index);
                vfx->Play(index, 1);
                Eva::EmVector center;
                center = GetPlacePosition(place);
                vfx->SetPosition(index, center);
            }
        }
    }
    UpdateMarksOf(mob);
    m_shown_mob = mob;
}

// Draws a line along each marked column and row, with arrows.
void TtlBattleSetFigure::ShowMarks(int team) {
    Vfx::TtlVfxUtil* vfx = Vfx::g_14158f3a8;
    for (unsigned int i = VFX_COLUMN; i <= VFX_LINE_LAST; ++i) vfx->SetVisible(i, 0);
    for (unsigned int i = VFX_COLUMN_ARROW; i <= VFX_ARROW_LAST; ++i) vfx->SetVisible(i, 0);
    int next_column = VFX_COLUMN;
    int column_arrow = VFX_COLUMN_ARROW;
    int pair = VFX_ROW_ARROW_PAIR + 1;
    int column_shown[] = {0, 0, 0};
    int row_arrow = VFX_ROW_ARROW;
    int row_shown[] = {0, 0, 0};
    int next_row = VFX_ROW;
    for (int i = 0; i < sizeof(m_row_marks) / sizeof(m_row_marks[0]); ++i) {
        GetPlaceAt(team, i);
        Eva::EmVector center = Func89DB10();
        int column_mark = m_column_marks[i];
        int row = i / 3;
        if (column_mark == MARK_OPEN || column_mark == MARK_ACTIVE) {
            const float depths[] = {2.6f, 0.0f, -2.6f};
            int column = i % 3;
            Eva::EmVector offset;
            offset.x = -3.81f;
            offset.y = 0.0f;
            offset.z = depths[column];
            offset.w = 0.0f;
            if (!column_shown[column]) {
                int index = column_mark == MARK_OPEN ? next_column : VFX_COLUMN_ACTIVE;
                vfx->SetVisible(index, 1);
                vfx->SetPosition(index, center + offset);
                ++next_column;
                column_shown[column] = 1;
            }
            if (static_cast<unsigned int>(column_arrow - VFX_COLUMN_ARROW) < 3) {
                int index = column_arrow;
                float rotation = Func90BBC0(i) ? 0.0f : 3.1415927f;
                vfx->SetVisible(index, 1);
                vfx->SetPosition(index, center + offset);
                vfx->SetRotationY(index, rotation);
                ++column_arrow;
            }
        }
        int row_mark = m_row_marks[i];
        if (row_mark == MARK_OPEN || row_mark == MARK_ACTIVE) {
            const float widths[] = {-2.41f, -5.12f};
            const float depths[] = {-0.14f, 0.14f};
            Eva::EmVector offset;
            offset.x = widths[row];
            offset.y = 0.0f;
            offset.z = depths[row];
            offset.w = 0.0f;
            if (!row_shown[row]) {
                int index = row_mark == MARK_OPEN ? next_row : VFX_ROW_ACTIVE;
                vfx->SetVisible(index, 1);
                vfx->SetPosition(index, center + offset);
                ++next_row;
                row_shown[row] = 1;
            }
            if (static_cast<unsigned int>(row_arrow - VFX_ROW_ARROW) < 3) {
                if (Func90B920(i)) {
                    Eva::EmVector first;
                    first.x = widths[row];
                    first.y = 0.0f;
                    first.z = 1.16f;
                    first.w = 0.0f;
                    Eva::EmVector second;
                    second.x = widths[row];
                    second.y = 0.0f;
                    second.z = -1.44f;
                    second.w = 0.0f;
                    int index = pair;
                    vfx->SetVisible(index - 1, 1);
                    vfx->SetPosition(index - 1, center + first);
                    vfx->SetRotationY(index - 1, 0.0f);
                    vfx->SetVisible(index, 1);
                    vfx->SetPosition(index, center + second);
                    vfx->SetRotationY(index, 3.1415927f);
                } else {
                    int index = row_arrow;
                    float rotation = Func90BBE0(i) ? 3.1415927f : 0.0f;
                    vfx->SetVisible(index, 1);
                    vfx->SetPosition(index, center + offset);
                    vfx->SetRotationY(index, rotation);
                }
                ++row_arrow;
                pair += 2;
            }
        }
    }
}

// Updates the marks; those of the carried figure count as open.
void TtlBattleSetFigure::UpdateMarksOf(int mob) {
    UpdateMarks(m_team);
    TtlBattleLogic* logic = g_141581440;
    if (IsFigure(mob) && IsPosition(mob) && g_141581440->GetPicked() == mob) {
        TtlFigure* figure = logic->GetFigure(mob);
        for (int i = 0; i < 4; ++i) {
            TtlSkillRange* range = figure->GetSkillRange(i);
            TtlSkillList* list = figure->GetSkillList(i);
            int id = list->m_ids.empty() ? -1 : list->m_ids.front().m_id;
            TtlSkillTable::Get()->Func907370(id);
            for (const TtlSkillId& skill : figure->GetSkillList(i)->m_ids) {
                const TtlSkillRecord* record = TtlSkillTable::Get()->Find(skill);
                if (!record->m_enabled) continue;
                int position = figure->GetPosition();
                if (!range->IsUsed() || !IsPosition(position) ||
                    !range->Contains(TtlBattleLogic::GetOffset(position))) {
                    continue;
                }
                switch (record->m_kind) {
                    case TtlSkillRecord::KIND_COLUMN:
                        if (m_column_marks[position] != MARK_ACTIVE) m_column_marks[position] = MARK_OPEN;
                        break;
                    case TtlSkillRecord::KIND_ROW:
                        if (m_row_marks[position] != MARK_ACTIVE) m_row_marks[position] = MARK_OPEN;
                        break;
                }
            }
        }
    }
    ShowMarks(m_team);
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
