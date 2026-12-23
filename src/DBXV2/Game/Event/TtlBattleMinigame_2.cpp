#include "Game/Event/TtlBattleMinigame_2.h"
#include <algorithm>
#include <cstring>
#include "Game/Battle/CameraManager.h"
#include "Game/Battle/CameraMotion.h"
#include "Game/Battle/Mob.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/TtlCommonTimer.h"
#include "Game/Common/TtlSoundUtil.h"
#include "Game/Vfx/TtlVfxUtil.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

extern NeNetworkManager* g_14157f0b0;

void MobSetHitstopFlash(Mob* mob, float frames);  // 0x1400d5390, a private function of Mob

}  // namespace Battle

namespace Vfx {

extern TtlVfxUtil* g_14158f3a8;

}  // namespace Vfx

namespace Event {

int Func2EDA50();                       // 0x1402eda50
int Func2EF180();                       // 0x1402ef180
void Func89B180();                      // 0x14089b180
void Func89B1A0();                      // 0x14089b1a0
void Func89E520(int mob);               // 0x14089e520
int IsSkipRequested(int unk0);          // 0x14089e900
void Func89F560(int mob);               // 0x14089f560
void Func8A4340(int unk0);              // 0x1408a4340
int GetOtherTeam(int team);             // 0x14090a450
int Func90A4F0(int mob);                // 0x14090a4f0
void Func926AC0(int mob);               // 0x140926ac0
void Func926B80(int mob, int attacker);  // 0x140926b80

enum { VFX_BALL = 0x79, VFX_DRAWN = 0x7b };

// Times in updates.
static unsigned int s_grow_start = 20;
static unsigned int s_grow_end = s_grow_start + 140;
static unsigned int s_grow_delay = 0;
static float s_vfx_scale = 0.8f;
static unsigned int s_begin_time = 90;
static unsigned int s_grown_time = 60;
static float s_first_size = 0.001f;
static Eva::EmVector s_ball_offset(0.0f, 7.36f, 0.0f, 0.0f);
static unsigned int s_input_time = 30;
static unsigned int s_remote_time = 120;
static unsigned int s_hit_time0 = 222;
static unsigned int s_hit_time1 = 262;
static unsigned int s_damage_time = 302;
static unsigned int s_attack_sound_time = 250;
static int s_hit_action = 3;
static unsigned int s_no_attack_time = 30;
static float s_shake_range = 0.33f;

IPhase* TtlBattleMinigame_2::Create(int mode) {
    return XG_NEW TtlBattleMinigame_2();
}

void TtlBattleMinigame_2::Start() {
    Func8A4340(5);
    TtlBattleLogic* logic = g_141581440;
    TtlBattleSystem* system = g_1415681c0;
    if ((logic->Func918FC0(0) || logic->Func918FC0(1)) && system != nullptr) {
        if (TtlBattleScene* scene = g_1415681c0->m_scene) scene->m_damage.SetVisible(1);
        if (TtlBattleScene* scene = g_1415681c0->m_scene) scene->m_genki.SetVisible(logic->GetSide() == 0);
        CollectTeams();
        TtlBattleLogic* rules = g_141581440;
        for (int team : m_teams) {
            if (team == -1 || !rules->GetTeam(team)->Func90CFE0()) continue;
            const Common::TtlFigureAction::Table& table = Common::TtlFigureAction::Table::Get();
            float rate;
            switch (rules->Func918710()) {
                case 0: rate = table.m_unk29c; break;
                case 1: rate = table.m_unk2a0; break;
                case 2: rate = table.m_unk2a4; break;
                case 3: rate = table.m_unk2a8; break;
                case 4: rate = table.m_unk2ac; break;
                case 5: rate = table.m_unk2b0; break;
                case 6: rate = table.m_unk2b4; break;
                case 7: rate = table.m_unk2b8; break;
                default: rate = table.m_unk2bc; break;
            }
            float chance = (1.0f - rules->GetFigure(TtlBattleLogic::GetMobIndex(team))->Func909D00() * 0.01f) * rate;
            if (chance > Singleton<TtlSystemLogicRandom>::GetInstancePtr()->GetFlt()) {
                m_team = team;
                break;
            }
        }
        if (Battle::g_14157f0b0->IsConnected()) {
            SetState(&TtlBattleMinigame_2::StateSendReady);
        } else {
            SetState(&TtlBattleMinigame_2::StateBegin);
        }
    } else {
        SetState(&TtlBattleMinigame_2::StateEnd);
    }
}

void TtlBattleMinigame_2::Update() {
    Single::Update();
    Common::TtlCommonTimer* timer = Singleton<Common::TtlCommonTimer>::GetInstancePtr();
    if (timer->IsStarted()) timer->Update();
    Common::TtlFigureAction::GetInstance()->Func8A2560();
}

void TtlBattleMinigame_2::Finish() {
    Menu::sub_1408a4a70(0x6a);
    if (TtlBattleScene* scene = g_1415681c0->m_scene) scene->m_damage.SetVisible(0);
    SetState(nullptr);
}

int TtlBattleMinigame_2::GetNextPhase() {
    return g_141581440->IsDecided() ? 15 : 14;
}

// The teams that have an energy ball, the one that goes first in front.
void TtlBattleMinigame_2::CollectTeams() {
    TtlBattleLogic* logic = g_141581440;
    int teams[2];
    if (!logic->Func918710()) {
        if (!logic->Func918420()) {
            teams[0] = 0;
            teams[1] = 1;
        } else {
            teams[0] = 1;
            teams[1] = 0;
        }
    } else {
        teams[0] = logic->Func9183F0();
        teams[1] = logic->Func9187B0();
    }
    for (int team : teams) {
        if (TtlBattleScene* scene = g_1415681c0->m_scene) {
            Battle::TtlBtlHudGenkiAtk& hud = scene->m_genki;
            if (logic->Func918FC0(team)) {
                hud.SetSize(team, logic->GetTeam(team)->GetStartSize());
            } else {
                hud.SetSize(team, -1.0f);
            }
        }
        if (logic->Func918FC0(team)) m_teams.push_back(team);
    }
}

void TtlBattleMinigame_2::StateSendReady() {
    m_ready.Func89A910();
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
        packet.m_data.Set(3, logic->Func918710(), Singleton<TtlSystemLogicRandom>::GetInstancePtr()->GetSeed());
        m_ready.Send(packet);
    }
    if (g_1415681c0 != nullptr && g_1415681c0->m_scene != nullptr) {
        g_1415681c0->m_scene->m_window.Open(6, 1);
    }
    SetState(&TtlBattleMinigame_2::StateWaitReady);
}

void TtlBattleMinigame_2::StateWaitReady() {
    m_ready.Update();
    if (!m_ready.IsFinished()) return;
    m_ready.Stop();
    if (g_1415681c0 != nullptr && g_1415681c0->m_scene != nullptr) {
        g_1415681c0->m_scene->m_window.Close(1);
    }
    SetState(&TtlBattleMinigame_2::StateBegin);
}

void TtlBattleMinigame_2::StateBegin() {
    TtlBattleLogic* logic = g_141581440;
    TtlBattleSystem* system = g_1415681c0;
    if (GetPrevCount() == 0) {
        if (system->GetMob(TtlBattleLogic::GetMobIndex(m_team == 1)) != nullptr) {
            Battle::CameraManager* camera = Singleton<Battle::CameraManager>::GetInstancePtr();
            camera->SetCamera(2, Battle::CameraFixed(0));
            camera->Reset();
        }
        for (int team : m_teams) {
            int index = TtlBattleLogic::GetMobIndex(team);
            int action = 42;
            if (team == 0) {
                action = 38;
            } else if (team == 1) {
                if (m_teams.size() != 2) action = 39;
            }
            Battle::Mob* mob = system->GetMob(index);
            if (mob != nullptr) {
                Battle::PlayFigureAction(mob, action);
                mob->ChangeState(0);
                Battle::CameraManager* manager = Singleton<Battle::CameraManager>::GetInstancePtr();
                if (action != 42) {
                    manager->SetSubject(mob);
                    if (Battle::CameraMotion* camera = static_cast<Battle::CameraMotion*>(manager->GetSlot(2))) {
                        Eva::EmVector center;
                        center = GetTeamPosition(logic->GetFigure(index)->GetTeam());
                        camera->SetMatrix(nullptr);
                        camera->SetCenter(&center);
                    }
                }
            }
        }
        if (TtlBattleScene* scene = g_1415681c0->m_scene) scene->m_genki.SetState(1, 0);
        if (system->m_scene != nullptr) {
            for (int team : m_teams) {
                float from = logic->GetTeam(team)->GetStartSize();
                float to = logic->GetTeam(team)->GetSize();
                float size = (to - from) * s_first_size + from;
                Eva::EmVector position;
                position = GetTeamPosition(logic->GetFigure(TtlBattleLogic::GetMobIndex(team))->GetTeam());
                position.v = _mm_add_ps(position.v, s_ball_offset.v);
                Vfx::TtlVfxUtil* vfx = Vfx::g_14158f3a8;
                int index = team + VFX_BALL;
                vfx->Stop(index, 1);
                vfx->SetScaleSafe(index, size * s_vfx_scale);
                vfx->Play(index, 1);
                vfx->SetPosition(index, position);
            }
        }
        Menu::sub_1408a4a70(0x4d);
    } else if (GetPrevCount() == s_begin_time) {
        if (!logic->Func918710()) {
            SetState(&TtlBattleMinigame_2::StateWaitFigures);
        } else {
            SetState(&TtlBattleMinigame_2::StateShowActions);
        }
    }
}

void TtlBattleMinigame_2::StateWaitFigures() {
    int done = 0;
    if (IsWaitOver(GetPrevCount(), 5)) done = 1;
    TtlBattleSystem* system = g_1415681c0;
    float time = done ? -1.0f : Common::GetRenderFrameRate() * 10000.0f;
    if (system->m_mobs[0] != nullptr) Battle::MobSetHitstopFlash(system->m_mobs[0], time);
    if (system->m_mobs[6] != nullptr) Battle::MobSetHitstopFlash(system->m_mobs[6], time);
    if (done) SetState(&TtlBattleMinigame_2::StateShowActions);
}

void TtlBattleMinigame_2::StateShowActions() {
    static unsigned int s_sound_time = 120 - s_begin_time;
    static unsigned int s_end_time = 190 - s_begin_time;
    if (GetPrevCount() == s_sound_time) {
        Menu::sub_1408a4a70(0x4e);
    } else if (GetPrevCount() == s_end_time) {
        ShowActions(1, 1);
        SetState(&TtlBattleMinigame_2::StateGrow);
    }
}

// Cubic easing that slows down towards the end, from 0 to 1.
static inline float EaseOutCubic(float time) {
    time -= 1.0f;
    return time * time * time + 1.0f;
}

void TtlBattleMinigame_2::StateGrow() {
    if (GetPrevCount() == 0) {
        m_skip = 0;
        m_frame = 0;
        m_grow_step = GROW_WAIT;
    }
    Func89B1A0();
    TtlBattleSystem* system = g_1415681c0;
    if (!m_skip && IsSkipRequested(0)) {
        m_skip = 1;
        Menu::sub_1408a4a70(2);
        ShowActions(0, 1);
    }
    switch (m_grow_step) {
        case GROW_WAIT:
            if (m_frame >= s_grow_delay) {
                if (TtlBattleScene* scene = g_1415681c0->m_scene) scene->m_genki.SetState(2, 1);
                m_grow_step = GROW_RUN;
                m_frame = 0;
            }
            break;
        case GROW_RUN:
            if (m_frame > s_grow_start && m_frame < s_grow_end) {
                if (TtlBattleScene* scene = system->m_scene) {
                    Battle::TtlBtlHudGenkiAtk& hud = scene->m_genki;
                    for (int team : m_teams) {
                        TtlBattleLogic* logic = g_141581440;
                        unsigned int frames = s_grow_end - s_grow_start;
                        float from = logic->GetTeam(team)->GetStartSize();
                        float to = logic->GetTeam(team)->GetSize();
                        float time = m_time;
                        m_time += Common::GetFrameDelta() * 60.0f;
                        time /= frames;
                        float size;
                        if (from >= 0.99f) {
                            // Already full, so it only shakes.
                            int step = static_cast<int>(EaseOutCubic(time) * s_shake_range * 100.0f);
                            size = step % 2 == 0 ? 0.98f : 0.99f;
                        } else {
                            size = (std::min)(to, EaseOutCubic(time) * (to - from) + from);
                        }
                        unsigned char before = hud.Func87E490(team);
                        hud.SetSize(team, size);
                        size *= s_vfx_scale;
                        Vfx::g_14158f3a8->SetScale(team + VFX_BALL, size);
                        if (hud.Func87E490(team) != before) Menu::sub_1408a4a70(0x4f);
                    }
                }
            } else if (m_frame >= s_grow_end) {
                ShowActions(0, 1);
                TtlBattleLogic* logic = g_141581440;
                if (TtlBattleScene* scene = g_1415681c0->m_scene) {
                    for (int team : m_teams) {
                        scene->m_genki.SetSize(team, logic->GetTeam(team)->GetSize());
                    }
                }
                SetState(&TtlBattleMinigame_2::StateGrown);
            }
            break;
    }
    m_frame += m_skip ? 5 : 1;
}

void TtlBattleMinigame_2::StateGrown() {
    TtlBattleScene* scene = g_1415681c0->m_scene;
    if (scene == nullptr) return;
    int done = 1;
    if (!m_teams.empty() && GetPrevCount() < s_grown_time) done = 0;
    int team = m_team;
    int ready = scene->m_genki.IsReady();
    if (team != -1) {
        if (ready && done) {
            Menu::sub_1408a4a70(0x50);
            SetState(&TtlBattleMinigame_2::StateDrawn);
        }
    } else if ((ready && done) || m_skip) {
        Menu::sub_1408a4a70(0x50);
        SetState(&TtlBattleMinigame_2::StateCloseHud);
    }
}

void TtlBattleMinigame_2::StateDrawn() {
    if (GetPrevCount() == 0) {
        if (TtlBattleScene* scene = g_1415681c0->m_scene) {
            Battle::TtlBtlHudGenkiAtk& hud = scene->m_genki;
            if (m_team == 0) hud.SetSize(0, 1.0f);
            if (m_team == 1) hud.SetSize(1, 1.0f);
            hud.SetState(3, 0);
        }
        Vfx::TtlVfxUtil* vfx = Vfx::g_14158f3a8;
        vfx->SetScale(m_team + VFX_BALL, 1.0f);
        Eva::EmVector position;
        position = m_team == 0 ? vfx->GetPosition(VFX_BALL) : vfx->GetPosition(VFX_BALL + 1);
        vfx->Play(VFX_DRAWN, 1);
        vfx->SetPosition(VFX_DRAWN, position);
        Menu::sub_1408a4a70(0x51);
    } else {
        TtlBattleScene* scene = g_1415681c0->m_scene;
        if (scene != nullptr && scene->m_genki.IsReady()) SetState(&TtlBattleMinigame_2::StateCloseHud);
    }
}

void TtlBattleMinigame_2::StateCloseHud() {
    if (GetPrevCount() == 0) {
        if (TtlBattleScene* scene = g_1415681c0->m_scene) scene->m_genki.SetState(4, 0);
    } else {
        TtlBattleScene* scene = g_1415681c0->m_scene;
        if (scene != nullptr && scene->m_genki.IsReady()) SetState(&TtlBattleMinigame_2::StateSelectSide);
    }
}

void TtlBattleMinigame_2::StateSelectSide() {
    Func89B180();
    switch (m_team) {
        case 0: SetState(&TtlBattleMinigame_2::StateStartInput); break;
        case 1: SetState(&TtlBattleMinigame_2::StateStartRemote); break;
        default: SetState(&TtlBattleMinigame_2::StateEnd); break;
    }
}

void TtlBattleMinigame_2::StateStartInput() {
    if (GetPrevCount() == 0) {
        if (TtlBattleScene* scene = g_1415681c0->m_scene) scene->m_genki.SetState(5, 0);
        const Common::TtlFigureAction::Table& table = Common::TtlFigureAction::SingleProc::GetTable();
        Common::TtlCommonTimer* timer = Singleton<Common::TtlCommonTimer>::GetInstancePtr();
        timer->Reset();
        timer->SetDuration(table.m_unk294);
        timer->Start();
        if (TtlBattleScene* scene = g_1415681c0->m_scene) {
            scene->m_timer.Func894F80(2);
            scene->m_timer.Func894DA0(0);
        }
        Menu::sub_1408a4a70(0x52);
    }
    SetState(&TtlBattleMinigame_2::StateBeginInput);
}

void TtlBattleMinigame_2::StateBeginInput() {
    SetState(&TtlBattleMinigame_2::StateInput);
}

void TtlBattleMinigame_2::StateInput() {
    if (g_1415681c0->m_scene == nullptr || m_input != 0) return;
    if (Func2EF180() || Func2EDA50()) {
        m_input = 1;
        Singleton<Common::TtlCommonTimer>::GetInstancePtr()->SetPaused(1);
        SetState(&TtlBattleMinigame_2::StateInputDone);
    } else if (Singleton<Common::TtlCommonTimer>::GetInstancePtr()->IsFinished()) {
        SetState(&TtlBattleMinigame_2::StateInputDone);
    }
}

void TtlBattleMinigame_2::StateInputDone() {
    if (TtlBattleScene* scene = g_1415681c0->m_scene) {
        scene->m_genki.SetState(6, 1);
        scene->m_timer.Func894C60(1);
    }
    SetState(&TtlBattleMinigame_2::StateSendInput);
}

void TtlBattleMinigame_2::StateSendInput() {
    if (GetPrevCount() <= s_input_time) return;
    TtlBattleScene* scene = g_1415681c0->m_scene;
    if (scene != nullptr && !scene->m_genki.IsReady()) return;
    Singleton<Common::TtlCommonTimer>::GetInstancePtr()->SetPaused(0);
    Singleton<Common::TtlCommonTimer>::GetInstancePtr()->Reset();
    if (Battle::g_14157f0b0->IsConnected()) {
        SendInput(m_input);
        if (g_1415681c0 != nullptr && g_1415681c0->m_scene != nullptr) {
            g_1415681c0->m_scene->m_window.Open(6, 1);
        }
        SetState(&TtlBattleMinigame_2::StateWaitSent);
    } else {
        SetState(&TtlBattleMinigame_2::StateDecide);
    }
}

void TtlBattleMinigame_2::StateWaitSent() {
    if (Battle::g_14157f0b0->IsConnected() && !ReceiveInput(nullptr)) return;
    if (g_1415681c0 != nullptr && g_1415681c0->m_scene != nullptr) {
        g_1415681c0->m_scene->m_window.Close(1);
    }
    SetState(&TtlBattleMinigame_2::StateDecide);
}

void TtlBattleMinigame_2::StateDecide() {
    if (m_input) {
        SetState(&TtlBattleMinigame_2::StateAttack);
    } else {
        SetState(&TtlBattleMinigame_2::StateNoAttack);
    }
}

void TtlBattleMinigame_2::StateStartRemote() {
    if (TtlBattleScene* scene = g_1415681c0->m_scene) scene->m_genki.SetState(5, 0);
    SetState(&TtlBattleMinigame_2::StateWaitRemoteHud);
}

void TtlBattleMinigame_2::StateWaitRemoteHud() {
    TtlBattleScene* scene = g_1415681c0->m_scene;
    if (scene != nullptr && scene->m_genki.IsReady()) SetState(&TtlBattleMinigame_2::StateRequestInput);
}

void TtlBattleMinigame_2::StateRequestInput() {
    if (Battle::g_14157f0b0->IsConnected()) SendInput(0);
    if (g_1415681c0 != nullptr && g_1415681c0->m_scene != nullptr) {
        g_1415681c0->m_scene->m_window.Open(6, 1);
    }
    SetState(&TtlBattleMinigame_2::StateReceiveInput);
}

void TtlBattleMinigame_2::StateReceiveInput() {
    int done;
    if (Battle::g_14157f0b0->IsConnected()) {
        int input = 0;
        done = ReceiveInput(&input);
        m_input = input;
    } else {
        // Without a connection the attack always goes off.
        unsigned int updates = GetPrevCount();
        m_input = 1;
        done = updates == s_remote_time;
    }
    if (!done) return;
    if (g_1415681c0 != nullptr && g_1415681c0->m_scene != nullptr) {
        g_1415681c0->m_scene->m_window.Close(1);
    }
    SetState(&TtlBattleMinigame_2::StateRemoteDone);
}

void TtlBattleMinigame_2::StateRemoteDone() {
    SetState(&TtlBattleMinigame_2::StateDecide);
}

void TtlBattleMinigame_2::StateAttack() {
    static unsigned int s_end_time = s_damage_time + 90;

    if (GetPrevCount() == 0) {
        TtlBattleSystem* system = g_1415681c0;
        TtlBattleLogic* logic = g_141581440;
        int index = TtlBattleLogic::GetMobIndex(m_team);
        if (Battle::Mob* mob = system->GetMob(index)) {
            int action = index != 0 ? 41 : 40;
            Battle::CameraManager* manager = Singleton<Battle::CameraManager>::GetInstancePtr();
            manager->SetCamera(2, Battle::CameraFixed(0));
            manager->Reset();
            manager->SetSubject(mob);
            Battle::PlayFigureAction(mob, action);
            mob->ChangeState(0);
            if (Battle::CameraMotion* camera = static_cast<Battle::CameraMotion*>(manager->GetSlot(2))) {
                Eva::EmVector center;
                center = GetTeamPosition(logic->GetFigure(index)->GetTeam());
                camera->SetMatrix(nullptr);
                camera->SetCenter(&center);
            }
        }
        for (int figure : logic->GetTeam(m_team)->GetMobs()) {
            if (Battle::Mob* mob = g_1415681c0->GetMob(figure)) {
                mob->vf63();
                Func89E520(figure);
            }
        }
        Vfx::g_14158f3a8->Stop(m_team + VFX_BALL, 1);
        Menu::sub_1408a4a70(0x53);
        Func926AC0(index);
    } else if (GetPrevCount() == s_hit_time0 || GetPrevCount() == s_hit_time1) {
        TtlBattleLogic* logic = g_141581440;
        int other = GetOtherTeam(m_team);
        int index = TtlBattleLogic::GetMobIndex(other);
        const std::vector<int>& targets = logic->GetTeam(other)->GetTargets();
        Common::TtlFigureAction::GetInstance()->Func8A21B0(index, 1);
        for (int target : targets) {
            Common::TtlFigureAction::GetInstance()->Func8A21B0(target, s_hit_action);
        }
    }

    if (GetPrevCount() == s_attack_sound_time) {
        Menu::sub_1408a4a70(0x54);
    } else if (GetPrevCount() == s_damage_time) {
        std::vector<TtlDamage> damages;
        if (m_team != -1) {
            int other = GetOtherTeam(m_team);
            g_141581440->CollectDamages(other, &damages);
            g_141581440->GetTeam(m_team)->Func90D020();
            int attacker = 6;
            if (m_team == 0) attacker = 0;
            for (const TtlDamage& damage : damages) Func926B80(damage.m_mob, attacker);
        }
        if (TtlBattleScene* scene = g_1415681c0->m_scene) {
            scene->m_genki.SetState(7, 0);
            for (const TtlDamage& damage : damages) {
                if (Func90A4F0(damage.m_mob)) scene->m_damage.Show(damage.m_mob, damage.m_damage, 0, 0, 0, 0);
            }
        }
        for (const TtlDamage& damage : damages) {
            if (Func90A4F0(damage.m_mob)) Common::TtlFigureAction::GetInstance()->Func8A21B0(damage.m_mob, 1);
        }
    } else if (GetPrevCount() == s_end_time) {
        if (TtlBattleScene* scene = g_1415681c0->m_scene) scene->m_genki.SetState(6, 1);
    } else if (GetPrevCount() > s_end_time) {
        TtlBattleSystem* system = g_1415681c0;
        int figure_done = 1;
        int hud_done = 1;
        if (Battle::Mob* mob = system->GetMob(TtlBattleLogic::GetMobIndex(m_team))) {
            figure_done = Battle::IsFigureActionFinished(mob, 0);
        }
        if (TtlBattleScene* scene = g_1415681c0->m_scene) {
            if (!scene->m_genki.IsReady() || scene->m_damage.IsBusy() == 1) hud_done = 0;
        }
        if (figure_done && hud_done) {
            if (TtlBattleScene* scene = g_1415681c0->m_scene) scene->m_damage.Clear();
            SetState(&TtlBattleMinigame_2::StateEnd);
        }
    }
}

void TtlBattleMinigame_2::StateNoAttack() {
    if (GetPrevCount() > s_no_attack_time) SetState(&TtlBattleMinigame_2::StateEnd);
}

void TtlBattleMinigame_2::StateEnd() {
    Func89F560(0);
    Func89F560(6);
    if (TtlBattleScene* scene = g_1415681c0->m_scene) scene->m_genki.SetState(0, 0);
    Vfx::TtlVfxUtil* vfx = Vfx::g_14158f3a8;
    vfx->Stop(VFX_BALL, 1);
    vfx->Stop(VFX_BALL + 1, 1);
    m_finished = 1;
    SetState(nullptr);
}

void TtlBattleMinigame_2::SendInput(int input) {
    float time = g_141581440->GetSyncTime();
    m_sync.SetTimeout(static_cast<int>(Common::GetRenderFrameRate() * time));
    m_sync.Start();
    Battle::RawPacketTTLGenkiDama packet;
    std::memset(&packet, 0, sizeof(packet));
    packet.m_type = Battle::RawPacketTTLGenkiDama::TYPE;
    packet.m_target = Battle::RawPacketTTL::TARGET_ALL;
    packet.m_session = static_cast<unsigned char>(Battle::NeNetworkManager::GetOwnSession());
    packet.m_value = input;
    m_sync.Send(packet);
}

// Returns whether both sides are done, with the value of the other one.
int TtlBattleMinigame_2::ReceiveInput(int* input) {
    m_sync.Update();
    if (!m_sync.IsFinished()) return 0;
    m_sync.Stop();
    int session = Battle::NeNetworkManager::GetOwnSession();
    const int* value = m_sync.GetValue(session);
    if (input != nullptr) *input = *value;
    return 1;
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
