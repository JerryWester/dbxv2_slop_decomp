#pragma once

namespace XG { namespace Game { namespace Battle {

// RTTI .?AVIDemo: vtable dat_140f81ac8 (5 slots). Base of the battle demo
// sequencers (DemoBegining, DemoLoading, DemoResult). A demo walks a static
// step table: each step runs until the demo time passes its time limit (a
// negative limit waits for SetNext), then moves to its next step. 0x28 bytes.
// GUESS: member names.
class IDemo {
public:
    // One row of a derived class's step table (.rdata, 0x10 bytes).
    struct Step {
        float m_time;        // time limit; < 0 waits for SetNext
        int m_next;          // step to enter when the time runs out
        const char* m_name;  // debug name ("FadeIn", "Evaluate", ...)
    };

    IDemo();           // 0x14017c3e0
    virtual ~IDemo();  // 0x14017c410 (deleting wrapper 0x14017c420)
    virtual void Enter(int step) {}               // ICF 0x14001f580
    virtual void Execute(int step, float time) {} // ICF 0x14001f580
    virtual void Leave(int step) {}               // ICF 0x14001f580
    virtual void Start() = 0;

    void SetNext(int step);  // 0x14017c460
    float GetTime();         // 0x14017c470
    int IsEnd();             // 0x14017c480
    void Update(float time); // 0x14017c490

protected:
    const Step* m_steps08;
    int m_count10;
    int m_step14;            // current step, -1 before the first
    int m_next18;            // pending step, -1 when none
    union {
        unsigned int m_flags1c;
        struct {
            bool m_end : 1;  // set by the last step
        };
    };
    float m_time20;          // time spent in the current step
    float m_carry24;         // overshoot carried into the next step
};

}}}  // namespace XG::Game::Battle
