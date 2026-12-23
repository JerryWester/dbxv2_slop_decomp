#pragma once
#include "Game/Event/IPhase.h"
#include "Game/Event/TtlBattleCommon.h"

namespace XG {
namespace Game {
namespace Event {

// End of a figure battle (vtables 0x141127e38 and 0x141127e70): the result is
// announced, the figure of the player poses for two seconds and the screen
// fades to black. GUESS: the names of all states and members.
class TtlBattleFinish : public IPhase, public Common::Procedure::Single<TtlBattleFinish> {
public:
    static IPhase* Create(int mode);  // 0x1408eae80

    TtlBattleFinish() : m_finished(0), m_result(0), m_show_decision(0) { SetState(nullptr); }
    virtual ~TtlBattleFinish();
    virtual void Start();        // 0x1408eb420, not read (network)
    virtual void Update();       // folded: 0x1408ead10
    virtual int IsFinished();    // folded: 0x1400b9190
    virtual void Finish();
    virtual int GetNextPhase();

private:
    void StateFadeIn();         // 0x1408eb090
    void StateDecision();       // 0x1408eb1a0
    void StateResult();         // 0x1408eb340
    void StateWaitAnnounce();   // 0x1408eb010
    void StatePose();           // 0x1408eb250
    void StateFadeOut();        // 0x1408eb110, not read (calls into TtlBattleNetUserListMenu)

    int m_finished;       // +0x50
    int m_result;         // +0x54 selects one of two announcements, sounds and poses
    int m_show_decision;  // +0x58 whether another announcement comes before the result
};
static_assert(sizeof(TtlBattleFinish) == 0x60, "phase allocation");

}  // namespace Event
}  // namespace Game
}  // namespace XG
