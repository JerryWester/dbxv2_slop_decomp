#pragma once
#include "Game/Battle/IDemo.h"

namespace XG { namespace Game { namespace Battle {

// RTTI .?AVDemoBegining : IDemo (sic), vtable dat_140f81c10 (20 slots). The
// battle intro: places both teams, plays the intro motion, then shows the
// "Ready" and "Go" HUD before handing control to the players. Each step k has
// its own Enter/Execute/Leave in vtable slots 5 + 3k, 6 + 3k and 7 + 3k.
// 0x38 bytes. GUESS: member names.
class DemoBegining : public IDemo {
public:
    enum StepId {
        kWait,   // 0
        kMain,   // 1
        kReady,  // 2
        kGo,     // 3
        kEnd,    // 4
        kStepCount
    };

    static DemoBegining* Create();  // 0x14017c590

    DemoBegining();  // inlined into Create
    virtual ~DemoBegining() {}
    virtual void Enter(int step);               // 0x14017c680
    virtual void Execute(int step, float time); // 0x14017c890
    virtual void Leave(int step);               // 0x14017c610
    virtual void Start();                       // 0x14017c600 (ICF DemoLoading::Start)

    // Step handlers. Empty ones fold into 0x14001f580.
    virtual void EnterWait() {}
    virtual void ExecuteWait(float time) {}
    virtual void LeaveWait() {}
    virtual void EnterMain();                   // 0x14017c820
    virtual void ExecuteMain(float time);       // 0x14017c8e0
    virtual void LeaveMain() {}
    virtual void EnterReady();                  // 0x14017c830
    virtual void ExecuteReady(float time);      // 0x14017cab0
    virtual void LeaveReady();                  // 0x14017c660
    virtual void EnterGo();                     // 0x14017c7c0
    virtual void ExecuteGo(float time) {}
    virtual void LeaveGo();                     // ICF 0x14017c660
    virtual void EnterEnd();                    // 0x14017c6c0
    virtual void ExecuteEnd(float time) {}
    virtual void LeaveEnd() {}

private:
    void InitPositions();  // 0x14017cb30
    void UpdateMain();     // 0x14017ce70

    int m_started28;      // the intro motion was started
    float m_delay2c;      // time before the intro motion starts
    int m_reset30;        // the character parts still need a reset
    int m_camera34;       // a special-camera character is the local player
};

}}}  // namespace XG::Game::Battle
