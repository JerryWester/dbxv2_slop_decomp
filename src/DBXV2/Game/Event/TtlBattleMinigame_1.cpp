#include "Game/Event/TtlBattleMinigame_1.h"
#include <cstring>
#include "Game/Battle/CameraManager.h"
#include "Game/Battle/CameraMotion.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/TtlCommonTimer.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

extern NeNetworkManager* g_14157f0b0;

// View of the body of a figure. GUESS: names.
class TtlMobBody {
public:
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03();
    virtual void vf04(); virtual void vf05(); virtual void vf06(); virtual void vf07();
    virtual void vf08(); virtual void vf09(); virtual void vf10(); virtual void vf11();
    virtual void vf12(); virtual void vf13(); virtual void vf14(); virtual void vf15();
    virtual void vf16(); virtual void vf17(); virtual void vf18(); virtual void vf19();
    virtual void vf20(); virtual void vf21(); virtual void vf22(); virtual void vf23();
    virtual void vf24(); virtual void vf25(); virtual void vf26(); virtual void vf27();
    virtual void vf28(); virtual void vf29();
    virtual int GetKind();
    virtual void vf31(); virtual void vf32(); virtual void vf33(); virtual void vf34();
    virtual void vf35(); virtual void vf36(); virtual void vf37(); virtual void vf38();
    virtual void vf39(); virtual void vf40(); virtual void vf41(); virtual void vf42();
    virtual void vf43(); virtual void vf44(); virtual void vf45(); virtual void vf46();
    virtual void vf47(); virtual void vf48(); virtual void vf49(); virtual void vf50();
    virtual void vf51(); virtual void vf52(); virtual void vf53(); virtual void vf54();
    virtual void vf55(); virtual void vf56(); virtual void vf57(); virtual void vf58();
    virtual void vf59(); virtual void vf60(); virtual void vf61(); virtual void vf62();
    virtual void vf63(); virtual void vf64(); virtual void vf65(); virtual void vf66();
    virtual void vf67(); virtual void vf68(); virtual void vf69(); virtual void vf70();
    virtual void vf71(); virtual void vf72(); virtual void vf73(); virtual void vf74();
    virtual void vf75(); virtual void vf76(); virtual void vf77(); virtual void vf78();
    virtual void vf79();
    virtual void vf80(int unk0);
    virtual void vf81(); virtual void vf82(); virtual void vf83(); virtual void vf84();
    virtual void vf85(); virtual void vf86(); virtual void vf87(); virtual void vf88();
    virtual void vf89(); virtual void vf90(); virtual void vf91(); virtual void vf92();
    virtual void vf93(); virtual void vf94(); virtual void vf95(); virtual void vf96();
    virtual void vf97(); virtual void vf98(); virtual void vf99(); virtual void vf100();
    virtual void vf101();
    virtual void vf102(int unk0);
};

int Func2900C0(int kind);                                       // 0x1402900c0
void Func8734E0(unsigned int camera, const CameraFixed& blend);  // 0x1408734e0
void Func873550(Mob* mob);                                      // 0x140873550
void Func873640(const Eva::EmVector* position);                 // 0x140873640

void PlayFigureAction(Mob* mob, int action);  // 0x1408a25e0
int IsFigureActionFinished(Mob* mob, int unk1);  // 0x1408a2600

}  // namespace Battle

namespace Event {

int Func6195D0();                                   // 0x1406195d0
void ResetSyncUnits();                              // 0x14089b100
Eva::EmVector GetTeamPosition(int team);            // 0x14089db20
int IsTimingReached(int unk0);                      // 0x14089e5e0
void PlaceMob(int mob, int unk1, int unk2, const Eva::EmVector* position, int unk4);  // 0x14089eea0
void Func89FBB0(TtlFigure* figure);                 // 0x14089fbb0
void ShowActions(int show, int unk1);               // 0x14089fd30
int IsWaitOver(unsigned int updates, int unk1);     // 0x14089fd90

IPhase* TtlBattleMinigame_1::Create(int mode) {
    return XG_NEW TtlBattleMinigame_1();
}

TtlBattleMinigame_1::TtlBattleMinigame_1()
    : m_finished(0),
      m_charging(0),
      m_action(-1),
      m_mob(nullptr),
      m_scores(),
      m_unk070(5),
      m_frame_count(30),
      m_remote_frame(0) {
    SetState(nullptr);
}

void TtlBattleMinigame_1::Start() {
    TtlBattleLogic* logic = g_141581440;
    int teams[] = {0, 1};
    for (int team : teams) {
        int index = TtlBattleLogic::GetMobIndex(team);
        PlaceMob(index, index != 0 ? 12 : 0, 1, &Eva::EmMathConst::vZero, 0);
        if (TtlBattleSystem* system = g_1415681c0) {
            if (Battle::Mob* mob = system->GetMob(index)) {
                Battle::TtlMobBody* body = reinterpret_cast<Battle::TtlMobBody*>(mob->GetBody());
                if (body != nullptr && !Battle::Func2900C0(body->GetKind())) {
                    body->vf102(1);
                    body->vf80(0);
                }
            }
        }
    }
    if (logic->IsDecided()) {
        m_finished = 1;
    } else {
        SetState(&TtlBattleMinigame_1::StateBegin);
    }
}

void TtlBattleMinigame_1::Update() {
    // Once a figure has finished its action, the camera goes to the next one.
    struct Entry {
        int m_action;
        int m_mob;
        int m_next_action;
        int m_next_mob;
    };
    static const Entry s_entries[] = {
        {31, 0, 34, 6},
        {32, 6, 33, 0},
        {33, 0, 34, 6},
        {34, 6, 33, 0},
    };

    if (m_charging != 0 && m_action != -1) {
        TtlBattleSystem* system = g_1415681c0;
        Battle::CameraManager* camera = Singleton<Battle::CameraManager>::GetInstancePtr();
        for (const Entry& entry : s_entries) {
            if (entry.m_action != m_action) continue;
            Battle::Mob* mob = system->GetMob(entry.m_mob);
            if (mob != nullptr && Battle::IsFigureActionFinished(mob, 0)) {
                if (Battle::Mob* next = system->GetMob(entry.m_next_mob)) {
                    camera->SetCamera(2, Battle::CameraFixed(0));
                    camera->Reset();
                    camera->SetSubject(next);
                    Battle::PlayFigureAction(next, entry.m_next_action);
                    next->ChangeState(0);
                    m_action = entry.m_next_action;
                    m_mob = next;
                }
            }
            break;
        }
    }
    Single::Update();
    Common::TtlCommonTimer* timer = Singleton<Common::TtlCommonTimer>::GetInstancePtr();
    if (timer->IsStarted()) timer->Update();
}

void TtlBattleMinigame_1::Finish() {
    int teams[] = {0, 1};
    for (int team : teams) {
        int index = TtlBattleLogic::GetMobIndex(team);
        if (TtlBattleSystem* system = g_1415681c0) {
            if (Battle::Mob* mob = system->GetMob(index)) {
                if (Battle::TtlMobBody* body = reinterpret_cast<Battle::TtlMobBody*>(mob->GetBody())) {
                    body->vf102(0);
                    body->vf80(1);
                }
            }
        }
    }
    if (Battle::CameraManager* manager = Singleton<Battle::CameraManager>::GetInstancePtr()) {
        if (Battle::CameraMotion* camera = static_cast<Battle::CameraMotion*>(manager->GetSlot(2))) {
            camera->SetCenter(nullptr);
            camera->SetMatrix(nullptr);
        }
    }
    SetState(nullptr);
}

// The team with the higher score. Online, the host wins a draw.
static inline int GetWinner(const int* scores) {
    int score0 = scores[0];
    int score1 = scores[1];
    if (score0 == score1) {
        return Battle::g_14157f0b0->IsConnected() ? !Battle::g_14157f0b0->IsHost() : 0;
    }
    return score0 > score1 ? 0 : 1;
}

void TtlBattleMinigame_1::StateBegin() {
    m_frame_count = static_cast<unsigned int>(Common::GetRenderFrameRate() *
                                              Common::TtlFigureAction::Table::Get().m_unk0e4);
    m_charge.Start(m_unk070, m_frame_count);
    TtlBattleLogic* logic = g_141581440;
    m_scores[0] = logic->GetScore(0);
    m_scores[1] = logic->GetScore(1);
    m_charging = 1;
    int winner = GetWinner(m_scores);
    m_action = winner ? 32 : 31;
    TtlBattleSystem* system = g_1415681c0;
    m_mob = system->m_mobs[winner ? 6 : 0];
    if (m_mob != nullptr) {
        if (Battle::Mob* other = system->m_mobs[winner ? 0 : 6]) {
            Battle::CameraManager* camera = Singleton<Battle::CameraManager>::GetInstancePtr();
            camera->SetCamera(2, Battle::CameraFixed(0));
            camera->Reset();
            camera->SetSubject(m_mob);
            Battle::PlayFigureAction(m_mob, m_action);
            m_mob->ChangeState(0);
            Battle::PlayFigureAction(other, 36);
            other->ChangeState(0);
        }
    }
    if (TtlBattleScene* scene = g_1415681c0->m_scene) {
        scene->m_minigame.Start(m_scores[0], m_scores[1]);
        Common::TtlCommonTimer* timer = Singleton<Common::TtlCommonTimer>::GetInstancePtr();
        timer->Reset();
        timer->SetDuration(5);
    }
    ResetSyncUnits();
    SetState(Battle::g_14157f0b0->IsConnected() ? &TtlBattleMinigame_1::StateSendReady
                                                : &TtlBattleMinigame_1::StateWaitHud);
}

void TtlBattleMinigame_1::StateSendReady() {
    float time = g_141581440->GetSyncTime();
    m_ready.SetTimeout(static_cast<int>(Common::GetRenderFrameRate() * time));
    m_ready.Start();
    Battle::RawPacketTTLReady packet;
    std::memset(&packet, 0, sizeof(packet));
    packet.m_type = Battle::RawPacketTTLReady::TYPE;
    packet.m_target = Battle::RawPacketTTL::TARGET_ALL;
    packet.m_session = static_cast<unsigned char>(Battle::NeNetworkManager::GetOwnSession());
    TtlBattleLogic* logic = g_141581440;
    packet.m_data.Set(2, logic->Func918710(), Singleton<TtlSystemLogicRandom>::GetInstancePtr()->GetSeed());
    m_ready.Send(packet);
    if (g_1415681c0 != nullptr && g_1415681c0->m_scene != nullptr) {
        g_1415681c0->m_scene->m_window.Open(7, 1);
    }
    SetState(&TtlBattleMinigame_1::StateWaitReady);
}

void TtlBattleMinigame_1::StateWaitReady() {
    m_ready.Update();
    if (!m_ready.IsFinished()) return;
    m_ready.Stop();
    if (g_1415681c0 != nullptr && g_1415681c0->m_scene != nullptr) {
        g_1415681c0->m_scene->m_window.Close(1);
    }
    SetState(&TtlBattleMinigame_1::StateWaitHud);
}

void TtlBattleMinigame_1::StateWaitHud() {
    TtlBattleLogic* logic = g_141581440;
    for (int team = 0; team <= 1; ++team) {
        TtlBattleSystem* system = g_1415681c0;
        for (int index : logic->GetTeam(team)->GetMobs()) {
            Battle::Mob* mob = system->GetMob(index);
            if (mob != nullptr && mob->vf65()) {
                mob->vf64(0);
                Func89FBB0(logic->GetFigure(index));
            }
        }
    }
    TtlBattleScene* scene = g_1415681c0->m_scene;
    if (scene != nullptr && scene->m_minigame.IsReady()) {
        if (IsTimingReached(6) && !g_141581440->Func918710()) {
            SetState(&TtlBattleMinigame_1::StateWaitFigures);
        } else {
            StateStartCharge();
        }
    }
}

void TtlBattleMinigame_1::StateWaitFigures() {
    int updates = GetPrevCount();
    if (IsWaitOver(updates, 6)) SetState(&TtlBattleMinigame_1::StateStartCharge);
}

void TtlBattleMinigame_1::StateStartCharge() {
    TtlBattleScene* scene = g_1415681c0->m_scene;
    if (scene == nullptr) return;
    Singleton<Common::TtlCommonTimer>::GetInstancePtr()->Start();
    scene->m_timer.Func894F80(1);
    scene->m_timer.Func894DA0(0);
    SetState(&TtlBattleMinigame_1::StateCharge);
}

void TtlBattleMinigame_1::StateCharge() {
    m_charge.Update();
    if (TtlBattleScene* scene = g_1415681c0->m_scene) {
        Battle::TtlBtlHudMiniGame& hud = scene->m_minigame;
        for (int team = 0; team < kTeamCount; ++team) {
            if (m_charge.IsStopped(team)) continue;
            Battle::TtlGaugeParam param;
            param.m_frame_count = m_frame_count;
            param.m_frame = static_cast<int>(m_charge.GetFrame()) % param.m_frame_count;
            for (int i = 0; i < Battle::TtlGaugeParam::kValueCount; ++i) {
                param.m_values[Battle::TtlGaugeParam::kValueCount - 1 - i] = m_charge.GetValue(team, i);
            }
            if (Battle::g_14157f0b0->IsConnected() && team == 1) param.m_remote = 1;
            hud.SetGauge(team, &param);
            if (!hud.IsStopping(team)) {
                if (m_charge.IsStopRequested(team) || (Func6195D0() && hud.Func889C80(0))) {
                    int rate = m_charge.GetRate(team);
                    int score = m_scores[team] * rate / 100;
                    hud.SetScore(team, score);
                    m_scores[team] = score;
                }
            } else if (hud.IsStopped(team)) {
                m_charge.Stop(team, -1);
                if (Battle::g_14157f0b0->IsConnected()) {
                    Singleton<Common::TtlCommonTimer>::GetInstancePtr()->Reset();
                    if (g_1415681c0->m_scene != nullptr) g_1415681c0->m_scene->m_timer.Func894C60(1);
                    m_remote_frame = GetPrevCount();
                    SetState(&TtlBattleMinigame_1::StateSendScore);
                    return;
                }
            }
        }
    }
    if (m_charge.IsAllStopped()) {
        Singleton<Common::TtlCommonTimer>::GetInstancePtr()->Reset();
        if (g_1415681c0->m_scene != nullptr) g_1415681c0->m_scene->m_timer.Func894C60(1);
        SetState(&TtlBattleMinigame_1::StateDecide);
    }
}

// Goes on moving the gauge of the other player until its score is known.
void TtlBattleMinigame_1::UpdateRemoteGauge() {
    m_charge.Update();
    ++m_remote_frame;
    if (TtlBattleScene* scene = g_1415681c0->m_scene) {
        Battle::TtlBtlHudMiniGame& hud = scene->m_minigame;
        Battle::TtlGaugeParam param;
        param.m_frame_count = m_frame_count;
        param.m_frame = m_remote_frame % m_frame_count;
        for (int i = 0; i < Battle::TtlGaugeParam::kValueCount; ++i) {
            param.m_values[Battle::TtlGaugeParam::kValueCount - 1 - i] = m_charge.GetValue(1, i);
        }
        param.m_remote = 1;
        hud.SetGauge(1, &param);
    }
}

void TtlBattleMinigame_1::StateSendScore() {
    UpdateRemoteGauge();
    float time = g_141581440->GetSyncTime();
    m_sync.SetTimeout(static_cast<int>(Common::GetRenderFrameRate() * time));
    m_sync.Start();
    Battle::RawPacketTTLEnergyCharge packet;
    std::memset(&packet, 0, sizeof(packet));
    packet.m_type = Battle::RawPacketTTLEnergyCharge::TYPE;
    packet.m_target = Battle::RawPacketTTL::TARGET_ALL;
    packet.m_session = static_cast<unsigned char>(Battle::NeNetworkManager::GetOwnSession());
    packet.m_score = m_scores[0];
    m_sync.Send(packet);
    SetState(&TtlBattleMinigame_1::StateWaitScore);
}

void TtlBattleMinigame_1::StateWaitScore() {
    UpdateRemoteGauge();
    m_sync.Update();
    if (m_sync.IsFinished()) {
        m_sync.Stop();
        SetState(&TtlBattleMinigame_1::StateReceiveScore);
    }
}

void TtlBattleMinigame_1::StateReceiveScore() {
    UpdateRemoteGauge();
    int session = Battle::NeNetworkManager::GetOwnSession();
    m_scores[1] = *m_sync.GetScore(session);
    if (g_1415681c0->m_scene != nullptr) g_1415681c0->m_scene->m_minigame.SetScore(1, m_scores[1]);
    SetState(&TtlBattleMinigame_1::StateWaitRemoteGauge);
}

void TtlBattleMinigame_1::StateWaitRemoteGauge() {
    UpdateRemoteGauge();
    TtlBattleScene* scene = g_1415681c0->m_scene;
    if (scene == nullptr || scene->m_minigame.IsStopped(1)) SetState(&TtlBattleMinigame_1::StateDecide);
}

void TtlBattleMinigame_1::StateDecide() {
    TtlBattleSystem* system = g_1415681c0;
    TtlBattleScene* scene = system->m_scene;
    if (scene == nullptr) return;
    Battle::TtlBtlHudMiniGame& hud = scene->m_minigame;
    if (!hud.IsFinished()) return;
    TtlBattleLogic* logic = g_141581440;
    int winner = GetWinner(m_scores);
    logic->SetWinner(winner);
    hud.ShowWinner(winner);
    m_charging = 0;
    m_action = -1;
    Battle::Mob* mob0 = system->GetMob(TtlBattleLogic::GetMobIndex(0));
    Battle::Mob* mob1 = system->GetMob(TtlBattleLogic::GetMobIndex(1));
    if (mob0 != nullptr && mob1 != nullptr) {
        Battle::Func8734E0(2, Battle::CameraFixed(0));
        Battle::Func873640(&Eva::EmMathConst::vW);
        Battle::Func873550(mob0);
        if (Battle::CameraManager* manager = Singleton<Battle::CameraManager>::GetInstancePtr()) {
            if (Battle::CameraMotion* camera = static_cast<Battle::CameraMotion*>(manager->GetSlot(2))) {
                Eva::EmVector center;
                center = GetTeamPosition(0);
                camera->SetCenter(&center);
            }
        }
        Battle::PlayFigureAction(mob0, 35);
        mob0->ChangeState(0);
        Battle::PlayFigureAction(mob1, 36);
        mob1->ChangeState(0);
        SetState(&TtlBattleMinigame_1::StateWaitWinner);
    }
}

void TtlBattleMinigame_1::StateWaitWinner() {
    TtlBattleScene* scene = g_1415681c0->m_scene;
    if (scene != nullptr && scene->m_minigame.IsWinnerShown()) SetState(&TtlBattleMinigame_1::StateHold);
}

void TtlBattleMinigame_1::StateHold() {
    if (static_cast<unsigned int>(GetPrevCount()) <= 120) return;
    if (TtlBattleScene* scene = g_1415681c0->m_scene) {
        scene->m_minigame.Close();
        SetState(&TtlBattleMinigame_1::StateCollect);
    }
}

void TtlBattleMinigame_1::StateCollect() {
    TtlBattleScene* scene = g_1415681c0->m_scene;
    if (scene == nullptr || scene->m_minigame.IsBusy()) return;
    CollectActions();
    if (m_first_actions.empty() && !m_second_actions.empty()) m_player.Func8A33D0();
    if (!m_first_actions.empty() || !m_second_actions.empty()) ShowActions(1, 0);
    SetState(&TtlBattleMinigame_1::StateNextAction);
}

// Asks for the actions that follow the minigame, by kind.
void TtlBattleMinigame_1::CollectActions() {
    m_first_actions.clear();
    m_second_actions.clear();
    std::deque<TtlEventAction> actions;
    g_141581440->CollectActions(2, &actions);
    for (const TtlEventAction& action : actions) {
        if (action.m_kind == 0) {
            m_first_actions.push_back(action);
        } else {
            m_second_actions.push_back(action);
        }
    }
}

void TtlBattleMinigame_1::StateNextAction() {
    if (!m_second_actions.empty()) {
        for (auto it = m_second_actions.begin(); it != m_second_actions.end();) {
            TtlBattleLogic* logic = g_141581440;
            TtlFigure* figure = logic->GetFigure(it->m_mob);
            if (figure->HasSkill(26)) {
                it = m_second_actions.erase(it);
            } else {
                ++it;
            }
        }
    }
    if (!m_first_actions.empty()) {
        SetState(&TtlBattleMinigame_1::StatePlayFirst);
    } else if (!m_second_actions.empty()) {
        SetState(&TtlBattleMinigame_1::StatePlaySecond);
    } else {
        g_141581440->Func91A5D0();
        ShowActions(0, 1);
        SetState(&TtlBattleMinigame_1::StateEnd);
    }
}

void TtlBattleMinigame_1::StatePlayFirst() {
    if (GetPrevCount() == 0) {
        const TtlEventAction& action = m_first_actions.front();
        int last = m_first_actions.size() == 1 && !m_second_actions.empty();
        m_player.Start(action, 2, 1, 0, last);
        return;
    }
    m_player.Update();
    if (m_player.IsFinished()) {
        m_first_actions.pop_front();
        SetState(&TtlBattleMinigame_1::StateNextAction);
    }
}

void TtlBattleMinigame_1::StatePlaySecond() {
    if (GetPrevCount() == 0) {
        m_player.Start(m_second_actions.front(), 2, 0, 0, 0);
        return;
    }
    m_player.Update();
    if (m_player.IsFinished()) {
        m_second_actions.pop_front();
        SetState(&TtlBattleMinigame_1::StateNextAction);
    }
}

void TtlBattleMinigame_1::StateEnd() {
    if (g_141581440 != nullptr) g_141581440->Func91AD20();
    m_finished = 1;
    SetState(nullptr);
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
