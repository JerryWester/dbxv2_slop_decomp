#pragma once
#include "Game/Event/IPhase.h"
#include "Game/Event/TtlBattleCommon.h"

namespace XG {
namespace Game {
namespace Event {

// Second minigame of the figure battles (vtables 0x141128530 and 0x141128568):
// the teams that may attack grow an energy ball. One of them can be drawn for
// a special attack, which goes off when its player presses the button in time.
// Online, the result goes to the other player. GUESS: the names of all states
// and members.
class TtlBattleMinigame_2 : public IPhase, public Common::Procedure::Single<TtlBattleMinigame_2> {
public:
    static IPhase* Create(int mode);  // 0x1408f2bb0

    TtlBattleMinigame_2()
        : m_finished(0), m_team(-1), m_input(0), m_time(1.0f), m_skip(0), m_frame(0), m_grow_step(GROW_WAIT) {
        SetState(nullptr);
    }
    virtual ~TtlBattleMinigame_2() {}
    virtual void Start();
    virtual void Update();
    virtual int IsFinished();    // folded: 0x1400b9190
    virtual void Finish();
    virtual int GetNextPhase();

private:
    void StateSendReady();     // 0x1408f48b0
    void StateWaitReady();     // 0x1408f4a50
    void StateBegin();         // 0x1408f4c90
    void StateWaitFigures();   // 0x1408f5050
    void StateShowActions();   // 0x1408f4760
    void StateGrow();          // 0x1408f31c0
    void StateGrown();         // 0x1408f36c0
    void StateDrawn();         // 0x1408f3040
    void StateCloseHud();      // 0x1408f3620
    void StateSelectSide();    // 0x1408f3880
    void StateStartInput();    // 0x1408f3910
    void StateBeginInput();    // 0x1408f3a20
    void StateInput();         // 0x1408f3a80
    void StateInputDone();     // 0x1408f3b40
    void StateSendInput();     // 0x1408f3be0
    void StateWaitSent();      // 0x1408f3cf0
    void StateDecide();        // 0x1408f3d90
    void StateStartRemote();   // 0x1408f3e00
    void StateWaitRemoteHud(); // 0x1408f3e80
    void StateRequestInput();  // 0x1408f3f00
    void StateReceiveInput();  // 0x1408f3fa0
    void StateRemoteDone();    // 0x1408f4080
    void StateAttack();        // 0x1408f40e0
    void StateNoAttack();      // 0x1408f46f0
    void StateEnd();           // 0x1408f37c0

    void CollectTeams();        // 0x1408f5150
    void SendInput(int input);  // 0x1408f2dd0
    int ReceiveInput(int* input);  // 0x1408f2e80

    enum GrowStep { GROW_WAIT, GROW_RUN };

    int m_finished;                          // +0x050
    std::deque<int> m_teams;                 // +0x058 teams with an energy ball
    int m_team;                              // +0x080 the team that was drawn, or -1
    int m_input;                             // +0x084 the button was pressed in time
    Battle::NdSyncUnitTTLReady m_ready;      // +0x088
    Battle::NdSyncUnitTTLGenkiDama m_sync;   // +0x110
    float m_time;                            // +0x180
    int m_skip;                              // +0x184
    unsigned int m_frame;                    // +0x188
    int m_grow_step;                         // +0x18c GrowStep
};
static_assert(sizeof(TtlBattleMinigame_2) == 0x190, "phase allocation");

}  // namespace Event
}  // namespace Game
}  // namespace XG
