#pragma once
#include "Game/Battle/IDemo.h"

namespace XG { namespace Game { namespace Battle {

// RTTI .?AVDemoLoading : IDemo, vtable dat_140f81dc8 (17 slots). The loading
// wait before a battle: Main waits for an outside SetNext(kComplete), then
// Complete runs for 0.2 s and End marks the demo finished. Each step k has its
// own Enter/Execute/Leave in vtable slots 5 + 3k, 6 + 3k and 7 + 3k; all are
// empty except EnterEnd. 0x28 bytes.
class DemoLoading : public IDemo {
public:
    enum StepId {
        kWait,      // 0
        kMain,      // 1
        kComplete,  // 2
        kEnd,       // 3
        kStepCount
    };

    static DemoLoading* Create();  // 0x14017d180

    DemoLoading();  // inlined into Create
    virtual ~DemoLoading() {}
    virtual void Enter(int step);               // 0x14017d230
    virtual void Execute(int step, float time); // 0x14017d270
    virtual void Leave(int step);               // 0x14017d1f0
    virtual void Start() { m_next18 = kMain; }  // ICF DemoBegining::Start 0x14017c600

    // Step handlers. Empty ones fold into 0x14001f580.
    virtual void EnterWait() {}
    virtual void ExecuteWait(float time) {}
    virtual void LeaveWait() {}
    virtual void EnterMain() {}
    virtual void ExecuteMain(float time) {}
    virtual void LeaveMain() {}
    virtual void EnterComplete() {}
    virtual void ExecuteComplete(float time) {}
    virtual void LeaveComplete() {}
    virtual void EnterEnd();                    // 0x14017d260
    virtual void ExecuteEnd(float time) {}
    virtual void LeaveEnd() {}
};

}}}  // namespace XG::Game::Battle
