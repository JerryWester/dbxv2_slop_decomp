#pragma once
#include "Game/Common/Procedure/Single.h"
#include "Game/Event/IPhase.h"

namespace XG {
namespace Game {
namespace Menu {
class LoadNormal;
}

namespace Event {

// Prepares a quest of the figure battle behind a loading screen (vtables
// 0x141129b30 and 0x141129ba0): empties the battle, waits for the members of
// the quest, sets the stage and starts the loading steps of the quest one
// after the other. GUESS: the names of all states and members.
class TtlQuestInitialize : public IPhase, public Common::Procedure::Single<TtlQuestInitialize> {
public:
    static IPhase* Create(int mode);  // 0x140904130

    TtlQuestInitialize() : m_step(STEP_NONE), m_finished(0), m_load(nullptr) {}
    virtual ~TtlQuestInitialize() { Release(); }  // deleting 0x140904080
    virtual void Start();                         // 0x140904670
    virtual void Update();                        // 0x140904770
    virtual int IsFinished();                     // folded: 0x1402df4a0
    virtual void Finish();                        // 0x140904220
    virtual int GetNextPhase();                   // folded: 0x1402041d0
    virtual void StateClear();                    // 0x1409045c0 [6]
    virtual void StateWaitCasts();                // 0x1409044d0 [7]
    virtual void StateStage();                    // 0x140904270 [8]
    virtual void vf09();                          // 0x140904310 [9], not read: its calls reach the save system
    virtual void StateObjects();                  // 0x140904400 [10]
    virtual void StateResources();                // 0x140904440 [11]
    virtual void StateManager();                  // 0x140904480 [12]

private:
    enum Step {
        STEP_NONE = -1,
        STEP_CLEAR,
        STEP_WAIT_CASTS,
        STEP_2,
        STEP_STAGE,
        STEP_OBJECTS,
        STEP_RESOURCES,
        STEP_MANAGER,
        STEP_CLOSE
    };

    void Release();

    int m_step;                // +0x50 Step
    int m_finished;            // +0x54
    Menu::LoadNormal* m_load;  // +0x58 the loading screen
};
static_assert(sizeof(TtlQuestInitialize) == 0x60, "phase allocation");

}  // namespace Event
}  // namespace Game
}  // namespace XG
