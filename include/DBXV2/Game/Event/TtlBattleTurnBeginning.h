#pragma once
#include <deque>
#include <list>
#include "Game/Event/IPhase.h"
#include "Game/Event/TtlBattleCommon.h"

namespace XG {
namespace Game {
namespace Event {

// First part of a turn of the figure battles (vtables 0x141128c80 and
// 0x141128cb8): announces the turn, plays the actions that take place at its
// beginning and shows an effect for some of the teams.
// GUESS: the names of all states and members.
class TtlBattleTurnBeginning : public IPhase, public Common::Procedure::Single<TtlBattleTurnBeginning> {
public:
    static IPhase* Create(int mode);  // 0x1408fdb30

    TtlBattleTurnBeginning();
    virtual ~TtlBattleTurnBeginning() {}
    virtual void Start();
    virtual void Update();       // folded: 0x1408ead10
    virtual int IsFinished();    // folded: 0x1400b9190
    virtual void Finish();       // also used by TtlBattleTurnEnding
    virtual int GetNextPhase();  // folded: 0x140229430

private:
    void End();                 // 0x1408fdcf0, also used by TtlBattleTurnEnding
    void StateFadeIn();         // 0x1408fdfd0
    void StateAnnounce();       // 0x1408fdda0
    void StateAnnounceTurn();   // 0x1408fe4e0
    void StateHint();           // 0x1408fdf40
    void StateWait();           // 0x1408fe600
    void StateWaitActions();    // 0x1408fe670
    void StateBeginActions();   // 0x1408fe160
    void StateNextAction();     // 0x1408fe1a0
    void StateFirstActions();   // 0x1408fe050
    void StateSecondActions();  // 0x1408fde50
    void StateAnnounceTeams();  // 0x1408fe720
    void StateNextTeam();       // 0x1408fe7e0
    void StateTeam();           // 0x1408fe850
    void StateTeamsEnd();       // 0x1408fea00
    void StateWaitEnd();        // 0x1408fe6e0

    int m_finished;                               // +0x050
    std::deque<TtlEventAction> m_first_actions;   // +0x058 those of kind 0
    std::deque<TtlEventAction> m_second_actions;  // +0x080 all others
    TtlEventPlayer m_player;                      // +0x0a8
    std::list<int> m_teams;                       // +0x128 teams that get the effect
};
static_assert(sizeof(TtlBattleTurnBeginning) == 0x138, "phase allocation");

}  // namespace Event
}  // namespace Game
}  // namespace XG
