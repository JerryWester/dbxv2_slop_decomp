#include "Game/Event/TtlBattleIntroduction.h"
#include <math.h>
#include "Game/Battle/CameraManager.h"
#include "Game/Battle/CameraMotion.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"
#include "Game/Battle/MobVfxParam.h"
#include "Game/Common/CharaAnimation.h"
#include "Game/Common/ScrFade.h"
#include "Game/Common/System/ResetManager.h"
#include "Game/Common/TtlSoundUtil.h"
#include "Game/Pe/Manager.h"
#include "Game/Vfx/TtlVfxUtil.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

int CharCodeToId(const char* code);  // 0x140290000

// Private functions of Mob.
void MobResetForStart(Mob* mob, int inAir);  // 0x1400d5c90
void MobStartForm(Mob* mob, int partSet, int showAura, int kind, int arg5, int arg6, int voiceFromSkill,
                  float seconds);            // 0x1400ca320

}  // namespace Battle

namespace Vfx {

extern TtlVfxUtil* g_14158f3a8;

}  // namespace Vfx

namespace Event {

struct TtlSelection {
    void* Func1074D0();  // folded: 0x1401074d0
};
extern TtlSelection* g_1415828c0;

struct TtlBattleSettings {
    void Func92D00(const void* unk0);  // 0x140092d00
};
extern TtlBattleSettings* g_14157f2b8;

void Func89B1C0();                                       // 0x14089b1c0
void Func89B240();                                       // 0x14089b240
Eva::EmVector Func89DCE0(int place, int unk1);           // 0x14089dce0
void Func89EF70(int mob, int place, int unk2, int unk3);  // 0x14089ef70
void Func89FC70(TtlFigure* figure);                      // 0x14089fc70
void Func8A4840(int unk0, int unk1, int unk2);           // 0x1408a4840

namespace {

const float kHalfPi = 1.5707964f;

// The first figures of the two teams.
enum { MOB_FIRST = 0, MOB_SECOND = 6 };

// The callback of the action of a fighter (MobAction +0x3b0).
struct ActionCallback {
    typedef void (*Function)(float, int, int, int, int, void*);

    Function m_function;
    void* m_context;
};

}  // namespace

static inline Battle::MobAction* GetAction(Battle::Mob* mob) {
    return reinterpret_cast<Battle::MobAction*>(&mob->GetSub11d0());
}

static inline void SetActionCallback(Battle::Mob* mob, ActionCallback callback) {
    *reinterpret_cast<ActionCallback*>(&GetAction(mob)->m_unk3b0) = callback;
}

static inline int IsModel(Battle::Mob* mob, const char* code) {
    int model = mob->GetStats().m_model0c;
    return model == Battle::CharCodeToId(code);
}

static inline void SetRotationY(Eva::EmMatrix* m, float angle) {
    const float s = sinf(angle);
    const float c = cosf(angle);
    const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
    m->Row(0) = identity.Row(0);
    m->Row(1) = identity.Row(1);
    m->Row(2) = identity.Row(2);
    m->Row(3) = identity.Row(3);
    m->m[0][0] = c;
    m->m[0][2] = -s;
    m->m[2][0] = s;
    m->m[2][2] = c;
}

IPhase* TtlBattleIntroduction::Create(int mode) {
    return XG_NEW TtlBattleIntroduction();
}

inline TtlBattleIntroduction::TtlBattleIntroduction()
    : m_finished(0), m_voices(), m_skipped(0), m_step(STEP_NONE), m_loading(0) {
    for (int& posing : m_posing) posing = 0;
    for (int& voice : m_voices) voice = -1;
}

void TtlBattleIntroduction::Start() {
    TtlBattleLogic* logic = g_141581440;
    g_14157f2b8->Func92D00(g_1415828c0->Func1074D0());
    Func89F810(1);
    if (Vfx::TtlVfxUtil* vfx = Vfx::g_14158f3a8) {
        vfx->Stop(1, 1);
        vfx->Stop(7, 1);
    }
    TtlBattleSystem* system = g_1415681c0;
    for (int i = 0; i < TtlBattleSystem::kMobCount; ++i) {
        TtlFigure* figure = logic->GetFigure(i);
        if (figure->Func90A360()) {
            if (Battle::Mob* mob = system->GetMob(i)) {
                if (i >= 6 && i <= 11) {
                    mob->vf63();
                    Vfx::g_14158f3a8->SetVisible(figure->GetVfx() + 1, 0);
                } else if (i == 0) {
                    mob->vf63();
                    GetAction(mob)->SetUnk3A8(1);
                }
                Battle::MobFunc0D9280(mob, 1);
            }
        }
    }
    if (Battle::CameraManager* manager = Singleton<Battle::CameraManager>::GetInstancePtr()) {
        if (system->GetMob(MOB_FIRST) != nullptr) {
            manager->SetCamera(0, Battle::CameraFixed(0));
            manager->Reset();
            manager->SetSubject(nullptr);
            manager->Snap();
        }
    }
    int teams[] = {0, 1};
    if (!g_141581440->GetTeam(0)->IsFirst()) {
        teams[0] = 1;
        teams[1] = 0;
    }
    for (int i = 0; i < sizeof(teams) / sizeof(teams[0]); ++i) {
        static const int s_voices[] = {82, 83, 85};
        static const int s_created_voices[] = {64, 65, 66};
        int team = teams[i];
        int character = g_141581440->GetFigure(team == 0 ? 0 : 6)->GetRecord()->m_character;
        int created = Battle::Func2900C0(character);
        unsigned char index = Singleton<TtlSystemLogicRandom>::GetInstancePtr()->GetInt() %
                              (sizeof(s_voices) / sizeof(s_voices[0]));
        m_voices[team] = created ? s_voices[index] : s_created_voices[index];
    }
    Func8A2B10(1.0f, 0.8f, 1.0f);
    Common::System::ResetManager::GetInstance()->SetPermission(0);
    SetState(&TtlBattleIntroduction::StateSetup);
}

void TtlBattleIntroduction::Update() {
    TtlBattleSystem* system = g_1415681c0;
    for (int i = 0; i < kTeamCount; ++i) {
        int index = TtlBattleLogic::GetMobIndex(i);
        if (m_posing[i] == 1) {
            if (Battle::Mob* mob = system->GetMob(index)) {
                if (Battle::IsFigureActionFinished(mob, 0)) {
                    mob->SetAirborneOrGrounded(0);
                    Func89F560(index);
                    m_posing[i] = 0;
                }
            }
        }
    }
    if (!m_skipped && m_step != STEP_NONE && m_step != STEP_LEAVE && IsSkipRequested(0)) {
        m_skipped = 1;
        Menu::sub_1408a4a70(2);
        ShowActions(0, 1);
        {
            Common::ScrFade* fade = Singleton<Common::ScrFade>::GetInstancePtr();
            fade->SetEnable(1);
            Common::ScrFade::Color color;
            color.rgba = 0xffffffff;
            fade->SetColor(color);
            fade->SetDuration(10.0f);
            fade->StartFadeOut();
        }
        if (!m_loading) {
            if (TtlBattleScene* scene = g_1415681c0->m_scene) {
                scene->Func1B9170();
                scene->Func1B8FC0();
                scene->m_image.Func880180();
                m_loading = 1;
            }
        }
        if (m_step <= STEP_FIRST_TEAM) SetState(&TtlBattleIntroduction::StateLeave);
    }
    Single::Update();
}

void TtlBattleIntroduction::Finish() {
    VfxCallbackEntry callback = {nullptr, nullptr};
    GetVfxCallback() = callback;
    if (Battle::CameraManager* manager = Singleton<Battle::CameraManager>::GetInstancePtr()) {
        if (Battle::CameraMotion* camera = static_cast<Battle::CameraMotion*>(manager->GetSlot(2))) {
            camera->SetCenter(nullptr);
            camera->SetMatrix(nullptr);
        }
    }
    TtlBattleSystem* system = g_1415681c0;
    TtlBattleLogic* logic = g_141581440;
    for (int i = 0; i < TtlBattleSystem::kMobCount; ++i) {
        if (Battle::Mob* mob = system->GetMob(i)) {
            mob->vf64(0);
            Battle::MobSetFpfValue(mob, 0);
            Battle::MobSetValue6560(mob, 0);
            mob->ChangeState(13);
            Battle::MobFunc0D9280(mob, 0);
            Func89F110(mob, mob->GetFpfValue());
        }
        TtlFigure* figure = logic->GetFigure(i);
        if (figure->Func90A360()) Vfx::g_14158f3a8->SetVisible(figure->GetVfx() + 1, 1);
    }
    ShowActions(0, 1);
}

void TtlBattleIntroduction::StateSetup() {
    TtlBattleSystem* system = g_1415681c0;
    TtlBattleLogic* logic = g_141581440;
    for (int i = 0; i < TtlBattleSystem::kMobCount; ++i) {
        TtlFigure* figure = logic->GetFigure(i);
        if (figure->Func90A360()) {
            if (Battle::Mob* mob = system->GetMob(i)) {
                if (figure->Func90A410()) {
                    Battle::MobSetFpfValue(mob, 0);
                    mob->SetFlag78(1, 0);
                    mob->ChangeState(13);
                    mob->PlayAction(0);
                    if ((mob->GetStats().m_flags00 & 0x10) || mob->GetVfxOwner()->m_obj20->m_value0c >= 0) {
                        mob->GetVfxOwner()->m_obj20->Func102950();
                        mob->GetVfxOwner()->m_obj20->Func102810();
                    }
                }
            }
        }
    }
    m_skipped = 0;
    SetState(&TtlBattleIntroduction::StateResetMobs);
}

void TtlBattleIntroduction::StateResetMobs() {
    if (static_cast<unsigned int>(GetPrevCount()) < 30) return;
    TtlBattleSystem* system = g_1415681c0;
    TtlBattleLogic* logic = g_141581440;
    for (int i = 0; i < TtlBattleSystem::kMobCount; ++i) {
        TtlFigure* figure = logic->GetFigure(i);
        if (figure->Func90A360()) {
            if (Battle::Mob* mob = system->GetMob(i)) {
                Battle::MobResetForStart(mob, 1);
                if (figure->Func90A3D0()) {
                    PlaceMob(figure->GetMob(), figure->GetPlace(), 1, &Eva::EmMathConst::vZero, 1);
                } else {
                    Func89EF70(figure->GetMob(), figure->GetPlace(), 1, 1);
                }
            }
        }
    }
    g_1415681c0->m_flags |= 0x200;
    SetState(&TtlBattleIntroduction::StateHoldMobs);
}

void TtlBattleIntroduction::StateHoldMobs() {
    if (static_cast<unsigned int>(GetPrevCount()) < 90) return;
    TtlBattleSystem* system = g_1415681c0;
    TtlBattleLogic* logic = g_141581440;
    for (int i = 0; i < TtlBattleSystem::kMobCount; ++i) {
        TtlFigure* figure = logic->GetFigure(i);
        if (figure->Func90A360()) {
            if (Battle::Mob* mob = system->GetMob(i)) {
                if (figure->Func90A410()) {
                    Battle::MobSetFpfValue(mob, 1);
                    if (mob->GetFpfValue()) {
                        mob->SetFlag78(1, 1);
                        mob->PlayAction(0);
                        mob->ChangeState(1);
                        Battle::TtlMobBody* body = reinterpret_cast<Battle::TtlMobBody*>(mob->GetBody());
                        if (Common::CharaAnimation* animation = body->GetAnimation(-1)) animation->m_blend7c = 0.0f;
                        Singleton<Vfx::Manager>::GetInstancePtr()->Func963930(mob->GetVfxOwner(), 5, -1);
                        Singleton<Pe::Manager>::GetInstancePtr()->Stop(mob->GetVfxOwner());
                        mob->GetVfxOwner()->m_obj20->Func102800();
                    }
                    Func89F110(mob, mob->GetFpfValue());
                }
            }
        }
    }
    SetState(&TtlBattleIntroduction::StatePlaceMobs);
}

void TtlBattleIntroduction::StatePlaceMobs() {
    TtlBattleSystem* system = g_1415681c0;
    TtlBattleLogic* logic = g_141581440;
    for (int i = 0; i < TtlBattleSystem::kMobCount; ++i) {
        TtlFigure* figure = logic->GetFigure(i);
        if (figure->Func90A360()) {
            if (Battle::Mob* mob = system->GetMob(i)) {
                if (figure->Func90A3D0()) {
                    PlaceMob(figure->GetMob(), figure->GetPlace(), 1, &Eva::EmMathConst::vZero, 1);
                } else {
                    Func89EF70(figure->GetMob(), figure->GetPlace(), 1, 1);
                }
                mob->vf63();
            }
            Vfx::g_14158f3a8->SetVisible(figure->GetVfx() + 1, 0);
        }
    }
    g_1415681c0->m_flags |= TtlBattleSystem::FLAG_LOADED | TtlBattleSystem::FLAG_CONNECTED;
    SetState(&TtlBattleIntroduction::StateOpen);
}

void TtlBattleIntroduction::StateOpen() {
    TtlBattleSystem* system = g_1415681c0;
    if (TtlBattleScene* scene = system->m_scene) {
        Battle::TtlBtlHudLoadVs* load = &scene->m_load;
        if (!load->IsReady()) return;
        load->Finish();
        Common::ScrFade* fade = Singleton<Common::ScrFade>::GetInstancePtr();
        fade->SetDuration(10.0f);
        fade->StartFadeIn();
        system->Func1580E0(0);
        Common::System::ResetManager::GetInstance()->SetPermission(1);
    }
    if (Battle::CameraManager* manager = Singleton<Battle::CameraManager>::GetInstancePtr()) {
        if (Battle::Mob* mob = system->GetMob(MOB_FIRST)) {
            manager->SetCamera(2, Battle::CameraFixed(0));
            manager->Reset();
            manager->SetSubject(mob);
            if (Battle::CameraMotion* camera = static_cast<Battle::CameraMotion*>(manager->GetSlot(2))) {
                Eva::EmVector center;
                center = GetPlacePosition(0);
                camera->SetCenter(&center);
            }
            Battle::PlayFigureAction(mob, 0);
            mob->ChangeState(0);
            Battle::MobSetValue6560(mob, 1);
        }
    }
    {
        // The first figures start in the form that was picked for them.
        TtlBattleSystem* current = g_1415681c0;
        TtlBattleLogic* logic = g_141581440;
        int mobs[] = {MOB_FIRST, MOB_SECOND};
        for (int i = 0; i < sizeof(mobs) / sizeof(mobs[0]); ++i) {
            TtlFigure* figure = logic->GetFigure(mobs[i]);
            int character = figure->GetCharacter();
            int form = figure->GetStartForm();
            if (!Battle::Func2900C0(character) && form != -1) {
                int part_set = -1;
                switch (form) {
                    case 0:
                        part_set = 100;
                        break;
                    case 1:
                        part_set = 101;
                        break;
                    case 2:
                        part_set = 102;
                        break;
                    case 3:
                        part_set = 102;
                        break;
                    case 17:
                        part_set = 100;
                        break;
                    case 18:
                        part_set = 101;
                        break;
                }
                Battle::Mob* mob = current->GetMob(figure->GetMob());
                mob->SetKind22ec(form);
                Battle::MobStartForm(mob, part_set, 0, -1, 0, 0, 0, 0.0f);
            }
        }
    }
    Func8A4840(1, 0, 0);
    Func89B240();
    Func89B1C0();
    m_skipped = 0;
    m_step = STEP_OPEN;
    ShowActions(1, 1);
    SetState(&TtlBattleIntroduction::StateWaitOpen);
}

void TtlBattleIntroduction::StateWaitOpen() {
    if (Battle::Mob* mob = g_1415681c0->GetMob(MOB_FIRST)) {
        if (Battle::IsFigureActionFinished(mob, 0) || m_skipped) ShowFirstTeam();
    }
}

void TtlBattleIntroduction::ShowFirstTeam() {
    TtlBattleSystem* system = g_1415681c0;
    if (!m_loading) {
        if (TtlBattleScene* scene = system->m_scene) {
            scene->Func1B9170();
            scene->Func1B8FC0();
            scene->m_image.Func880180();
            m_loading = 1;
        }
    }
    for (int i = 1; i <= 5; ++i) {
        TtlFigure* figure = g_141581440->GetFigure(i);
        if (figure->Func90A360()) Vfx::g_14158f3a8->SetVisible(figure->GetVfx() + 1, 1);
        if (Battle::Mob* mob = system->GetMob(i)) {
            Battle::MobSetValue6560(mob, 1);
            mob->vf64(0);
            Battle::PlayFigureAction(mob, 3);
            mob->ChangeState(0);
            Battle::MobSetValue6560(mob, 1);
            if (i == 1) {
                ActionCallback callback = {&TtlBattleIntroduction::OnTeamSound, this};
                SetActionCallback(mob, callback);
            }
        }
    }
    {
        VfxCallbackEntry callback = {&TtlBattleIntroduction::VfxCallback, this};
        GetVfxCallback() = callback;
    }
    Battle::CameraManager* manager = Singleton<Battle::CameraManager>::GetInstancePtr();
    if (Battle::Mob* first = system->GetMob(MOB_FIRST)) {
        if (Battle::Mob* second = system->GetMob(MOB_SECOND)) {
            first->vf64(0);
            Battle::PlayFigureAction(first, 4);
            first->ChangeState(0);
            Battle::MobSetValue6560(first, 1);
            m_posing[0] = 1;
            second->vf64(0);
            Battle::PlayFigureAction(second, 1);
            second->ChangeState(0);
            Battle::MobSetValue6560(second, 1);
            if (IsModel(second, "JRN") ||
                IsModel(second, "TPO") ||
                IsModel(second, "CO2") ||
                IsModel(second, "BUU") ||
                IsModel(second, "JNB") ||
                IsModel(second, "R17") ||
                IsModel(second, "GKS")) {
                TtlFigure* figure = g_141581440->GetFigure(MOB_SECOND);
                if (figure->Func90A360()) {
                    PlaceMob(figure->GetMob(), figure->GetPlace(), 1, &Eva::EmMathConst::vZero, 1);
                }
                second->SetFlag78(1, 1);
            }
            ActionCallback callback = {&TtlBattleIntroduction::OnVoice, this};
            SetActionCallback(second, callback);
            manager->SetCamera(2, Battle::CameraFixed(0));
            manager->Reset();
            manager->SetSubject(second);
            if (Battle::CameraMotion* camera = static_cast<Battle::CameraMotion*>(manager->GetSlot(2))) {
                Eva::EmVector center;
                center = GetPlacePosition(0);
                camera->SetCenter(&center);
                Eva::EmMatrix matrix;
                SetRotationY(&matrix, -kHalfPi);
                camera->SetMatrix(&matrix);
            }
        }
    }
    m_step = STEP_FIRST_TEAM;
    SetState(&TtlBattleIntroduction::StateFirstTeam);
}

void TtlBattleIntroduction::StateFirstTeam() {
    if (static_cast<unsigned int>(GetPrevCount()) < 116 && !m_skipped) return;
    if (!m_skipped) {
        if (TtlBattleScene* scene = g_1415681c0->m_scene) scene->m_team_decision.Show(1);
    }
    for (int i = 1; i <= 5; ++i) {
        TtlFigure* figure = g_141581440->GetFigure(i);
        if (figure->Func90A360()) Func89FC70(figure);
    }
    SetState(&TtlBattleIntroduction::StateFirstTeamEnd);
}

void TtlBattleIntroduction::StateFirstTeamEnd() {
    TtlBattleSystem* system = g_1415681c0;
    if (Battle::Mob* mob = system->GetMob(MOB_SECOND)) {
        if (Battle::IsFigureActionFinished(mob, 0) || m_skipped) {
            ActionCallback callback = {nullptr, nullptr};
            SetActionCallback(mob, callback);
            if (Battle::Mob* other = system->GetMob(1)) {
                ActionCallback none = {nullptr, nullptr};
                SetActionCallback(other, none);
            }
            if (TtlBattleScene* scene = g_1415681c0->m_scene) scene->m_team_decision.Close();
            ShowSecondTeam();
        }
    }
}

void TtlBattleIntroduction::ShowSecondTeam() {
    TtlBattleSystem* system = g_1415681c0;
    for (int i = 7; i <= 11; ++i) {
        TtlFigure* figure = g_141581440->GetFigure(i);
        if (figure->Func90A360()) Vfx::g_14158f3a8->SetVisible(figure->GetVfx() + 1, 1);
        if (Battle::Mob* mob = system->GetMob(i)) {
            Battle::MobSetValue6560(mob, 1);
            mob->vf64(0);
            Battle::PlayFigureAction(mob, 3);
            mob->ChangeState(0);
            Battle::MobSetValue6560(mob, 1);
            if (i == 7) {
                ActionCallback callback = {&TtlBattleIntroduction::OnTeamSound, this};
                SetActionCallback(mob, callback);
            }
        }
    }
    Battle::CameraManager* manager = Singleton<Battle::CameraManager>::GetInstancePtr();
    if (Battle::Mob* first = system->GetMob(MOB_FIRST)) {
        if (Battle::Mob* second = system->GetMob(MOB_SECOND)) {
            second->vf64(0);
            Battle::PlayFigureAction(second, 4);
            second->ChangeState(0);
            Battle::MobSetValue6560(second, 1);
            second->SetFlag78(1, 1);
            m_posing[1] = 1;
            first->vf64(0);
            Battle::PlayFigureAction(first, 2);
            first->ChangeState(0);
            Battle::MobSetValue6560(first, 1);
            ActionCallback callback = {&TtlBattleIntroduction::OnVoice, this};
            SetActionCallback(first, callback);
            manager->SetCamera(2, Battle::CameraFixed(0));
            manager->Reset();
            manager->SetSubject(first);
            if (Battle::CameraMotion* camera = static_cast<Battle::CameraMotion*>(manager->GetSlot(2))) {
                Eva::EmVector center;
                center = GetPlacePosition(12);
                camera->SetCenter(&center);
                Eva::EmMatrix matrix;
                SetRotationY(&matrix, kHalfPi);
                camera->SetMatrix(&matrix);
            }
        }
    }
    m_step = STEP_SECOND_TEAM;
    SetState(&TtlBattleIntroduction::StateSecondTeam);
}

void TtlBattleIntroduction::StateSecondTeam() {
    if (static_cast<unsigned int>(GetPrevCount()) < 116 && !m_skipped) return;
    if (!m_skipped) {
        if (TtlBattleScene* scene = g_1415681c0->m_scene) scene->m_team_decision.Show(0);
    }
    for (int i = 7; i <= 11; ++i) {
        TtlFigure* figure = g_141581440->GetFigure(i);
        if (figure->Func90A360()) {
            int vfx = figure->GetVfx();
            Func89FC70(figure);
            Vfx::g_14158f3a8->SetVisible(vfx + 1, 1);
        }
    }
    SetState(&TtlBattleIntroduction::StateSecondTeamEnd);
}

void TtlBattleIntroduction::StateSecondTeamEnd() {
    TtlBattleSystem* system = g_1415681c0;
    if (Battle::Mob* mob = system->GetMob(MOB_FIRST)) {
        if (Battle::IsFigureActionFinished(mob, 10) || m_skipped) {
            ActionCallback callback = {nullptr, nullptr};
            SetActionCallback(mob, callback);
            if (Battle::Mob* other = system->GetMob(7)) {
                ActionCallback none = {nullptr, nullptr};
                SetActionCallback(other, none);
            }
            if (!m_skipped) {
                Common::ScrFade* fade = Singleton<Common::ScrFade>::GetInstancePtr();
                fade->SetEnable(1);
                Common::ScrFade::Color color;
                color.rgba = 0xffffffff;
                fade->SetColor(color);
                fade->SetDuration(10.0f);
                fade->StartFadeOut();
            }
            m_step = STEP_LEAVE;
            SetState(&TtlBattleIntroduction::StateLeave);
        }
    }
}

void TtlBattleIntroduction::StateLeave() {
    if (!Singleton<Common::ScrFade>::GetInstancePtr()->IsFadeOutFinished()) return;
    if (TtlBattleScene* scene = g_1415681c0->m_scene) scene->m_team_decision.Close();
    if (m_skipped) {
        if (Battle::CameraMotion* camera = static_cast<Battle::CameraMotion*>(
                Singleton<Battle::CameraManager>::GetInstancePtr()->GetSlot(2))) {
            Eva::EmVector center;
            center = GetPlacePosition(12);
            camera->SetCenter(&center);
            Eva::EmMatrix matrix;
            SetRotationY(&matrix, -kHalfPi);
            camera->SetMatrix(&matrix);
        }
    }
    SetState(&TtlBattleIntroduction::StateLoad);
}

void TtlBattleIntroduction::StateLoad() {
    if (TtlBattleScene* scene = g_1415681c0->m_scene) {
        if (!scene->Func1B8FB0()) return;
        scene->Func1B8FE0();
        if (!scene->m_image.IsLoaded()) return;
        scene->m_image.Func880290();
        if (!scene->m_team_decision.Func891160()) return;
    }
    m_finished = 1;
}

void TtlBattleIntroduction::OnTeamSound(float unk0, int unk1, int unk2, int unk3, int unk4, void* context) {
    if (context != nullptr) Menu::sub_1408a4a70(0x2c);
}

void TtlBattleIntroduction::OnVoice(float unk0, int unk1, int unk2, int unk3, int unk4, void* context) {
    if (context == nullptr) return;
    TtlBattleIntroduction* phase = static_cast<TtlBattleIntroduction*>(context);
    int index;
    int cue;
    if (unk0 == 0.0f) {
        cue = phase->m_voices[0];
        index = 0;
    } else {
        cue = phase->m_voices[1];
        index = 6;
    }
    if (cue >= 0) Common::PlayIndexedSoundCue(index, cue);
}

// Moves effect 0x36 of a figure to the place where the figure stands.
void TtlBattleIntroduction::VfxCallback(MobVfxParam* param, int type, int id, int* flags, int value, int override_id,
                                        void* context) {
    if (context == nullptr) return;
    if (param->m_effectId00 != 0x36 || param->m_owner08 == nullptr) return;
    TtlBattleSystem* system = g_1415681c0;
    TtlBattleLogic* logic = g_141581440;
    for (int i = 0; i < TtlBattleSystem::kMobCount; ++i) {
        TtlFigure* figure = logic->GetFigure(i);
        if (figure->Func90A410()) {
            Battle::Mob* mob = system->GetMob(figure->GetMob());
            if (mob != nullptr && mob->GetVfxOwner() == param->m_owner08) {
                param->m_pos10 = Func89DCE0(figure->GetPlace(), 0);
            }
        }
    }
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
