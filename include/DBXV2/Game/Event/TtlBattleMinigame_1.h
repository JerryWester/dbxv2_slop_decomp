#pragma once
#include "Game/Event/IPhase.h"
#include "Game/Event/TtlBattleCommon.h"

namespace XG {
namespace Game {
namespace Event {

// The numbers of the energy gauges of both players. GUESS: all names.
class TtlEnergyCharge {
public:
    TtlEnergyCharge();  // 0x1409526f0

    int GetRate(int team);              // 0x1409529a0, percent
    float GetFrame();                   // 0x1409529f0
    int GetValue(int team, int index);  // 0x140952a00
    void Start(int unk0, unsigned int frames);  // 0x140952a50
    int IsAllStopped();                 // 0x140952c50
    int IsStopRequested(int team);      // 0x140952c80
    int IsStopped(int team);            // 0x140952cf0
    void Stop(int team, int unk1);      // 0x140952d20
    void Update();                      // 0x140952dd0

private:
    int m_unk00[27];
};

// First minigame of the figure battles (vtables 0x1411283e0 and 0x141128418):
// both players stop a moving energy gauge, and the better hit wins the
// exchange. Online, the score goes to the other player. GUESS: the names of
// all states and members.
class TtlBattleMinigame_1 : public IPhase, public Common::Procedure::Single<TtlBattleMinigame_1> {
public:
    static IPhase* Create(int mode);  // 0x1408f0b00

    TtlBattleMinigame_1();
    virtual ~TtlBattleMinigame_1() {}
    virtual void Start();
    virtual void Update();
    virtual int IsFinished();    // folded: 0x1400b9190
    virtual void Finish();
    virtual int GetNextPhase();  // folded: 0x1401ffa10, returns 15

private:
    void StateBegin();             // 0x1408f0c70
    void StateSendReady();         // 0x1408f18d0
    void StateWaitReady();         // 0x1408f1a50
    void StateWaitHud();           // 0x1408f1da0
    void StateWaitFigures();       // 0x1408f2380
    void StateStartCharge();       // 0x1408f2100
    void StateCharge();            // 0x1408f1230
    void StateSendScore();         // 0x1408f1600
    void StateWaitScore();         // 0x1408f16f0
    void StateReceiveScore();      // 0x1408f14e0
    void StateWaitRemoteGauge();   // 0x1408f1580
    void StateDecide();            // 0x1408f0fc0
    void StateWaitWinner();        // 0x1408f1f30
    void StateHold();              // 0x1408f1fb0
    void StateCollect();           // 0x1408f2030
    void StateNextAction();        // 0x1408f21a0
    void StatePlayFirst();         // 0x1408f1c90
    void StatePlaySecond();        // 0x1408f0ed0
    void StateEnd();               // 0x1408f11c0

    void UpdateRemoteGauge();      // 0x1408f2690
    void CollectActions();         // 0x1408f0870

    enum { kTeamCount = 2 };

    int m_finished;                              // +0x050
    int m_charging;                              // +0x054
    int m_action;                                // +0x058 action of the figure in view, or -1
    Battle::Mob* m_mob;                          // +0x060 the figure in view
    int m_scores[kTeamCount];                    // +0x068
    int m_unk070;                                // +0x070
    int m_frame_count;                           // +0x074
    int m_remote_frame;                          // +0x078
    TtlEnergyCharge m_charge;                    // +0x07c
    Battle::NdSyncUnitTTLReady m_ready;          // +0x0e8
    Battle::NdSyncUnitTTLEnergyCharge m_sync;    // +0x170
    std::deque<TtlEventAction> m_first_actions;   // +0x1e0
    std::deque<TtlEventAction> m_second_actions;  // +0x208
    TtlEventPlayer m_player;                     // +0x230
};
static_assert(sizeof(TtlBattleMinigame_1) == 0x2b0, "phase allocation");

}  // namespace Event
}  // namespace Game
}  // namespace XG
