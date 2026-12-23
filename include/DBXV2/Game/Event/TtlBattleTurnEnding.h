#pragma once
#include <deque>
#include <vector>
#include "Game/Event/IPhase.h"
#include "Game/Event/TtlBattleCommon.h"

namespace XG {
namespace Game {
namespace Event {

// Last part of a turn of the figure battles (vtables 0x141128d88 and
// 0x141128dc0): takes the beaten figures off the field and plays the actions
// that take place at the end of the turn.
// GUESS: the names of all states and members.
class TtlBattleTurnEnding : public IPhase, public Common::Procedure::Single<TtlBattleTurnEnding> {
public:
    static IPhase* Create(int mode);  // 0x1408ff2b0

    TtlBattleTurnEnding();
    virtual ~TtlBattleTurnEnding() {}
    virtual void Start();
    virtual void Update();       // folded: 0x1408ead10
    virtual int IsFinished();    // folded: 0x1400b9190
    virtual void Finish();       // folded: 0x1408fdd50
    virtual int GetNextPhase();

private:
    void End();                 // folded: 0x1408fdcf0
    void CollectActions();      // 0x1408ff020
    void StateFadeIn();         // 0x1408ff7f0
    void StateRemoveFigures();  // 0x1408ff570
    void StateBeginActions();   // 0x1408ffbc0
    void StateNextAction();     // 0x1408ffc00
    void StateFirstActions();   // 0x1408ffab0
    void StateSecondActions();  // 0x1408ff480
    void StateActionsEnd();     // 0x1408ff920
    void StateAnnounce();       // 0x1408ffa70

    int m_finished;                               // +0x050
    std::vector<int> m_removed;                   // +0x058 the figures that leave the field
    std::deque<TtlEventAction> m_first_actions;   // +0x070 those of kind 0
    std::deque<TtlEventAction> m_second_actions;  // +0x098 all others
    TtlEventPlayer m_player;                      // +0x0c0
    int m_acted;                                  // +0x140 whether an action was played
};
static_assert(sizeof(TtlBattleTurnEnding) == 0x148, "phase allocation");

}  // namespace Event
}  // namespace Game
}  // namespace XG
