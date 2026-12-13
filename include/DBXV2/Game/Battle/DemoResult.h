#pragma once
#include "Game/Battle/IDemo.h"

namespace XG { namespace Game { namespace Battle {

// RTTI .?AVDemoResult : IDemo, vtable dat_140f82220 (38 slots). The battle
// end sequence: KO, slow motion, fade out, transformation wait, fade in,
// result camera, evaluation. Each step k has its own Enter/Execute/Leave in
// vtable slots 5 + 3k, 6 + 3k and 7 + 3k; the IDemo handlers dispatch to them.
// Created by Event::BattleNormal. 0x3b0 bytes. GUESS: member names.
class DemoResult : public IDemo {
public:
    enum StepId {
        kWait,         // 0
        kKo,           // 1
        kKoStop,       // 2
        kKoSlow,       // 3
        kFadeOut,      // 4
        kHenshinWait,  // 5
        kFadeWait,     // 6
        kFadeIn,       // 7
        kMain,         // 8
        kEvaluate,     // 9
        kEnd,          // 10
        kStepCount
    };

    static DemoResult* Create();  // 0x14017d440

    DemoResult();  // inlined into Create
    virtual ~DemoResult() {}
    virtual void Enter(int step);               // 0x14017d740
    virtual void Execute(int step, float time); // 0x14017e040
    virtual void Leave(int step);               // 0x14017d550
    virtual void Start();                       // 0x14017d4d0

    // Step handlers. Empty ones fold into 0x14001f580.
    virtual void EnterWait() {}
    virtual void ExecuteWait(float time) {}
    virtual void LeaveWait() {}
    virtual void EnterKo();                        // 0x14017df60
    virtual void ExecuteKo(float time);            // 0x14017e180
    virtual void LeaveKo() {}
    virtual void EnterKoStop();                    // 0x14017e010
    virtual void ExecuteKoStop(float time) {}
    virtual void LeaveKoStop();                    // 0x14017d690
    virtual void EnterKoSlow();                    // 0x14017df80
    virtual void ExecuteKoSlow(float time) {}
    virtual void LeaveKoSlow();                    // 0x14017d680
    virtual void EnterFadeOut();                   // 0x14017db50
    virtual void ExecuteFadeOut(float time) {}
    virtual void LeaveFadeOut();                   // 0x14017d620
    virtual void EnterHenshinWait() {}
    virtual void ExecuteHenshinWait(float time) {}
    virtual void LeaveHenshinWait() {}
    virtual void EnterFadeWait();                  // 0x14017dba0
    virtual void ExecuteFadeWait(float time) {}
    virtual void LeaveFadeWait();                  // 0x14017d650
    virtual void EnterFadeIn();                    // 0x14017db00
    virtual void ExecuteFadeIn(float time) {}
    virtual void LeaveFadeIn() {}
    virtual void EnterMain() {}
    virtual void ExecuteMain(float time);          // 0x14017e220
    virtual void LeaveMain();                      // 0x14017d6e0
    virtual void EnterEvaluate();                  // 0x14017d880
    virtual void ExecuteEvaluate(float time);      // 0x14017e110
    virtual void LeaveEvaluate();                  // 0x14017d600
    virtual void EnterEnd();                       // 0x14017d7f0
    virtual void ExecuteEnd(float time) {}
    virtual void LeaveEnd() {}

    void SetType(int type);  // 0x14017d4c0 (ICF with other +0x28 setters)

private:
    void PlaceTeams();       // 0x14017e550
    void PlaceForResult();   // 0x14017e970
    void SetResultCamera();  // 0x14017f190

    int m_type28;  // result kind (0..5); 2 and 5 force the lose/win poses
    int m_unk2c;
    unsigned char m_work30[0x380];
};

}}}  // namespace XG::Game::Battle
