#pragma once
#include "Game/Event/IPhase.h"
#include "Game/Event/TtlBattleCommon.h"

namespace XG {
namespace Game {
namespace Event {

// Second part of the setup of a figure battle (vtables 0x141128028 and
// 0x141128060): online, waits until all sides are ready.
// GUESS: the names of all states and members.
class TtlBattleInitAfter : public IPhase, public Common::Procedure::Single<TtlBattleInitAfter> {
public:
    static IPhase* Create(int mode);  // 0x1408ecb60

    TtlBattleInitAfter() : m_finished(0) {}
    virtual ~TtlBattleInitAfter() {}
    virtual void Start();
    virtual void Update();       // folded: 0x1408ead10
    virtual int IsFinished();    // folded: 0x1400b9190
    virtual void Finish();       // folded: 0x14001f580, empty
    virtual int GetNextPhase();  // folded: 0x140206e30, returns 18

private:
    void StateBegin();      // 0x1408ecf40
    void StateSendReady();  // 0x1408ecc60
    void StateWaitReady();  // 0x1408ecd30
    void StateEnd();        // 0x1408ecc50

    int m_finished;                      // +0x50
    Battle::NdSyncUnitTTLReady m_ready;  // +0x58
};
static_assert(sizeof(TtlBattleInitAfter) == 0xe0, "phase allocation");

}  // namespace Event
}  // namespace Game
}  // namespace XG
