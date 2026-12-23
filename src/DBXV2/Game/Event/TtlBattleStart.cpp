#include "Game/Event/TtlBattleStart.h"
#include <algorithm>
#include <cstring>
#include "Game/Battle/CameraManager.h"
#include "Game/Battle/CameraMotion.h"
#include "Game/Battle/FpfOperator.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobVfxParam.h"
#include "Game/Common/CharaAnimation.h"
#include "Game/Common/ScrFade.h"
#include "Game/Common/TtlSoundUtil.h"
#include "Game/Vfx/Manager.h"
#include "Game/Vfx/TtlVfxUtil.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {

const char* GetCharacterCode(int code);  // 0x14028ff60

namespace Battle {

extern NeNetworkManager* g_14157f0b0;

// Private functions of Mob.
void MobSetFpfValue(Mob* mob, int value);   // 0x1400d8e30
void MobSetValue6560(Mob* mob, int value);  // 0x1400d8e80

}  // namespace Battle

namespace Vfx {

extern TtlVfxUtil* g_14158f3a8;

}  // namespace Vfx

namespace Event {

void Func89D470(int unk0);                      // 0x14089d470
void Func89F110(Battle::Mob* mob, int unk1);    // 0x14089f110
void Func89F810(int unk0);                      // 0x14089f810

// The callback of the effect manager (+0x90), private there.
struct VfxCallbackEntry {
    typedef void (*Function)(MobVfxParam*, int, int, int*, int, int, void*);

    Function m_function;
    void* m_context;
};

static inline VfxCallbackEntry& GetVfxCallback() {
    unsigned char* manager = reinterpret_cast<unsigned char*>(Singleton<Vfx::Manager>::GetInstancePtr());
    return *reinterpret_cast<VfxCallbackEntry*>(manager + 0x90);
}

enum { VFX_FIGURE_FIRST = 1, VFX_FIGURE_LAST = 12, VFX_LAST = 29 };

// Where the other figures of the two teams stand.
static const int s_figure_places[][3] = {
    {10, 11, 9},
    {22, 21, 23},
};

IPhase* TtlBattleStart::Create(int mode) {
    return XG_NEW TtlBattleStart();
}

void TtlBattleStart::Start() {
    TtlBattleLogic* logic = g_141581440;
    VfxCallbackEntry callback = {&TtlBattleStart::VfxCallback, this};
    m_team = logic->Func9183F0();
    if (logic->IsFirstTurn() != 1) {
        SetState(&TtlBattleStart::StateFadeOut);
    } else {
        GetVfxCallback() = callback;
        SetState(&TtlBattleStart::StateBegin);
    }
    Func8A2B10(1.0f, 0.6f, 0.8f);
}

void TtlBattleStart::Finish() {
    VfxCallbackEntry callback = {nullptr, nullptr};
    GetVfxCallback() = callback;
    SetState(nullptr);
    int index = TtlBattleLogic::GetMobIndex(m_team);
    if (TtlBattleSystem* system = g_1415681c0) {
        if (Battle::Mob* mob = system->GetMob(index)) {
            if (Battle::TtlMobBody* body = reinterpret_cast<Battle::TtlMobBody*>(mob->GetBody())) {
                body->vf102(0);
                body->vf80(1);
            }
        }
    }
}

void TtlBattleStart::StateBegin() {
    Vfx::TtlVfxUtil* vfx = Vfx::g_14158f3a8;
    Battle::CameraManager* manager = Singleton<Battle::CameraManager>::GetInstancePtr();
    TtlBattleSystem* system = g_1415681c0;
    TtlBattleLogic* logic = g_141581440;
    std::vector<unsigned int> figures;
    int index = TtlBattleLogic::GetMobIndex(m_team);
    if (Battle::Mob* mob = system->GetMob(index)) {
        m_mob = mob;
        Battle::TtlMobBody* body = reinterpret_cast<Battle::TtlMobBody*>(mob->GetBody());
        if (body != nullptr && !Battle::Func2900C0(body->GetKind())) {
            body->vf102(1);
            body->vf80(0);
        }
        manager->SetCamera(2, Battle::CameraFixed(0));
        manager->Reset();
        manager->SetSubject(mob);
        if (TtlFigure* figure = logic->GetFigure(index)) {
            if (Battle::CameraMotion* camera = static_cast<Battle::CameraMotion*>(manager->GetSlot(2))) {
                Eva::EmVector center;
                center = GetPlacePosition(figure->GetPlace());
                camera->SetCenter(&center);
                camera->SetMatrix(nullptr);
            }
        }
        Battle::PlayFigureAction(mob, m_team == 0 ? 5 : 6);
        mob->ChangeState(0);
    }
    figures.push_back(index);
    std::deque<int>* others = logic->GetFigures(m_team);
    for (__int64 i = 0, count = others->size(); i < count; ++i) {
        int place = i < 3 ? s_figure_places[m_team][i] : s_figure_places[m_team][0];
        int other = others->at(i);
        PlaceMob(other, place, 1, &Eva::EmMathConst::vZero, 0);
        TtlFigure* figure = logic->GetFigure(other);
        Eva::EmVector position;
        position = GetPlacePosition(place);
        vfx->SetPosition(figure->GetVfx() + 1, position);
        figures.push_back(other);
    }
    for (int i = 0; i < TtlBattleSystem::kMobCount; ++i) {
        if (std::any_of(figures.begin(), figures.end(), [i](unsigned int figure) { return figure == i; })) continue;
        TtlFigure* figure = logic->GetFigure(i);
        if (figure->Func90A360()) {
            if (Battle::Mob* mob = system->GetMob(i)) {
                mob->vf63();
                if (figure->Func90A410()) vfx->Stop(figure->GetVfx() + 1, 1);
            }
        }
    }
    for (int i = 1; i <= VFX_LAST; ++i) {
        if (i < VFX_FIGURE_FIRST || i > VFX_FIGURE_LAST) vfx->Stop(i, 1);
    }
    Func8A4340(6);
    SetState(&TtlBattleStart::StateOpening);
}

void TtlBattleStart::StateOpening() {
    if (GetPrevCount() == 110) {
        ForEachFigure(m_team, [&](__int64 i, TtlBattleSystem* system, int index, TtlFigure* figure) {
            if (Battle::Mob* mob = system->GetMob(index)) {
                Battle::MobSetValue6560(mob, 1);
                Battle::PlayFigureAction(mob, i == 0 ? 8 : 7);
                mob->ChangeState(0);
                if (Battle::TtlMobBody* body = reinterpret_cast<Battle::TtlMobBody*>(mob->GetBody())) {
                    if (Common::CharaAnimation* animation = body->GetAnimation(-1)) animation->Calculate(0.0f);
                }
                Battle::FPF_Operator::ApplyLoaded(mob);
            }
        });
    }
    if (GetPrevCount() == 129) {
        ForEachFigure(m_team, [&](__int64 i, TtlBattleSystem* system, int index, TtlFigure* figure) {
            if (Battle::Mob* mob = system->GetMob(index)) {
                Battle::MobSetFpfValue(mob, 0);
                Battle::MobSetValue6560(mob, 0);
                Func89F110(mob, mob->GetFpfValue());
            }
        });
    }
    if (GetPrevCount() == 139) {
        Vfx::TtlVfxUtil* vfx = Vfx::g_14158f3a8;
        ForEachFigure(m_team, [&](__int64 i, TtlBattleSystem* system, int index, TtlFigure* figure) {
            vfx->Stop(figure->GetVfx() + 1, 1);
        });
    }
    if (Battle::IsFigureActionFinished(m_mob, 10)) StateFadeOut();
    if (GetPrevCount() == 10) ShowActions(1, 1);
    if (static_cast<unsigned int>(GetPrevCount()) >= 10 && IsSkipRequested(0)) {
        Menu::sub_1408a4a70(2);
        StateFadeOut();
    }
}

void TtlBattleStart::StateFadeOut() {
    Common::ScrFade* fade = Singleton<Common::ScrFade>::GetInstancePtr();
    fade->SetEnable(1);
    fade->SetDuration(10.0f);
    Common::ScrFade::Color color;
    color.rgba = 0xffffffff;
    fade->SetColor(color);
    fade->StartFadeOut();
    ShowActions(0, 1);
    if (Battle::g_14157f0b0->IsConnected()) {
        SetState(&TtlBattleStart::StateOnline);
    } else {
        SetState(&TtlBattleStart::StateEnd);
    }
}

void TtlBattleStart::StateEnd() {
    if (!Singleton<Common::ScrFade>::GetInstancePtr()->IsFadeOutFinished()) return;
    TtlBattleLogic* logic = g_141581440;
    TtlBattleSystem* system = g_1415681c0;
    for (int i = 1; i < TtlBattleSystem::kMobCount; ++i) {
        if (logic->GetFigure(i)->Func90A360()) {
            if (Battle::Mob* mob = system->GetMob(i)) mob->vf64(0);
        }
    }
    Func89D470(1);
    g_1415681c0->Func1580E0(1);
    Func89F810(0);
    if (Battle::CameraMotion* camera = static_cast<Battle::CameraMotion*>(
            Singleton<Battle::CameraManager>::GetInstancePtr()->GetSlot(2))) {
        camera->SetMatrix(nullptr);
        camera->SetCenter(nullptr);
        camera->vf01();
    }
    TtlBattleSystem* current = g_1415681c0;
    if (Battle::Mob* mob = current->GetMob(TtlBattleLogic::GetMobIndex(m_team))) {
        mob->PlayAction(0);
        mob->ChangeState(0);
    }
    Func8A2B10(1.0f, 1.0f, 1.0f);
    if (g_141581440 != nullptr) g_141581440->Func91B1C0();
    m_finished = 1;
    SetState(nullptr);
}

void TtlBattleStart::VfxCallback(MobVfxParam* param, int type, int id, int* flags, int value, int override_id,
                                 void* context) {
    if (context != nullptr) {
        static_cast<TtlBattleStart*>(context)->OnVfx(param, type, id, flags, value, override_id);
    }
}

// Moves the effects of the figures to the places where the figures stand.
void TtlBattleStart::OnVfx(MobVfxParam* param, int type, int id, int* flags, int value, int override_id) {
    if (param->m_owner08 == nullptr) return;
    switch (static_cast<unsigned int>(param->m_effectId00)) {
        case 0x19:
        case 0x1a:
            if (type == 0 && id == 1) {
                ForEachFigure(m_team, [=](__int64 i, TtlBattleSystem* system, int index, TtlFigure* figure) {
                    if (Battle::Mob* mob = system->GetMob(index)) {
                        const char* code = GetCharacterCode(mob->GetStats().m_character04);
                        if (mob->GetVfxOwner() == param->m_owner08 && std::strcmp(code, "STN") != 0) *flags |= 1;
                    }
                });
            }
            break;
        case 0x32:
            ForEachFigure(m_team, [=](__int64 i, TtlBattleSystem* system, int index, TtlFigure* figure) {
                Battle::Mob* mob = system->GetMob(index);
                if (mob != nullptr && mob->GetVfxOwner() == param->m_owner08) {
                    param->m_pos10 = GetPlacePosition(i < 3 ? s_figure_places[m_team][i] : s_figure_places[m_team][0]);
                    param->m_pos10.w = 1.0f;
                }
            });
            break;
        case 0x3a:
        case 0x3b:
        case 0x3c:
        case 0x3d: {
            TtlBattleSystem* system = g_1415681c0;
            Battle::Mob* mob = system->GetMob(TtlBattleLogic::GetMobIndex(m_team));
            if (mob != nullptr && mob->GetVfxOwner() == param->m_owner08) param->m_pos10 = Func89DB10();
            break;
        }
    }
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
