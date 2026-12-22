#pragma once
#include "Game/Common/FrameTiming.h"
#include "Game/Event/IPhase.h"
#include "Game/Menu/Load.h"

namespace XG {
namespace Game {
namespace Event {

// View of the menu service. GUESS: name.
struct TtlMenuService {
    void Func668BC0();  // 0x140668bc0
};
extern TtlMenuService* g_1415681d0;

// Main phase of the figure battles (vtable 0x141129ef8). It goes through three
// steps, each with a method that enters it and one that updates it: load the
// battle, wait for the loading screen to leave, run the battle. GUESS: member
// and method names.
class TtlPhaseMain : public IPhase {
public:
    // Deleting destructor: 0x140905240. cl emits it with the constructor, which
    // is only known from Create (0x1409052d0, not written).
    virtual ~TtlPhaseMain() {
        Common::SetFrameDeltaScale(1.0f);
        g_1415681d0->Func668BC0();
        if (m_load != nullptr) {
            delete m_load;
            m_load = nullptr;
        }
    }
    virtual void Start();       // 0x140905750: uses the save system, not written
    virtual void Update();      // 0x140905c90: uses the save system, not written
    virtual int IsFinished();   // folded: 0x14038fff0
    virtual void Finish();      // 0x140905390: uses the save system, not written
    virtual int GetNextPhase();
    virtual void vf06();                     // folded: 0x140391070
    virtual void EnterLoad();                // 0x140905fd0: not written
    virtual void UpdateLoad(float delta);    // 0x140906330
    virtual void EnterOpen();                // 0x140905f50
    virtual void UpdateOpen(float delta);    // 0x140906200
    virtual void EnterBattle();              // 0x140905e30: uses the save system, not written
    virtual void UpdateBattle(float delta);  // 0x1409060f0: not written

private:
    enum Flag { FLAG_OPENED = 1 };
    enum Step { STEP_OPEN = 3 };
    enum Result { RESULT_2 = 2, RESULT_3, RESULT_4 };

    void Func906500(float delta);  // 0x140906500

    unsigned int m_flags;       // +0x08 Flag
    int m_step;                 // +0x0c Step
    int m_result;               // +0x10 Result
    int m_unk14;                // +0x14
    void* m_unk18;              // +0x18
    Menu::Load* m_load;         // +0x20 the loading screen
    unsigned char m_unk28[20];  // +0x28
    int m_errors_stopped;       // +0x3c the watch for network errors was ended
};

}  // namespace Event
}  // namespace Game
}  // namespace XG
