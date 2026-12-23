#include "Game/Event/TtlBattleAction.h"
#include <algorithm>
#include <cstring>
#include "Drv/Drv.h"
#include "Drv/Pad/PadModule.h"
#include "Game/Battle/CameraManager.h"
#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobStateUtil.h"
#include "Game/Battle/MobVfxParam.h"
#include "Game/Battle/Shot/Manager.h"
#include "Game/Common/InputMgr.h"
#include "Game/Common/TtlSoundUtil.h"
#include "XG/Heap.h"

const XG::Drv::Pad::Input* sub_1402eeec0();
int sub_1402eef80(int mask);

namespace XG {
namespace Log {
XGCORE_API void OutputString(const char* name, const char* format, ...);
}

namespace Game {
const char* GetCharacterCode(int code);  // 0x14028ff60

namespace Common {
float GetRenderFrameRate();  // 0x1402a7150
void PlayCommonTimerCue();   // 0x1408a4c10
}  // namespace Common

namespace Battle {

int CharCodeToId(const char* code);  // 0x140290000

extern NeNetworkManager* g_14157f0b0;

// The file with the combos of the figures; 0x38 bytes, RTTI AICFile.
class AICFile {
public:
    AICFile();  // 0x140195940
    virtual ~AICFile();

    void Load(const char* path);  // 0x1401959e0
    int IsLoaded();               // 0x140195a50

private:
    void* m_unk08[6];
};
static_assert(sizeof(AICFile) == 0x38, "file allocation");
AICFile* g_14158fe08;

// Private functions and members of Mob that the fight uses.
struct TtlFighter {
    void SetTarget(Mob* target, int unk0);        // 0x140078380
    int CanUseSkill(int slot, int unk0);          // 0x1400d04e0
    void SetMoveSpeed(float unk0, float unk1);    // 0x1400d5350
    void SetHitstopFlash(float frames);           // 0x1400d5390
    void ResetForStart(int in_air);               // 0x1400d5c90
    void ResetForDemo(int in_air);                // 0x1400d6cb0
    void SetHp(float value);                      // 0x1400d95d0
    void SetValue6558(int value);                 // 0x1400d9dc0
    void StartShake(int kind);                    // 0x1400c3ac0
    void* GetComboFile();                         // 0x1400c7fc0
    int GetSizeClass() const;            // 0x1400c8360, GUESS: name
    float GetHp() const;                          // 0x1400c8be0

    unsigned char m_unk0000[0x54];
    unsigned int m_flags54;
    unsigned int m_flags58;
    unsigned char m_unk005c[0x1c];
    unsigned int m_flags78;
    unsigned char m_unk007c[0x1124];
    struct TtlLocker* m_unk11a0;
    unsigned char m_unk11a8[0xbb8];
    Eva::EmVector m_unk1d60;
    Eva::EmVector m_hit_direction;   // +0x1d70
    unsigned char m_unk1d80[0x10c];
    int m_combo_hits;                // +0x1e8c
    unsigned char m_unk1e90[0x190];
    Mob* m_target;                   // +0x2020
    int m_unk2028;
    unsigned char m_unk202c[0x108];
    int m_unk2134;
    unsigned char m_unk2138[8];
    int m_unk2140;
    int m_unk2144;
};
struct TtlLocker {
    void Func070070(int unk0);  // 0x140070070
};
// A getter of TtlBattleAICombo that its header does not list yet.
struct TtlComboView {
    int IsPlaying() const;  // folded: 0x1403f1410
};
static inline int IsPlaying(const TtlBattleAICombo& combo) {
    return reinterpret_cast<const TtlComboView*>(&combo)->IsPlaying();
}

static inline TtlFighter* GetFighter(Mob* mob) { return reinterpret_cast<TtlFighter*>(mob); }

// Fields of the battle camera.
struct TtlCamera {
    virtual void vf00();
    virtual void Reset();
    virtual void vf02();
    virtual void vf03();
    virtual void StartEffect(int effect, float time, int flags, const void* unk3, const void* unk4);
    virtual void StopEffect(int unk0);

    unsigned char m_unk008[0x30c];
    int m_unk314;
    unsigned char m_unk318[0x51c];
    int m_unk834;
    int m_unk838;
    int m_unk83c;
};
static inline TtlCamera* GetTtlCamera(CameraManager* manager) {
    return reinterpret_cast<TtlCamera*>(manager->GetSlot(0));
}

struct TtlStageCamera {
    unsigned char m_unk000[0x3a0];
    void* m_unk3a0;
};
void Func873350(int camera, const CameraFixed& blend);  // 0x140873350
void Func8734E0(int camera, const CameraFixed& blend);  // 0x1408734e0
void Func873550(Mob* mob);                              // 0x140873550
TtlStageCamera* Func873570();                           // 0x140873570
void Func873640(const Eva::EmVector* position);         // 0x140873640
void Func8737F0(Mob* mob);                              // 0x1408737f0

namespace Shot {
extern Manager* g_14157f960;
}

}  // namespace Battle

namespace Event {

struct TtlTutorial {
    int Func89B5B0();   // 0x14089b5b0
    void Func89B640();  // 0x14089b640
    void Func89B650();  // 0x14089b650
};
extern TtlTutorial* g_141581438;

void Func89B0C0();                           // 0x14089b0c0
int Func89E4B0(int index);                   // 0x14089e4b0, number of a stage
Eva::EmVector GetStageOffset(int stage);     // 0x14089e4d0
int Func89E590();                            // 0x14089e590
int Func89E5E0(int unk0);                    // 0x14089e5e0
int Func89E970();                            // 0x14089e970
void Func89F420(int team, int unk1);         // 0x14089f420
int GetStageCount();                         // folded: 0x1402135c0, returns 17

enum { SKILL_21 = 21, SKILL_NO_SECOND_ACTION = 26 };
enum { BUTTON_10000 = 0x10000, BUTTON_20000 = 0x20000, BUTTON_40000 = 0x40000, BUTTON_80000 = 0x80000 };

// The chance of a pursuit depends on a value of each figure: the last row whose
// condition holds counts.
struct ChanceRow {
    enum Operator { LESS, GREATER, LESS_EQUAL, GREATER_EQUAL };

    int m_limit;
    int m_operator;
    int m_chance;
};
static ChanceRow s_attacker_chances[] = {{70, 3, 5}, {70, 0, 10}, {50, 0, 15}, {10, 0, 20}};
static ChanceRow s_target_chances[] = {{40, 0, 5}, {40, 3, 10}, {50, 3, 15}, {60, 3, 20}};

// Part of the values of TtlFigureAction.
struct PursuitTable {
    int m_chances[8];
    float m_time_rate;     // +0x20
    float m_start_speed;   // +0x24
    float m_speed;         // +0x28
};
static inline const PursuitTable* GetPursuitTable() {
    const Common::TtlFigureAction::Table* table = &Common::TtlFigureAction::SingleProc::GetTable();
    return table != nullptr ? reinterpret_cast<const PursuitTable*>(&table->m_unk2f4) : nullptr;
}

static inline int IsMatch(const ChanceRow& row, int value) {
    int result = 0;
    switch (row.m_operator) {
        case ChanceRow::LESS:
            if (value < row.m_limit) result = 1;
            break;
        case ChanceRow::GREATER:
            if (value > row.m_limit) result = 1;
            break;
        case ChanceRow::LESS_EQUAL:
            if (value <= row.m_limit) result = 1;
            break;
        case ChanceRow::GREATER_EQUAL:
            if (value >= row.m_limit) result = 1;
            break;
    }
    return result;
}

static inline int GetFirstPursuit(int kind) {
    int first;
    switch (kind) {
        case 0: first = 0; break;
        case 1: first = 5; break;
        case 2: first = 10; break;
        default: first = 0; break;
    }
    return first;
}

static inline int Clamp(int value, int low, int high) {
    if (value < low) return low;
    return value > high ? high : value;
}

static inline int FindChance(const ChanceRow* rows, int value) {
    int index;
    for (int i = 3; i >= 0; --i) {
        index = i;
        if (IsMatch(rows[i], value)) break;
    }
    return rows[index].m_chance;
}

static inline void SetVfxCallback(VfxCallbackEntry::Function function, void* context) {
    VfxCallbackEntry callback;
    callback.m_function = function;
    callback.m_context = context;
    GetVfxCallback() = callback;
}

static inline int IsCharacter(Battle::Mob* mob, const char* code) {
    int id = mob->GetStats().m_model0c;
    return id == Battle::CharCodeToId(code);
}

static inline Battle::Command* GetCommand(Battle::Mob* mob) {
    return reinterpret_cast<Battle::Command*>(mob->GetState4e8());
}

static inline Battle::TtlMobBody* GetTtlBody(Battle::Mob* mob) {
    return reinterpret_cast<Battle::TtlMobBody*>(mob->GetBody());
}

static inline const Battle::BattleAIComboFile* GetComboFile(Battle::Mob* mob) {
    return static_cast<const Battle::BattleAIComboFile*>(Battle::GetFighter(mob)->GetComboFile());
}

inline TtlEventAction* TtlBattleAction::FindAction() {
    if (!m_first_actions.empty()) return &m_first_actions.front();
    if (!m_second_actions.empty()) return &m_second_actions.front();
    return nullptr;
}

inline void TtlBattleAction::RemoveAction() {
    if (!m_first_actions.empty()) {
        m_first_actions.pop_front();
    } else if (!m_second_actions.empty()) {
        m_second_actions.pop_front();
    }
}

inline int TtlBattleAction::CanPlayAction() {
    TtlEventAction* action = GetAction();
    if (action != nullptr) {
        TtlFigure* figure = m_logic->GetFigure(action->m_mob);
        if (!figure->HasSkill(SKILL_NO_SECOND_ACTION) || action->m_kind == 0) return 1;
    }
    return 0;
}

inline void TtlBattleAction::ApplySkippable(int skippable) {
    if (m_logic == nullptr) return;
    if (m_skip == SKIP_NONE) {
        m_logic->SetSkippable(0);
        return;
    }
    m_logic->SetSkippable(skippable);
    if (IsSkipping()) return;
    if (m_scene == nullptr) return;
    if (skippable) {
        m_scene->m_skip_guide.Show();
    } else {
        m_scene->m_skip_guide.Hide();
    }
}

inline void TtlBattleAction::ApplyRates(Side* side, int fill, float rate) {
    if (side->m_mob == nullptr) return;
    Battle::MobStatsB0 stats = side->m_mob->GetStats();
    if (fill) {
        stats.m_factor088 = rate;
        stats.m_factor08c = rate;
        stats.m_factor090 = rate;
        stats.m_factor094 = rate;
    } else {
        stats.m_factor088 = side->m_rate2c;
        stats.m_factor08c = side->m_rate30;
        stats.m_factor090 = side->m_rate34;
        stats.m_factor094 = side->m_rate38;
    }
    side->m_mob->GetStats() = stats;
}

inline void TtlBattleAction::ReviveMob(Battle::Mob* mob) {
    if (mob == nullptr) return;
    Battle::GetFighter(mob)->m_flags54 &= ~8;
    mob->Heal(mob->GetStats().m_factor054);
    mob->AddKi(mob->GetStats().m_maxKi060, 0);
}

IPhase* TtlBattleAction::Create(int mode) { return XG_NEW TtlBattleAction(); }

void TtlBattleAction::LoadFile() {
    if (Battle::g_14158fe08 != nullptr) {
        delete Battle::g_14158fe08;
        Battle::g_14158fe08 = nullptr;
    }
    Battle::g_14158fe08 = XG_NEW Battle::AICFile();
    if (Battle::g_14158fe08 != nullptr) Battle::g_14158fe08->Load("data/chara/CMN_TTL/CMN_TTL.aic");
}

void TtlBattleAction::ReleaseFile() {
    if (Battle::g_14158fe08 != nullptr) {
        delete Battle::g_14158fe08;
        Battle::g_14158fe08 = nullptr;
    }
}

TtlBattleAction::TtlBattleAction()
    : m_finished(0),
      m_connected(0),
      m_damage_shown(0),
      m_shake(0),
      m_shake_time(-1),
      m_action_shown(0),
      m_timer(-1),
      m_last_team(-1),
      m_combo(nullptr),
      m_offset(Eva::EmMathConst::vW),
      m_logic(nullptr),
      m_system(nullptr),
      m_scene(nullptr),
      m_fade(nullptr),
      m_unk2d0(0),
      m_target_hp(0.0f),
      m_skip(SKIP_NONE),
      m_skip_fast(0) {
    SetState(nullptr);
}

inline TtlBattleAction::~TtlBattleAction() {}

void TtlBattleAction::Start() {
    m_logic = g_141581440;
    m_system = g_1415681c0;
    m_scene = m_system != nullptr ? m_system->m_scene : nullptr;
    m_fade = Singleton<Common::ScrFade>::GetInstancePtr();
    Eva::EmVector offset = Eva::EmMathConst::vW;
    if (m_system != nullptr) offset = GetStageOffset(m_system->m_stage);
    m_offset = offset;
    if (Vfx::Manager* manager = Singleton<Vfx::Manager>::GetInstancePtr()) manager->Func39D0(-1);
    if (m_logic != nullptr) {
        m_connected = Battle::g_14157f0b0->IsConnected();
        int phase = m_logic->IsFirstTurn();
        if (phase == 2 || phase == 3) {
            Func89B0C0();
            Next(&TtlBattleAction::StateLoad);
        } else {
            m_finished = 1;
        }
    } else {
        m_finished = 1;
    }
    if (!Func89E970() && !m_connected) {
        m_skip = SKIP_POSSIBLE;
        ApplySkippable(0);
    } else {
        m_skip = SKIP_NONE;
        ApplySkippable(0);
    }
    if (m_logic != nullptr) m_logic->SetSkipRequest(0, 0);
}

void TtlBattleAction::Update() {
    if (m_logic->IsSkipRequested() && m_skip == SKIP_POSSIBLE) {
        m_skip = SKIP_FADE;
        m_skip_fast = m_logic->IsSkipFast();
        if (Func89E590()) {
            if (TtlTutorial* tutorial = g_141581438) {
                if (tutorial->Func89B5B0()) tutorial->Func89B640();
            }
        }
        if (m_fade != nullptr) {
            Common::ScrFade::Color color;
            color.rgba = 0xff000000;
            m_fade->SetColor(color);
            m_fade->SetEnable(1);
            m_fade->SetDuration(15.0f);
            m_fade->StartFadeOut();
        }
        if (m_scene != nullptr) {
            if (m_skip_fast) {
                m_scene->Func1B90D0(1);
                m_scene->m_turn.Func8962F0();
                m_scene->m_damage.Clear();
                m_scene->m_announce.Clear();
                m_scene->m_fight.Func8874F0(1);
            } else {
                m_scene->m_damage.Clear();
                m_scene->m_announce.Clear();
            }
            m_scene->m_guide.Clear();
            m_scene->m_skip_guide.Hide();
        }
    }
    if (m_logic != nullptr && m_logic->IsSkipReady() && m_skip == SKIP_FADE) {
        if (m_fade != nullptr) {
            if (m_fade->IsFadeOutFinished()) {
                m_skip = SKIP_RUN;
                Common::StopSoundPlayback(2, 100);
            }
        } else {
            m_skip = SKIP_RUN;
        }
        if (m_skip == SKIP_RUN) {
            if (Vfx::Manager* manager = Singleton<Vfx::Manager>::GetInstancePtr()) manager->Func39D0(-1);
        }
    }
    SingleBase::Update();
    if (!m_shake) m_combo.Update();
    if (m_attacker.m_mob != nullptr && m_timer >= 0) {
        --m_timer;
        if (m_timer == 0) {
            Battle::GetFighter(m_attacker.m_mob)->SetMoveSpeed(-1.0f, -1.0f);
            Battle::GetFighter(m_attacker.m_mob)->SetHitstopFlash(-1.0f);
            float frames = Common::GetRenderFrameRate() * 10000.0f;
            Battle::GetFighter(m_attacker.m_mob)->SetHitstopFlash(frames);
        }
    }
}

void TtlBattleAction::Finish() {
    SetVfxCallback(nullptr, nullptr);
    if (Battle::TtlCamera* camera = Battle::GetTtlCamera(Singleton<Battle::CameraManager>::GetInstancePtr())) {
        camera->Reset();
    }
    SetState(nullptr);
    if (m_system != nullptr) {
        for (int i = 0; i < TtlBattleSystem::kMobCount; ++i) {
            if (Battle::Mob* mob = m_system->GetMob(i)) {
                mob->GetFlags74() &= ~8;
                Battle::GetFighter(mob)->SetValue6558(0);
            }
        }
    }
}

int TtlBattleAction::GetNextPhase() {
    if (m_logic == nullptr) return 19;
    int next;
    switch (m_logic->IsFirstTurn()) {
        case 4:
            next = 17;
            break;
        case 5:
            next = 19;
            break;
        default:
            next = 17;
            break;
    }
    return next;
}

TtlEventAction* TtlBattleAction::GetAction() { return FindAction(); }

void TtlBattleAction::PopAction() { RemoveAction(); }

int TtlBattleAction::HasAction() { return CanPlayAction(); }

void TtlBattleAction::SetSkippable(int skippable) { ApplySkippable(skippable); }

void TtlBattleAction::Revive(Battle::Mob* mob) { ReviveMob(mob); }

void TtlBattleAction::SetRates(Side* side, int fill, float rate) { ApplyRates(side, fill, rate); }

void TtlBattleAction::SetRate3c(Side* side, int half) {
    if (side->m_mob == nullptr) return;
    Battle::MobStatsB0 stats = side->m_mob->GetStats();
    stats.m_factor13c = half ? 0.5f : side->m_rate3c;
    side->m_mob->GetStats() = stats;
}

// Plays all actions at once.
void TtlBattleAction::PlayActions(int timing) {
    if (m_logic == nullptr) return;
    while (TtlEventAction* action = FindAction()) {
        TtlFigure* figure = m_logic->GetFigure(action->m_mob);
        if (figure->HasSkill(SKILL_NO_SECOND_ACTION) && action->m_kind != 0) break;
        m_logic->Func912A90(timing, GetAction());
        RemoveAction();
    }
}

// Asks the logic for the actions of a point in time.
void TtlBattleAction::CollectActions(int timing) {
    m_first_actions.clear();
    m_second_actions.clear();
    if (m_logic == nullptr) return;
    std::deque<TtlEventAction> actions;
    m_logic->CollectActions(timing, &actions);
    for (const TtlEventAction& action : actions) {
        if (action.m_kind == 0) {
            m_first_actions.push_back(action);
        } else {
            m_second_actions.push_back(action);
        }
    }
    if (IsSkipping()) PlayActions(timing);
}

// How far the attacker stands from the middle; large and small bodies need
// another distance.
float TtlBattleAction::GetAttackerDistance(Battle::Mob* mob, Battle::Mob* target, float distance) {
    if (mob == nullptr) return distance;
    if (distance == 41.5f && (IsCharacter(mob, "STN") ||
                              IsCharacter(mob, "STD"))) {
        distance += 0.5f;
    } else if (!IsCharacter(mob, "HIT") &&
               !IsCharacter(mob, "HIK")) {
        if (IsCharacter(mob, "JRN")) {
            distance += 6.0f;
        } else if (IsCharacter(mob, "GHL") && mob->GetStats().m_value10 == 1) {
            distance += 4.7f;
        } else if (IsCharacter(mob, "DDR") && target != nullptr &&
                   IsCharacter(target, "PIC")) {
            distance += 4.8f;
        } else if (distance == 41.5f && IsCharacter(mob, "BUL") &&
                   target != nullptr && IsCharacter(target, "PIC")) {
            distance += 3.5f;
        } else {
            switch (Battle::GetFighter(mob)->GetSizeClass()) {
                case 0:
                case 1:
                    distance += 2.0f;
                    break;
                case 2:
                    distance += 2.7f;
                    break;
                case 3:
                    distance += 4.0f;
                    break;
                case 4:
                    distance += 6.0f;
                    break;
                case 5:
                case 6:
                    distance += 10.0f;
                    break;
            }
        }
    } else {
        if (distance == 41.5f) {
            distance += 1.5f;
        } else {
            distance += 3.0f;
        }
    }
    return distance;
}

float TtlBattleAction::GetTargetDistance(Battle::Mob* mob, float distance) {
    if (mob != nullptr) {
        switch (Battle::GetFighter(mob)->GetSizeClass()) {
            case 0:
            case 1:
            case 2:
                distance += 0.5f;
                break;
            case 3:
            case 4:
                distance += 2.0f;
                break;
            case 5:
            case 6:
                distance += 10.0f;
                break;
        }
    }
    return distance;
}

// Draws whether the attacker may add a pursuit.
int TtlBattleAction::CanPursue(TtlFigure* target, TtlFigure* attacker) {
    float rate = static_cast<float>(target->GetValue()) / target->GetMaxValue();
    int percent = static_cast<int>(rate * 100.0f);
    if (const PursuitTable* table = GetPursuitTable()) {
        for (int i = 0; i < 4; ++i) s_attacker_chances[i].m_chance = table->m_chances[i];
    }
    int chance = FindChance(s_attacker_chances, percent);
    int level = attacker->GetLevel();
    if (const PursuitTable* table = GetPursuitTable()) {
        for (int i = 0; i < 4; ++i) s_target_chances[i].m_chance = table->m_chances[4 + i];
    }
    chance += FindChance(s_target_chances, level);
    if (attacker->HasSkill(SKILL_21)) {
        int bonus = attacker->Func9099F0(SKILL_21);
        chance += Clamp(bonus, 0, 100);
    }
    chance = (std::min)(chance, 100);
    if (m_logic != nullptr) {
        if (m_logic->Func918F00(2)) {
            if (attacker->GetTeam() == 0) chance = -1;
        } else if (m_logic->Func918F00(3)) {
            if (attacker->GetTeam() == 0) {
                int mob = m_logic->Func9183B0(attacker->GetTeam());
                if (mob == attacker->GetMob()) chance = 100;
            }
        }
    }
    int result = 0;
    if (Singleton<TtlSystemLogicRandom>::GetInstancePtr() != nullptr) {
        result = static_cast<int>(Singleton<TtlSystemLogicRandom>::GetInstancePtr()->GetInt() % 101) <= chance;
    }
    if (m_logic != nullptr && m_logic->HasSpecialAttack(attacker->GetMob())) result = 0;
    return result != 0;
}

// Ends the action that was played and shows the fighters again.
void TtlBattleAction::FinishAction(Side* attacker, Side* target) {
    if (attacker->m_mob == nullptr || target->m_mob == nullptr || m_system == nullptr) return;
    if (GetAction() == nullptr) return;
    TtlBattleSystem* system = m_system;
    int index = GetAction()->m_mob;
    Battle::Mob* mob = system->GetMob(index);
    if (mob == nullptr) return;
    if (Battle::MobBody* body = mob->GetBody()) body->vf53(0, 0);
    if (index != attacker->m_index && index != target->m_index) {
        Battle::GetFighter(mob)->SetHitstopFlash(-1.0f);
        mob->ChangeState(13);
        mob->vf63();
        attacker->m_mob->vf64(0);
        target->m_mob->vf64(0);
    } else {
        Battle::GetFighter(attacker->m_mob)->SetHitstopFlash(-1.0f);
        Battle::GetFighter(target->m_mob)->SetHitstopFlash(-1.0f);
        if (index == attacker->m_index) mob->ChangeState(13);
    }
    PopAction();
    m_scene->Func1B91B0(0, 0);
    {
        Battle::TtlHudFight::Param param;
        param.m_attacker = m_attacker.m_index;
        for (int target_index : m_logic->GetTargets()) param.m_targets.push_back(target_index);
        m_scene->m_fight.Show(param);
        m_scene->m_turn.Func8961E0(1);
    }
}

// Slows the fight down and shakes the camera at the last hit of the combo.
void TtlBattleAction::UpdateLastHit(Side* attacker, Side* target) {
    if (attacker->m_mob == nullptr || target->m_mob == nullptr) return;
    if (m_shake_time == -1 && attacker->m_unk24 == target->m_hits) {
        m_shake = 1;
        m_shake_time = 0;
        Battle::GetFighter(target->m_mob)->SetMoveSpeed(60.0f, 0.05f);
        Battle::GetFighter(target->m_mob)->StartShake(6);
        Battle::GetFighter(target->m_mob)->m_flags78 |= 0x100;
        Battle::GetFighter(attacker->m_mob)->SetHitstopFlash(28.0f);
        Battle::GetFighter(attacker->m_mob)->SetMoveSpeed(32.0f, 0.25f);
        if (Vfx::Manager* manager = Singleton<Vfx::Manager>::GetInstancePtr()) {
            MobVfxParam param;
            param.m_effectId00 = 5;
            param.m_owner08 = target->m_mob->GetVfxOwner();
            param.m_pos10 = Battle::GetFighter(target->m_mob)->m_unk1d60;
            param.m_dir20 = Battle::GetFighter(target->m_mob)->m_hit_direction;
            param.m_scale40.v = _mm_mul_ps(param.m_scale40.v, _mm_set1_ps(1.5f));
            param.m_scale40.w = 1.0f;
            manager->Play(&param, 0, 0, 0, -1, -1);
            Common::PlaySoundCue(2, 0x35);
        }
        if (Battle::TtlCamera* camera = Battle::GetTtlCamera(Singleton<Battle::CameraManager>::GetInstancePtr())) {
            camera->m_unk314 = 1;
            camera->StartEffect(6, 0.5323333f, 0, nullptr, nullptr);
        }
    } else if (m_shake == 1 && m_shake_time >= 0) {
        if (++m_shake_time >= 60) m_shake = 0;
    }
}

// Returns whether the current action is over.
int TtlBattleAction::UpdateAction(Side* attacker, Side* target, int timing) {
    TtlBattleLogic* logic = m_logic;
    if (logic != nullptr) {
        if (m_scene != nullptr && GetAction() != nullptr) {
            TtlEventAction* action = GetAction();
            if (!m_action_shown) {
                if (!m_first_actions.empty() || !m_second_actions.empty()) logic->Func912A90(timing, action);
                m_action_shown = 1;
            }
            TtlBattleScene* scene = m_scene;
            if (m_skip == SKIP_RUN) {
                scene->m_detail_window.Close();
                scene->m_action_card.Close();
            }
            if (!scene->m_detail_window.IsBusy() && scene->m_action_card.IsFinished()) return 1;
        }
    }
    return 0;
}

int TtlBattleAction::SendPursuit(int kind, int count) {
    if (Battle::g_14157f0b0->IsConnected()) {
        float time = g_141581440->GetSyncTime();
        m_pursuit.SetTimeout(static_cast<int>(Common::GetRenderFrameRate() * time));
        m_pursuit.Start();
        Battle::RawPacketTTLPursuit packet;
        std::memset(&packet, 0, sizeof(packet));
        packet.m_type = Battle::RawPacketTTLPursuit::TYPE;
        packet.m_target = Battle::RawPacketTTL::TARGET_ALL;
        packet.m_session = static_cast<unsigned char>(Battle::NeNetworkManager::GetOwnSession());
        packet.m_kind = kind;
        packet.m_count = count;
        m_pursuit.Send(packet);
        return 1;
    }
    return 0;
}

int TtlBattleAction::SendReady() {
    if (Battle::g_14157f0b0->IsConnected()) {
        float time = g_141581440->GetSyncTime();
        m_ready.SetTimeout(static_cast<int>(Common::GetRenderFrameRate() * time));
        m_ready.Start();
        Battle::RawPacketTTLReady packet;
        std::memset(&packet, 0, sizeof(packet));
        packet.m_type = Battle::RawPacketTTLReady::TYPE;
        packet.m_target = Battle::RawPacketTTL::TARGET_ALL;
        packet.m_session = static_cast<unsigned char>(Battle::NeNetworkManager::GetOwnSession());
        TtlBattleLogic* logic = g_141581440;
        packet.m_data.Set(4, logic->Func918710(), Singleton<TtlSystemLogicRandom>::GetInstancePtr()->GetSeed());
        m_ready.Send(packet);
        return 1;
    }
    return 0;
}

void TtlBattleAction::StateAttackEnd() {
    SetVfxCallback(nullptr, nullptr);
    CollectActions(TIMING_ATTACK_END);
    if (CanPlayAction()) {
        m_combo.Stop();
        Battle::Shot::g_14157f960->PostUpdate();
        StartAction(&m_attacker, &m_target);
        m_scene->m_guide.Set(4);
        Next(&TtlBattleAction::StateAttackEndActions);
    } else {
        Next(&TtlBattleAction::StateAfter);
    }
    if (IsCharacter(m_target.m_mob, "GKS")) {
        Battle::GetFighter(m_target.m_mob)->SetHp(m_target_hp);
    }
    if (IsCharacter(m_attacker.m_mob, "JRN")) {
        m_attacker.m_mob->GetFlags58() &= ~0x20000;
    }
}
void TtlBattleAction::StateAttackEndActions() {
    if (m_skip == SKIP_FADE) return;
    if (UpdateAction(&m_attacker, &m_target, TIMING_ATTACK_END)) {
        FinishAction(&m_attacker, &m_target);
        if (m_skip == SKIP_RUN) PlayActions(TIMING_ATTACK_END);
        if (HasAction()) {
            StartAction(&m_attacker, &m_target);
            Next(&TtlBattleAction::StateAttackEndActions);
        } else {
            m_scene->m_guide.Clear();
            Next(&TtlBattleAction::StateAfter);
        }
    }
}

void TtlBattleAction::StateWaitCombo() {
    if (m_attacker.m_mob == nullptr || m_target.m_mob == nullptr) return;
    m_target.m_hits = Battle::GetFighter(m_target.m_mob)->m_combo_hits;
    UpdateLastHit(&m_attacker, &m_target);
    if ((Battle::IsPlaying(m_combo) || m_shake) && m_skip != SKIP_RUN) return;
    Battle::CameraManager* manager = Singleton<Battle::CameraManager>::GetInstancePtr();
    if (Battle::TtlCamera* camera = Battle::GetTtlCamera(manager)) {
        camera->m_unk314 = 0;
        camera->StopEffect(1);
    }
    manager->SetLinkedMob(m_target.m_index);
    if (Battle::Command* command = GetCommand(m_attacker.m_mob)) command->SetControlEnabled(0);
    m_target.m_mob->ResetDamageState();
    Battle::GetFighter(m_target.m_mob)->m_flags78 &= ~0x100;
    CollectActions(m_attacker.m_special == 1 ? TIMING_SPECIAL_HIT : TIMING_HIT);
    Next(&TtlBattleAction::StateWaitTarget);
}

void TtlBattleAction::StateWaitDamage() {
    if (m_scene == nullptr || m_target.m_mob == nullptr) return;
    if (m_scene->m_damage.IsBusy() == 1 && m_skip != SKIP_RUN) return;
    if (m_skip == SKIP_FADE) return;
    m_damage_shown = 0;
    if (!m_target.m_knocked_out && m_target.m_drained == 1) {
        Revive(m_target.m_mob);
        m_target.m_drained = 0;
    }
    SetRates(&m_attacker, 1, 0.0f);
    if (Battle::TtlCamera* camera = Battle::GetTtlCamera(Singleton<Battle::CameraManager>::GetInstancePtr())) {
        camera->m_unk834 = 0;
    }
    Log::OutputString("attack_window", "ProcActionDamage_100");
    StateAfterDamage();
}

inline int TtlBattleAction::IsPursuitPossible(Side* attacker) {
    if (attacker->m_team == 0) return attacker->m_pursuit == PURSUIT_POSSIBLE;
    if (m_connected) return attacker->m_pursuit == PURSUIT_POSSIBLE;
    return 0;
}

void TtlBattleAction::StateAfterDamage() {
    if (m_attacker.m_mob == nullptr || m_target.m_mob == nullptr) return;
    if (m_target.m_knocked_out) {
        if (m_skip != SKIP_RUN) {
            if (m_skip != SKIP_FADE) {
                if (m_logic != nullptr && m_logic->Func9195B0(m_target.m_team)) {
                    m_scene->m_announce.Show(2, -1);
                } else {
                    m_scene->m_announce.Show(3, m_target.m_team);
                }
            }
            Next(&TtlBattleAction::StateKnockOut);
        } else {
            Log::OutputString("attack_window", "ProcActionAttackerEnd0");
            StateAttackEnd();
        }
    } else if (!IsSkipping() && IsPursuitPossible(&m_attacker)) {
        ApplySkippable(0);
        Battle::Shot::g_14157f960->PostUpdate();
        PlaceForPursuit(&m_attacker, &m_target);
        Battle::GetFighter(m_target.m_mob)->SetTarget(m_attacker.m_mob, 0);
        m_scene->m_announce.Show(9, -1);
        Battle::Func8734E0(2, Battle::CameraFixed(0));
        Battle::Func873640(&m_offset);
        Battle::Func873550(m_attacker.m_mob);
        Battle::Func8737F0(m_attacker.m_mob);
        if (Battle::Mob* mob = m_attacker.m_mob) {
            Battle::PlayFigureAction(mob, m_attacker.m_team == 0 ? 21 : 22);
            mob->ChangeState(0);
            Common::PlayIndexedSoundCue(m_attacker.m_index, 0x18);
        }
        SetVfxCallback(&TtlBattleAction::OnVfxStart, this);
        m_target.m_mob->vf63();
        if (const PursuitTable* table = GetPursuitTable()) {
            float frames = Common::GetRenderFrameRate() * 10000.0f;
            Battle::GetFighter(m_attacker.m_mob)->SetMoveSpeed(frames, table->m_start_speed);
        }
        Log::OutputString("attack_window", "ProcActionPursuit");
        Next(&TtlBattleAction::StatePursuit);
    } else {
        Log::OutputString("attack_window", "ProcActionAttackerEnd1");
        StateAttackEnd();
    }
}

void TtlBattleAction::StateKnockOut() {
    if (m_skip == SKIP_FADE) return;
    if (m_scene->m_announce.IsBusy()) return;
    m_scene->m_fight.Func8873A0();
    StateAttackEnd();
}

void TtlBattleAction::StateWaitAnnounce() {
    if (m_scene != nullptr && m_scene->m_announce.IsBusy()) return;
    Next(&TtlBattleAction::StateFadeOut);
}

void TtlBattleAction::StateFadeOut() {
    if (m_fade == nullptr || m_scene == nullptr) return;
    if (!IsSkipping()) {
        Common::ScrFade::Color color;
        color.rgba = 0xff000000;
        m_fade->SetColor(color);
        m_fade->SetEnable(1);
        m_fade->SetDuration(30.0f);
        m_fade->StartFadeOut();
        m_scene->Func1B90D0(1);
        m_scene->m_turn.Func8962F0();
        SetSkippable(0);
    } else if (!m_skip_fast) {
        m_scene->Func1B90D0(1);
        m_scene->m_turn.Func8962F0();
        m_scene->m_fight.Func8874F0(1);
    }
    ChangeBattleMusic(7);
    Next(&TtlBattleAction::StateReset);
}

// Puts all figures back to their places.
void TtlBattleAction::StateReset() {
    if ((m_fade == nullptr || !m_fade->IsFadeOutFinished()) && m_skip != SKIP_RUN) return;
    TtlBattleLogic* logic = m_logic;
    TtlBattleSystem* system = m_system;
    for (int i = 0; i < TtlBattleSystem::kMobCount; ++i) {
        if (Battle::Mob* mob = system->GetMob(i)) {
            TtlFigure* figure = logic->GetFigure(i);
            if (figure->Func90A360() == 1) {
                if ((figure->Func90A3D0() || figure->Func90A380()) && figure->Func90A1F0()) {
                    mob->vf64(0);
                    Battle::MobSetFpfValue(mob, 0);
                    Battle::MobSetValue6560(mob, 0);
                    Battle::GetFighter(mob)->ResetForStart(1);
                    Battle::GetFighter(mob)->m_flags78 &= ~4;
                    PlaceMob(figure->GetMob(), figure->GetPlace(), 1, &Eva::EmMathConst::vZero, 0);
                    Func89F110(mob, mob->GetFpfValue());
                }
                if (figure->Func90A3D0()) {
                    if (Battle::TtlMobBody* body = GetTtlBody(mob)) {
                        body->vf102(0);
                        body->vf80(1);
                    }
                }
            }
        }
    }
    Battle::Func873350(1, Battle::CameraFixed(0));
    Battle::Func873640(&Eva::EmMathConst::vW);
    Battle::CameraManager* manager = Singleton<Battle::CameraManager>::GetInstancePtr();
    manager->SetSubject(g_1415681c0->GetMob(0));
    manager->Snap();
    if (Battle::TtlStageCamera* camera = Battle::Func873570()) camera->m_unk3a0 = nullptr;
    if (m_connected) SendReady();
    if (m_connected && m_scene != nullptr) m_scene->m_window.Open(6, 1);
    Common::PlayCommonTimerCue();
    Next(&TtlBattleAction::StateWaitReady);
}

void TtlBattleAction::StateWaitReady() {
    int ready = ReceiveReady();
    if (m_connected == 1 && !ready) return;
    m_scene->m_window.Close(1);
    Next(&TtlBattleAction::StateEnd);
}

void TtlBattleAction::StateEnd() {
    if (static_cast<unsigned int>(GetPrevCount()) < 60) return;
    if (m_skip == SKIP_RUN && Func89E590()) {
        if (TtlTutorial* tutorial = g_141581438) {
            if (!tutorial->Func89B5B0()) tutorial->Func89B650();
        }
    }
    ApplySkippable(0);
    SetState(nullptr);
    m_finished = 1;
}

void TtlBattleAction::StateLoad() {
    if (Battle::g_14158fe08 == nullptr || !Battle::g_14158fe08->IsLoaded()) return;
    if (m_scene == nullptr) return;
    m_scene->Func1B91B0(0, 0);
    m_scene->m_turn.Func8961E0(1);
    m_scene->m_turn.Func8963F0();
    StateBegin();
}

void TtlBattleAction::StateAnnounceEnd() {
    if (m_skip == SKIP_FADE && m_fade != nullptr && !m_fade->IsFadeOutFinished()) return;
    if (m_scene != nullptr && m_logic != nullptr && !IsSkipping()) {
        m_scene->m_announce.Show(m_logic->Func918C90() ? 6 : 5, -1);
    }
    Next(&TtlBattleAction::StateWaitAnnounce);
}

// The skill that belongs to the kind of the attack can be used again.
inline int TtlBattleAction::CanAttackerMove(Side* attacker, Side* target) {
    if (m_logic == nullptr || attacker->m_mob == nullptr || target->m_mob == nullptr) return 0;
    if (Battle::GetFighter(target->m_mob)->m_combo_hits > 0) return 0;
    int slot;
    switch (m_logic->GetAttackKind()) {
        case 0x100: slot = 0; break;
        case 0x200: slot = 1; break;
        case 0x400: slot = 2; break;
        case 0x800: slot = 3; break;
        case 0x1000: slot = 4; break;
        case 0x2000: slot = 5; break;
        case 0x4000: slot = 6; break;
        case 0x8000: slot = 7; break;
        default: return 0;
    }
    return Battle::GetFighter(attacker->m_mob)->CanUseSkill(slot, 0);
}

// Waits until the target comes to rest and the attacker could go on.
void TtlBattleAction::StateWaitTarget() {
    if (!CanAttackerMove(&m_attacker, &m_target)) {
        if (m_skip != SKIP_RUN) return;
    }
    if (CanPlayAction()) {
        StartAction(&m_attacker, &m_target);
        m_scene->m_guide.Set(4);
        Next(&TtlBattleAction::StateHitActions);
    } else {
        StateDamage();
    }
}

void TtlBattleAction::StateHitActions() {
    int timing = m_attacker.m_special == 1 ? TIMING_SPECIAL_HIT : TIMING_HIT;
    if (UpdateAction(&m_attacker, &m_target, timing)) {
        FinishAction(&m_attacker, &m_target);
        if (m_skip == SKIP_RUN) PlayActions(timing);
        if (HasAction()) {
            StartAction(&m_attacker, &m_target);
            Next(&TtlBattleAction::StateHitActions);
        } else {
            m_scene->m_guide.Clear();
            Next(&TtlBattleAction::StateDamage);
        }
    }
}

static inline void Drain(Battle::Mob* mob) {
    if (mob != nullptr) mob->DrainHealth(mob->GetStats().m_value50, 0.0f, 1);
}

void TtlBattleAction::StateWaitAttack() {
    if (m_logic == nullptr || m_scene == nullptr) return;
    if (m_attacker.m_mob == nullptr || m_target.m_mob == nullptr) return;
    int done = 0;
    if (m_skip == SKIP_RUN) {
        m_damage_shown = 1;
        done = 1;
        m_logic->Func91A5C0();
    }
    m_target.m_hits = Battle::GetFighter(m_target.m_mob)->m_combo_hits;
    if (m_attacker.m_hits > 0) {
        if (!m_target.m_drained && m_target.m_hits >= m_attacker.m_hits - 1) {
            if (m_target.m_knocked_out == 1 ||
                (Battle::MobStateUtil::IsInLockSkill(m_target.m_mob) && m_attacker.m_special == 1)) {
                Drain(m_target.m_mob);
                SetRates(&m_attacker, 1, 9999.0f);
                m_target.m_drained = 1;
            }
        }
        if (!m_damage_shown && m_target.m_hits >= m_attacker.m_hits) {
            m_damage_shown = 1;
            m_scene->m_damage.Show(m_target.m_index, m_target.m_damage, 0, 0, 0, 0);
            m_logic->Func91A5C0();
        }
    }
    int wait = m_attacker.m_special == 1 && m_attacker.m_mob->GetStats().m_model0c == 0x72;
    if (!Battle::MobStateUtil::IsUsingSkill(m_attacker.m_mob) && !wait) {
        done = 1;
    } else if (m_damage_shown && !m_scene->m_damage.IsBusy()) {
        done = 1;
    }
    if ((m_damage_shown && !m_scene->m_damage.IsBusy() && wait) || done) {
        if (m_attacker.m_hits == 0) {
            if (m_target.m_knocked_out == 1 ||
                (Battle::MobStateUtil::IsInLockSkill(m_target.m_mob) && m_attacker.m_special == 1)) {
                Drain(m_target.m_mob);
                SetRates(&m_attacker, 1, 9999.0f);
                Battle::GetFighter(m_target.m_mob)->m_flags54 |= 8;
                m_target.m_drained = 1;
            }
        } else if (m_target.m_drained == 1) {
            if (!m_target.m_mob->vf62()) Battle::GetFighter(m_target.m_mob)->m_flags54 |= 8;
        }
        if (!m_damage_shown) {
            m_damage_shown = 1;
            m_scene->m_damage.Show(m_target.m_index, m_target.m_damage, 0, 0, 0, 0);
            m_logic->Func91A5C0();
        }
        if (Battle::Command* command = GetCommand(m_attacker.m_mob)) command->SetControlEnabled(0);
        Log::OutputString("attack_window", "ProcActionDamage");
        Next(&TtlBattleAction::StateWaitDamage);
    }
}

void TtlBattleAction::StatePursuit() {
    if (m_scene == nullptr || m_attacker.m_mob == nullptr) return;
    if (m_scene->m_announce.IsBusy()) return;
    Battle::GetFighter(m_attacker.m_mob)->SetMoveSpeed(-1.0f, -1.0f);
    if (const PursuitTable* table = GetPursuitTable()) {
        float frames = Common::GetRenderFrameRate() * 10000.0f;
        Battle::GetFighter(m_attacker.m_mob)->SetMoveSpeed(frames, table->m_speed);
    }
    m_timer = 150;
    if (m_attacker.m_team == 0) {
        if (Func89E5E0(8) && m_logic->Func918710() == 1) {
            Next(&TtlBattleAction::StateWaitPursuit);
        } else {
            StateOpenCommand();
        }
    } else {
        Next(&TtlBattleAction::StateOtherPursuit);
    }
}

void TtlBattleAction::StateWaitPursuit() {
    int updates = GetPrevCount();
    if (IsWaitOver(updates, 8)) Next(&TtlBattleAction::StateOpenCommand);
}

// The buttons of the pursuits.
static const unsigned int s_buttons[3][5] = {
    {BUTTON_80000, BUTTON_80000, BUTTON_80000, BUTTON_80000, BUTTON_80000},
    {BUTTON_80000, BUTTON_40000, BUTTON_40000, BUTTON_40000, BUTTON_40000},
    {BUTTON_80000, BUTTON_40000, BUTTON_80000, BUTTON_40000, BUTTON_80000},
};

void TtlBattleAction::StateOpenCommand() {
    if (m_scene == nullptr) return;
    unsigned int buttons[kButtonCount];
    for (int i = 0; i < sizeof(buttons) / sizeof(buttons[0]); ++i) buttons[i] = s_buttons[m_attacker.m_pursuit_kind][i];
    m_scene->m_command.Show(&buttons);
    float rate = 1.0f;
    if (const PursuitTable* table = GetPursuitTable()) rate = table->m_time_rate;
    m_scene->m_command_timer.Open(rate);
    Next(&TtlBattleAction::StateWaitCommand);
}

void TtlBattleAction::StateWaitCommand() {
    if (m_scene == nullptr) return;
    Battle::TtlBtlHudPursuit* command = &m_scene->m_command;
    if (!command->IsShown()) return;
    command->SetCurrent(m_attacker.m_pursuit_count);
    m_scene->m_command_timer.Start();
    Next(&TtlBattleAction::StateCommand);
}

void TtlBattleAction::StateCommand() {
    if (m_scene == nullptr || static_cast<unsigned int>(m_attacker.m_pursuit_count) >= kButtonCount) return;
    int finished = 0;
    Drv::Mouse::Input mouse = Drv::Mouse::GetInput(0);
    Singleton<Common::InputMgr>::GetInstancePtr()->GetScanKeys(0);
    Common::InputMgr* manager = Singleton<Common::InputMgr>::GetInstancePtr();
    int pressed80000 = ((manager->IsCurrentKind0() || manager->IsCurrentType4or5()) && sub_1402eef80(BUTTON_80000)) ||
                       (mouse.released & 1) || (manager->IsCurrentKind1() && sub_1402eef80(BUTTON_20000));
    int pressed20000 = sub_1402eef80(BUTTON_20000);
    int pressed10000 = sub_1402eef80(BUTTON_10000);
    int pressed40000 = ((manager->IsCurrentKind0() || manager->IsCurrentType4or5()) && sub_1402eef80(BUTTON_40000)) ||
                       (mouse.released & 2) || (manager->IsCurrentKind1() && sub_1402eef80(BUTTON_10000));
    unsigned int button = s_buttons[m_attacker.m_pursuit_kind][m_attacker.m_pursuit_count];
    unsigned int pressed = sub_1402eeec0()->pressed & 0xf0000;
    int hit = pressed == button;
    int any = pressed || pressed10000 || pressed20000 || pressed40000 || pressed80000;
    if (!hit) {
        switch (button) {
            case BUTTON_10000: hit = pressed10000; break;
            case BUTTON_20000: hit = pressed20000; break;
            case BUTTON_40000: hit = pressed40000; break;
            case BUTTON_80000: hit = pressed80000; break;
        }
    }
    if (any) {
        m_scene->m_command.Judge(m_attacker.m_pursuit_count, hit);
        if (hit) {
            ++m_attacker.m_pursuit_count;
            if (static_cast<unsigned int>(m_attacker.m_pursuit_count) >= kButtonCount) {
                m_attacker.m_pursuit = PURSUIT_DONE;
                finished = 1;
            } else {
                m_scene->m_command.SetCurrent(m_attacker.m_pursuit_count);
            }
        } else {
            m_attacker.m_pursuit = m_attacker.m_pursuit_count > 0 ? PURSUIT_DONE : PURSUIT_FAILED;
            finished = 1;
        }
    }
    int over = m_scene->m_command_timer.IsOver();
    if (!finished) {
        if (!over) return;
        m_scene->m_command.Judge(m_attacker.m_pursuit_count, 0);
        m_attacker.m_pursuit = m_attacker.m_pursuit_count > 0 ? PURSUIT_DONE : PURSUIT_FAILED;
    }
    m_scene->m_command_timer.Stop();
    Next(&TtlBattleAction::StateCommandResult);
}

void TtlBattleAction::StateCommandResult() {
    if (m_scene == nullptr || !m_scene->m_command.IsCurrentJudged()) return;
    m_scene->m_command.Finish();
    Next(&TtlBattleAction::StateCloseCommand);
}

void TtlBattleAction::StateCloseCommand() {
    if (m_scene == nullptr || !m_scene->m_command.IsNotFinishing()) return;
    if (static_cast<unsigned int>(m_attacker.m_pursuit_count) >= kButtonCount) {
        m_scene->m_command.StartCount();
        Next(&TtlBattleAction::StateCommandSuccess);
    } else {
        m_scene->m_command.Hide(0);
        m_scene->m_command_timer.Close(0);
        Next(&TtlBattleAction::StateSendPursuit);
    }
}

void TtlBattleAction::StateCommandSuccess() {
    if (m_scene == nullptr || !m_scene->m_command.IsCountOver()) return;
    m_scene->m_command.Hide(0);
    m_scene->m_command_timer.Close(0);
    Next(&TtlBattleAction::StateSendPursuit);
}

void TtlBattleAction::StateSendPursuit() {
    if (m_scene == nullptr || !m_scene->m_command.IsHidden()) return;
    SendPursuit(m_attacker.m_pursuit, m_attacker.m_pursuit_count);
    if (m_connected) m_scene->m_window.Open(6, 1);
    Next(&TtlBattleAction::StateWaitSent);
}

void TtlBattleAction::StateWaitSent() {
    int received = ReceivePursuit(nullptr, nullptr);
    if (m_connected && !received) return;
    Next(&TtlBattleAction::StatePursuitDecided);
}

void TtlBattleAction::StateOtherPursuit() {
    if (m_scene == nullptr) return;
    SendPursuit(0, 0);
    m_scene->m_window.Open(5, 1);
    Next(&TtlBattleAction::StateWaitOtherPursuit);
}

void TtlBattleAction::StateWaitOtherPursuit() {
    if (m_scene == nullptr) return;
    int kind = PURSUIT_FAILED;
    int count = 0;
    int received = ReceivePursuit(&kind, &count);
    if (m_connected && !received) return;
    m_attacker.m_pursuit = kind;
    m_attacker.m_pursuit_count = count;
    Next(&TtlBattleAction::StatePursuitDecided);
}

void TtlBattleAction::StateBeginPursuit() {
    if (m_attacker.m_mob == nullptr || m_target.m_mob == nullptr) return;
    m_target.m_mob->vf64(0);
    Next(&TtlBattleAction::StatePursuitAttack);
}

void TtlBattleAction::StatePursuitAttack() {
    if (m_attacker.m_mob == nullptr || !Battle::IsFigureActionFinished(m_attacker.m_mob, 0)) return;
    Battle::CameraManager* manager = Singleton<Battle::CameraManager>::GetInstancePtr();
    manager->SetCamera(0, Battle::CameraFixed(0x1e0000));
    manager->SetSubject(m_attacker.m_mob);
    manager->SetLinkedMob(m_target.m_index);
    if (Battle::TtlCamera* camera = Battle::GetTtlCamera(manager)) {
        camera->m_unk838 = 1;
        camera->m_unk83c = m_attacker.m_team != 0;
        camera->m_unk314 = 1;
    }
    if (Battle::Command* command = GetCommand(m_attacker.m_mob)) command->SetControlEnabled(1);
    Battle::GetFighter(m_attacker.m_mob)->SetTarget(m_target.m_mob, 0);
    m_target.m_mob->ResetDamageState();
    m_attacker.m_mob->ChangeState(1);
    SetRate3c(&m_attacker, 0);
    if (const Battle::BattleAIComboFile* file = GetComboFile(m_attacker.m_mob)) {
        m_combo.SetFile(file);
        m_combo.SetSlotId(0, m_attacker.m_index);
        m_combo.Start(GetFirstPursuit(m_attacker.m_pursuit_kind) + Clamp(m_attacker.m_pursuit_count, 1, 5));
    }
    if (IsCharacter(m_target.m_mob, "GKS")) {
        Battle::GetFighter(m_target.m_mob)->SetHp(0.0f);
    }
    Next(&TtlBattleAction::StateWaitPursuitAttack);
}

void TtlBattleAction::StateWaitPursuitAttack() {
    if (m_logic == nullptr || m_scene == nullptr) return;
    if (m_attacker.m_mob == nullptr || m_target.m_mob == nullptr) return;
    m_target.m_hits = Battle::GetFighter(m_target.m_mob)->m_combo_hits;
    if (m_target.m_knocked_out == 1) {
        if (!m_target.m_drained) {
            m_target.m_drained = 1;
            m_target.m_mob->DrainHealth(m_target.m_mob->GetStats().m_value50, 0.0f, 1);
            SetRates(&m_attacker, 1, 9999.0f);
        }
        if (m_target.m_hits > 0) m_combo.Stop();
    }
    if (Battle::IsPlaying(m_combo)) return;
    m_damage_shown = 1;
    m_scene->m_damage.Show(m_target.m_index, m_target.m_damage, 0, 0, 0, 0);
    m_logic->Func91BF70();
    if (Battle::Command* command = GetCommand(m_attacker.m_mob)) command->SetControlEnabled(0);
    Next(&TtlBattleAction::StateWaitPursuitDamage);
}

void TtlBattleAction::StateWaitPursuitDamage() {
    if (m_scene == nullptr || m_scene->m_damage.IsBusy()) return;
    m_damage_shown = 0;
    if (Battle::TtlCamera* camera = Battle::GetTtlCamera(Singleton<Battle::CameraManager>::GetInstancePtr())) {
        camera->m_unk314 = 0;
        camera->m_unk838 = 0;
    }
    if (m_target.m_knocked_out) {
        if (m_logic != nullptr && m_logic->Func9195B0(m_target.m_team)) {
            m_scene->m_announce.Show(2, -1);
        } else {
            m_scene->m_announce.Show(3, m_target.m_team);
        }
        Next(&TtlBattleAction::StateKnockOut);
    } else {
        m_scene->m_fight.Func8873A0();
        StateAttackEnd();
    }
}

void TtlBattleAction::StateFadeToNext() {
    if (!IsSkipping()) {
        if (m_fade == nullptr) return;
        Common::ScrFade::Color color;
        color.rgba = 0xff000000;
        m_fade->SetColor(color);
        m_fade->SetEnable(1);
        m_fade->SetDuration(15.0f);
        m_fade->StartFadeOut();
    } else if (m_skip_fast) {
        Next(&TtlBattleAction::StateResetFighters);
        return;
    } else {
        m_skip = SKIP_POSSIBLE;
        if (m_logic != nullptr) m_logic->SetSkipRequest(0, 0);
        if (Func89E590()) {
            if (TtlTutorial* tutorial = g_141581438) {
                if (!tutorial->Func89B5B0()) tutorial->Func89B650();
            }
        }
    }
    Next(&TtlBattleAction::StateResetFighters);
}

void TtlBattleAction::StateResetFighters() {
    if ((m_fade == nullptr || !m_fade->IsFadeOutFinished()) && m_skip != SKIP_RUN) return;
    SetRates(&m_attacker, 0, 0.0f);
    if (m_attacker.m_mob != nullptr) Battle::GetFighter(m_attacker.m_mob)->ResetForDemo(0);
    if (Battle::Mob* mob = m_target.m_mob) {
        if (m_target.m_knocked_out != 1) ReviveMob(mob);
    }
    if (m_connected) SendReady();
    if (m_connected && m_scene != nullptr) m_scene->m_window.Open(6, 1);
    Next(&TtlBattleAction::StateWaitNext);
}

void TtlBattleAction::StateWaitNext() {
    int ready = ReceiveReady();
    if (m_connected == 1 && !ready) return;
    m_scene->m_window.Close(1);
    StateBegin();
}

static inline void SetFighterTarget(Battle::Mob* mob, Battle::Mob* target, int unk0) {
    Battle::TtlFighter* fighter = Battle::GetFighter(mob);
    if (target == mob) {
        fighter->m_unk2134 = -1;
        fighter->m_target = nullptr;
        fighter->m_unk2028 = -1;
        fighter->m_unk2140 = 0;
        return;
    }
    if (target != nullptr) {
        fighter->m_unk2140 = 1;
        fighter->m_unk2144 = 1;
        fighter->m_unk2134 = 0;
    } else {
        fighter->m_unk2134 = -1;
    }
    fighter->m_target = target;
    fighter->m_unk2028 = unk0;
}

void TtlBattleAction::StateBegin() {
    Setup();
    if (m_last_team != m_attacker.m_team) {
        PlaceTeams(&m_attacker, &m_target);
    } else {
        Side* target = &m_target;
        float distance = 21.5f;
        if (Battle::Mob* mob = m_attacker.m_mob) {
            PlaceFighter(mob, m_attacker.m_team, GetAttackerDistance(mob, target->m_mob, distance), 0, 0.0f, 0.0f);
            SetFighterTarget(mob, target->m_mob, 0);
        }
        if (Battle::Mob* mob = target->m_mob) {
            PlaceFighter(mob, target->m_team, GetTargetDistance(mob, distance), 0, 0.0f, 0.0f);
        }
    }
    if (IsCharacter(m_target.m_mob, "GKS")) {
        m_target_hp = Battle::GetFighter(m_target.m_mob)->GetHp();
        Battle::GetFighter(m_target.m_mob)->SetHp(0.0f);
    }
    if (IsCharacter(m_attacker.m_mob, "JRN")) {
        m_attacker.m_mob->GetFlags58() |= 0x20000;
    }
    Battle::Func8734E0(2, Battle::CameraFixed(0));
    Battle::Func873640(&m_offset);
    Battle::Func873550(m_attacker.m_mob);
    Battle::Func8737F0(m_attacker.m_mob);
    Next(&TtlBattleAction::StateAppear);
}

void TtlBattleAction::StateAppear() {
    if (m_logic == nullptr) return;
    if (!IsSkipping()) {
        if (static_cast<unsigned int>(GetPrevCount()) < 10) return;
        if (m_fade != nullptr) m_fade->StartFadeIn();
    }
    if (m_last_team - m_attacker.m_team) {
        if (m_logic != nullptr && m_system != nullptr) {
            std::deque<int> figures = m_logic->GetFightingFigures(m_attacker.m_team);
            for (__int64 i = 0, count = figures.size(); i < count; ++i) {
                if (Battle::Mob* mob = m_system->GetMob(figures.at(i))) {
                    int action;
                    if (i != 0) {
                        action = m_logic->Func9183F0() == m_attacker.m_team ? 12 : 16;
                    } else if (m_attacker.m_team == 0) {
                        action = m_logic->Func9183F0() == m_attacker.m_team ? 10 : 14;
                    } else {
                        action = m_logic->Func9183F0() == m_attacker.m_team ? 11 : 15;
                    }
                    Battle::PlayFigureAction(mob, action);
                    mob->ChangeState(0);
                }
            }
        }
    } else if (Battle::Mob* mob = m_attacker.m_mob) {
        Battle::PlayFigureAction(mob, m_attacker.m_team == 0 ? 18 : 19);
        mob->ChangeState(0);
    }
    m_last_team = m_attacker.m_team;
    SetVfxCallback(&TtlBattleAction::OnVfxStart, this);
    ApplySkippable(1);
    Next(&TtlBattleAction::StateWaitAppear);
}

void TtlBattleAction::StateWaitAppear() {
    int finished = 0;
    if (m_logic != nullptr && m_system != nullptr) {
        finished = 0;
        std::deque<int> figures = m_logic->GetFightingFigures(m_attacker.m_team);
        for (__int64 i = 0, count = figures.size(); i < count; ++i) {
            if (Battle::Mob* mob = m_system->GetMob(figures.at(i))) {
                if (i != 0) {
                    if (!mob->vf65() && Battle::IsFigureActionFinished(mob, 0)) mob->vf63();
                } else if (Battle::IsFigureActionFinished(mob, 0)) {
                    finished = 1;
                }
            }
        }
    }
    if (finished || m_skip == SKIP_RUN) {
        SetVfxCallback(nullptr, nullptr);
        if (Func89E5E0(7) && !m_logic->Func918710()) {
            Next(&TtlBattleAction::StateWaitOther);
        } else {
            StateBefore();
        }
    }
}

void TtlBattleAction::StateWaitOther() {
    int updates = GetPrevCount();
    if (IsWaitOver(updates, 7)) Next(&TtlBattleAction::StateBefore);
}

void TtlBattleAction::StateBefore() {
    CollectActions(TIMING_BEFORE);
    if (CanPlayAction()) {
        StartAction(&m_attacker, &m_target);
        m_scene->m_guide.Set(4);
        Next(&TtlBattleAction::StateBeforeActions);
    } else {
        StateAttack();
    }
}
void TtlBattleAction::StateBeforeActions() {
    if (UpdateAction(&m_attacker, &m_target, TIMING_BEFORE)) {
        FinishAction(&m_attacker, &m_target);
        if (m_skip == SKIP_RUN) PlayActions(TIMING_BEFORE);
        if (HasAction()) {
            StartAction(&m_attacker, &m_target);
            Next(&TtlBattleAction::StateBeforeActions);
        } else {
            m_scene->m_guide.Clear();
            Next(&TtlBattleAction::StateAttack);
        }
    }
}

void TtlBattleAction::StateAttack() {
    if (m_attacker.m_mob == nullptr) return;
    Battle::CameraManager* manager = Singleton<Battle::CameraManager>::GetInstancePtr();
    manager->SetCamera(0, Battle::CameraFixed(0x3c0000));
    manager->SetSubject(m_attacker.m_mob);
    manager->SetLinkedMob(m_target.m_index);
    m_attacker.m_mob->ChangeState(1);
    SetRate3c(&m_attacker, 0);
    if (const Battle::BattleAIComboFile* file = GetComboFile(m_attacker.m_mob)) {
        m_combo.SetFile(file);
        m_combo.SetSlotId(0, m_attacker.m_index);
        m_combo.Start(m_attacker.m_combo);
    }
    Next(&TtlBattleAction::StateWaitCombo);
}

void TtlBattleAction::StateAfter() {
    if (m_attacker.m_mob == nullptr || m_logic == nullptr || m_scene == nullptr) return;
    m_combo.Stop();
    Battle::Shot::g_14157f960->PostUpdate();
    if (m_logic->Func9196C0(m_attacker.m_team)) CollectActions(TIMING_AFTER);
    m_logic->Func91A7C0();
    switch (m_logic->IsFirstTurn()) {
        case 3:
        case 4:
            if (HasAction()) {
                StartAction(&m_attacker, &m_target);
                m_scene->m_guide.Set(4);
                Next(&TtlBattleAction::StateAfterActions);
            } else {
                StateNext();
            }
            break;
        default:
            StateNext();
            break;
    }
}
void TtlBattleAction::StateAfterActions() {
    if (UpdateAction(&m_attacker, &m_target, TIMING_AFTER)) {
        FinishAction(&m_attacker, &m_target);
        if (m_skip == SKIP_RUN) PlayActions(TIMING_AFTER);
        if (HasAction()) {
            StartAction(&m_attacker, &m_target);
            Next(&TtlBattleAction::StateAfterActions);
        } else {
            m_scene->m_guide.Clear();
            Next(&TtlBattleAction::StateNext);
        }
    }
}

void TtlBattleAction::StateNext() {
    if (m_logic == nullptr || m_scene == nullptr) return;
    switch (m_logic->IsFirstTurn()) {
        case 4:
            Next(&TtlBattleAction::StateWaitAnnounce);
            break;
        case 2:
        case 3:
            Next(&TtlBattleAction::StateFadeToNext);
            break;
        default:
            ApplySkippable(0);
            Next(&TtlBattleAction::StateFightEnd);
            break;
    }
    m_scene->m_fight.Func8874F0(1);
}

void TtlBattleAction::StateFightEnd() {
    SetVfxCallback(nullptr, nullptr);
    CollectActions(TIMING_END);
    if (CanPlayAction()) {
        m_combo.Stop();
        Battle::Shot::g_14157f960->PostUpdate();
        StartAction(&m_attacker, &m_target);
        m_scene->m_guide.Set(4);
        Next(&TtlBattleAction::StateEndActions);
    } else {
        Next(&TtlBattleAction::StateAnnounceEnd);
    }
}
void TtlBattleAction::StateEndActions() {
    if (m_skip == SKIP_FADE) return;
    if (UpdateAction(&m_attacker, &m_target, TIMING_END)) {
        FinishAction(&m_attacker, &m_target);
        if (m_skip == SKIP_RUN) PlayActions(TIMING_END);
        if (HasAction()) {
            StartAction(&m_attacker, &m_target);
            Next(&TtlBattleAction::StateEndActions);
        } else {
            m_scene->m_guide.Clear();
            Next(&TtlBattleAction::StateAnnounceEnd);
        }
    }
}

// Clears the values of the last attack and finds the two fighters of the next.
void TtlBattleAction::Setup() {
    TtlBattleLogic* logic = m_logic;
    if (logic == nullptr) return;
    TtlBattleSystem* system = m_system;
    if (system == nullptr) return;
    m_damage_shown = 0;
    m_shake = 0;
    m_shake_time = -1;
    m_timer = -1;
    Func89F420(0, 0);
    Func89F420(6, 0);
    m_attacker = Side();
    TtlFigure* target = logic->GetFigure(logic->GetTargetMob());
    m_attacker.m_index = logic->GetAttacker();
    m_attacker.m_team = TtlBattleLogic::GetTeamOfMob(m_attacker.m_index);
    m_attacker.m_special = 0;
    if (logic->HasSpecialAttack(m_attacker.m_index) == 1) m_attacker.m_special = 1;
    if (TtlAttackRecord* record = logic->GetAttackRecord(m_attacker.m_index)) {
        int combo;
        switch (record->m_combo) {
            case 'A': combo = 0; break;
            case 'B': combo = 16; break;
            case 'C': combo = 17; break;
            case 'D': combo = 18; break;
            case 'E': combo = 19; break;
            case 'F': combo = 20; break;
            case 'G': combo = 21; break;
            case 'H': combo = 22; break;
            default: combo = 0; break;
        }
        m_attacker.m_combo = combo;
        m_attacker.m_unk24 = record->m_unk15;
        if (m_attacker.m_special == 1) {
            m_attacker.m_hits = record->m_special_hits;
        } else {
            m_attacker.m_hits = record->m_hits;
        }
    }
    for (int i = 0; i < TtlBattleSystem::kMobCount; ++i) {
        TtlFigure* figure = logic->GetFigure(i);
        if (figure->Func90A360()) {
            if (Battle::Mob* mob = system->GetMob(i)) {
                if (m_attacker.m_index == i) {
                    Battle::MobSetFpfValue(mob, 0);
                    Battle::MobSetValue6560(mob, 0);
                    mob->vf64(0);
                    Battle::GetFighter(mob)->m_flags78 |= 4;
                    m_attacker.m_mob = mob;
                    m_attacker.m_pursuit = CanPursue(target, figure);
                    int kind = 0;
                    if (Singleton<TtlSystemLogicRandom>::GetInstancePtr() != nullptr) {
                        kind = Singleton<TtlSystemLogicRandom>::GetInstancePtr()->GetInt() % 3;
                    }
                    m_attacker.m_pursuit_kind = kind;
                    m_attacker.m_pursuit_count = 0;
                } else {
                    mob->vf63();
                }
                Battle::GetFighter(mob)->SetValue6558(1);
                if (figure->Func90A3D0()) {
                    Func89F2B0(figure->GetMob(), 1);
                    if (Battle::TtlMobBody* body = GetTtlBody(mob)) {
                        if (!Battle::Func2900C0(body->GetKind())) {
                            body->vf102(1);
                            body->vf80(0);
                        }
                    }
                } else {
                    Func89F110(mob, mob->GetFpfValue());
                }
            }
        }
    }
    if (Battle::Mob* mob = m_attacker.m_mob) ReviveMob(mob);
    if (Battle::Mob* mob = m_attacker.m_mob) {
        m_attacker.m_rate2c = mob->GetStats().m_factor088;
        m_attacker.m_rate30 = mob->GetStats().m_factor08c;
        m_attacker.m_rate34 = mob->GetStats().m_factor090;
        m_attacker.m_rate38 = mob->GetStats().m_factor094;
        m_attacker.m_rate3c = mob->GetStats().m_factor13c;
        ApplyRates(&m_attacker, 1, 0.0f);
    }
    m_target = Side();
    m_target.m_index = logic->GetTargets().front();
    m_target.m_team = TtlBattleLogic::GetTeamOfMob(m_target.m_index);
    m_target.m_special = 0;
    TtlFigure* figure = logic->GetFigure(m_target.m_index);
    if (figure->Func90A360() && figure->Func90A1F0()) {
        if (Battle::Mob* mob = system->GetMob(m_target.m_index)) {
            Battle::MobSetFpfValue(mob, 0);
            Battle::MobSetValue6560(mob, 0);
            mob->vf64(0);
            Battle::GetFighter(mob)->m_flags78 &= ~4;
            m_target.m_mob = mob;
            ReviveMob(mob);
            if (figure->Func90A3D0()) {
                Func89F2B0(figure->GetMob(), 1);
                if (Battle::TtlMobBody* body = GetTtlBody(mob)) {
                    if (!Battle::Func2900C0(body->GetKind())) {
                        body->vf102(1);
                        body->vf80(0);
                    }
                }
            } else {
                Func89F110(mob, mob->GetFpfValue());
            }
        }
    }
    if (m_attacker.m_mob != nullptr && m_target.m_mob != nullptr) {
        PlaceFighter(m_attacker.m_mob, m_attacker.m_team,
                     GetAttackerDistance(m_attacker.m_mob, m_target.m_mob, 13.0f), 0, 0.0f, 0.0f);
        PlaceFighter(m_target.m_mob, m_target.m_team, GetTargetDistance(m_target.m_mob, 13.0f), 0, 0.0f, 0.0f);
        Battle::GetFighter(m_attacker.m_mob)->SetTarget(m_target.m_mob, 0);
    }
    {
        std::deque<int> figures = m_logic->GetFightingFigures(m_attacker.m_team);
        for (__int64 i = 0, count = figures.size(); i < count; ++i) {
            if (Battle::Mob* mob = m_system->GetMob(figures.at(i))) {
                mob->SetControlKind(1);
                if (Battle::TtlLocker* locker = Battle::GetFighter(mob)->m_unk11a0) locker->Func070070(0x7e);
            }
        }
        for (int index : m_logic->GetTargets()) {
            if (Battle::Mob* mob = m_system->GetMob(index)) {
                mob->SetControlKind(1);
                if (Battle::TtlLocker* locker = Battle::GetFighter(mob)->m_unk11a0) locker->Func070070(0x7e);
            }
        }
    }
    if (m_skip != SKIP_RUN && m_scene != nullptr && m_logic != nullptr) {
        Battle::TtlHudFight::Param param;
        param.m_attacker = m_attacker.m_index;
        for (int index : m_logic->GetTargets()) param.m_targets.push_back(index);
        m_scene->m_fight.Show(param);
    }
}

void TtlBattleAction::PlaceTeams(Side* attacker, Side* target) {
    if (m_logic == nullptr || m_system == nullptr) return;
    std::deque<int> figures = m_logic->GetFightingFigures(attacker->m_team);
    for (__int64 i = 0, count = figures.size(); i < count; ++i) {
        if (Battle::Mob* mob = m_system->GetMob(figures.at(i))) {
            PlaceFighter(mob, attacker->m_team, GetAttackerDistance(mob, target->m_mob, 41.5f), static_cast<int>(i),
                         0.0f, 0.0f);
            if (i != 0) {
                mob->vf64(0);
                Battle::MobSetFpfValue(mob, 0);
                Battle::MobSetValue6560(mob, 0);
                ReviveMob(mob);
            } else {
                Battle::GetFighter(mob)->SetTarget(target->m_mob, 0);
            }
        }
    }
    if (Battle::Mob* mob = target->m_mob) {
        PlaceFighter(mob, target->m_team, GetTargetDistance(mob, 41.5f), 0, 0.0f, 0.0f);
    }
}

// row: 0 for the fighter, 1 and 2 for the figures beside it.
void TtlBattleAction::PlaceFighter(Battle::Mob* mob, int team, float distance, unsigned int row, float x, float y) {
    if (mob == nullptr) return;
    row = (std::min)(2u, row);
    if (m_skip == SKIP_RUN) return;
    __declspec(align(16)) const float offsets[][4] = {
        {0.0f, 0.0f, 0.0f, 1.0f},
        {0.0f, 0.0f, -1.3f, 1.0f},
        {0.0f, 0.0f, 1.3f, 1.0f},
    };
    float side;
    float yaw;
    if (team == 0) {
        side = -0.5f;
        yaw = -1.5707964f;
    } else {
        side = 0.5f;
        yaw = 1.5707964f;
    }
    Eva::EmVector position = *reinterpret_cast<const Eva::EmVector*>(offsets[row]);
    distance *= side;
    position.y = y + m_offset.y;
    position.z += m_offset.z;
    position.x = distance + (x + m_offset.x);
    Battle::GetFighter(mob)->ResetForDemo(1);
    mob->SetPos(&position, 0);
    Battle::MobStateUtil::SetYaw(mob, yaw);
}

// Places the fighters for the camera of a pursuit; some characters and stages
// need more room.
void TtlBattleAction::PlaceForPursuit(Side* attacker, Side* target) {
    if (attacker->m_mob == nullptr || target->m_mob == nullptr) return;
    int attacker_id = attacker->m_mob->GetStats().m_model0c;
    int target_id = target->m_mob->GetStats().m_model0c;
    float distance = 17.0f;
    float x = 0.0f;
    float y = 0.0f;
    if (attacker_id == Battle::CharCodeToId("BUU")) {
        distance = 15.0f;
    } else if (attacker_id == Battle::CharCodeToId("APL")) {
        if (target_id == Battle::CharCodeToId("CAB")) {
            distance = 15.0f;
        } else {
            distance = 15.5f;
        }
    } else if (attacker_id == Battle::CharCodeToId("NI0")) {
        distance = 13.5f;
    } else if (attacker_id == Battle::CharCodeToId("HIT")) {
        distance = 15.5f;
    } else if (attacker_id == Battle::CharCodeToId("HIK")) {
        distance = 15.5f;
    } else if (attacker_id == Battle::CharCodeToId("R17")) {
        int stage = m_system->m_stage;
        if (stage == 0x18 && m_attacker.m_pursuit_kind == 2) y = -5.0f;
        if (m_attacker.m_pursuit_kind == 0) {
            struct Entry {
                const char* m_code;
                float m_distance;
                float m_y;
                float m_stage_y;
            };
            const Entry entries[] = {
                {"DDR", 0.0f, 10.0f, 4.0f},  {"JRN", 0.0f, 10.0f, 5.0f},  {"COL", 0.0f, 10.0f, 4.5f},
                {"VDL", 0.0f, 11.0f, 4.0f},  {"G18", -2.0f, 15.0f, 6.0f}, {"JES", -2.0f, 15.0f, 5.0f},
            };
            const Entry* entry = std::find_if(std::begin(entries), std::end(entries), [=](const Entry& e) {
                return target_id == Battle::CharCodeToId(e.m_code);
            });
            if (entry != std::end(entries)) {
                distance += entry->m_distance;
                y += entry->m_y;
                float base_distance = distance;
                float base_y = y;
                switch (stage) {
                    case 3: case 8: case 11: case 13: case 14: case 17: case 18: case 21: case 22: case 38: case 39:
                        y += 5.0f;
                        break;
                    case 6: case 16: case 25: case 51:
                        break;
                    case 19:
                        distance += -3.0f;
                        y += 1.0f;
                        if (std::strcmp(entry->m_code, "DDR") == 0) {
                            distance = base_distance - 2.5f;
                            y = base_y + 25.0f;
                        }
                        break;
                    case 24:
                        y += entry->m_stage_y;
                        break;
                    default:
                        for (int i = 0; i < GetStageCount(); ++i) {
                            if (Func89E4B0(i) == stage) break;
                        }
                        y += 2.5f;
                        break;
                }
            }
        }
    } else if (attacker_id == Battle::CharCodeToId("GHL")) {
        int stage = m_system->m_stage;
        if (stage == 0x15) {
            if (m_attacker.m_pursuit_kind == 2) y = 2.0f;
        } else if (stage == 6 || stage == 0x18) {
            if (m_attacker.m_pursuit_kind == 2) y = 10.0f;
        }
    } else if (attacker_id == Battle::CharCodeToId("FIG")) {
        if (m_system->m_stage == 0x18 && m_attacker.m_pursuit_kind == 2) y = 6.5f;
    } else if (attacker_id == Battle::CharCodeToId("VTO")) {
        if (m_system->m_stage == 3 && m_attacker.m_pursuit_kind == 1) y = 10.0f;
    } else if (attacker_id == Battle::CharCodeToId("TLS")) {
        if (m_system->m_stage == 6 && m_attacker.m_pursuit_kind == 2) y = 7.0f;
    } else if (attacker_id == Battle::CharCodeToId("GG1")) {
        if (m_system->m_stage == 0x18 && m_attacker.m_pursuit_kind == 1) {
            if (target_id == Battle::CharCodeToId("STN") || target_id == Battle::CharCodeToId("STD") ||
                target_id == Battle::CharCodeToId("BJK")) {
                x = -22.0f;
                y = 10.0f;
            }
        }
    }
    if (Battle::g_14157f0b0->IsConnected() && attacker_id == Battle::CharCodeToId("BUU")) distance += 4.0f;
    x *= attacker->m_team == 0 ? 1.0f : -1.0f;
    PlaceFighter(attacker->m_mob, attacker->m_team, distance, 0, x, y);
    PlaceFighter(target->m_mob, target->m_team, distance, 0, x, y);
    Battle::GetFighter(attacker->m_mob)->SetTarget(target->m_mob, 0);
}

// Suppresses one effect of the attacking figures, except for the character STN.
void TtlBattleAction::OnVfxStart(MobVfxParam* param, int type, int id, int* flags, int value, int override_id,
                                 void* context) {
    if (context == nullptr) return;
    TtlBattleAction* action = static_cast<TtlBattleAction*>(context);
    int effect = param->m_effectId00;
    if (param->m_owner08 == nullptr) return;
    switch (effect) {
        case 0x19:
        case 0x1a:
            if (type == 0 && id == 1) {
                TtlBattleSystem* system = g_1415681c0;
                TtlBattleLogic* logic = g_141581440;
                std::deque<int> figures = logic->GetFightingFigures(action->m_attacker.m_team);
                for (__int64 i = 0, count = figures.size(); i < count; ++i) {
                    int index = figures.at(i);
                    logic->GetFigure(index);
                    if (Battle::Mob* mob = system->GetMob(index)) {
                        const char* code = GetCharacterCode(mob->GetStats().m_character04);
                        if (mob->GetVfxOwner() == param->m_owner08 && std::strcmp(code, "STN") != 0) *flags |= 1;
                    }
                }
            }
            break;
    }
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
