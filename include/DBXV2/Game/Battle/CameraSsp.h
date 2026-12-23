#pragma once
#include "Game/Battle/CameraBase.h"
#include <stddef.h>
#include <vector>

namespace XG { namespace Game { namespace Battle {

// Camera of an Ssp attack. Plays one of three sequences of steps around the
// attacker and its target. vfNN names give the vtable slot. Names of the other
// members are GUESSES. Times are in frames of 1/60 s, in 16.16 fixed point
// unless noted.
class CameraSsp : public CameraBase {
public:
    struct Step {
        Step(int kind, int length) : kind00(kind), length04(length), flags08(0) {}
        Step(const Step& other) : kind00(other.kind00), length04(other.length04), flags08(other.flags08) {}
        int kind00;    // StepKind
        int length04;  // part of the whole duration
        int flags08;   // 1: goes on to the target of the target
    };
    enum StepKind {
        STEP_TURN_TO_TARGET = 0,     // from the camera before, by time
        STEP_BLEND_TO_TARGET = 1,    // the same, by the share of the step
        STEP_PASS_BEHIND = 2,        // along the members, seen from behind
        STEP_TURN_AROUND_FAST = 3,   // 7.5 degrees per frame
        STEP_PASS_ASIDE = 4,         // along the members, seen at an angle
        STEP_TURN_AROUND_SLOW = 5,   // 3.6 degrees per frame
        STEP_LOOK_AT_TARGET = 6,
    };
    struct StartParam {
        StartParam() : m_sequence00(0), m_subject08(nullptr), m_target10(nullptr), m_duration18(0), m_value1c(0) {}
        int m_sequence00;
        Mob* m_subject08;
        Mob* m_target10;
        int m_duration18;  // whole frames
        int m_value1c;
    };

    CameraSsp();
    virtual ~CameraSsp() {}
    virtual void vf01() override;
    virtual void vf02(float dt, unsigned __int64 pad, void* arg3) override;
    virtual int vf25() override;  // 0x1400b7990

    void Stop(int sequence);              // 0x1400b7970
    void Start(const StartParam* param);  // 0x1400b7a20
    void UpdateUnderGround();             // 0x1400b86d0

    int m_sequence3a0;
    unsigned int m_step3a4;
    int m_time3a8;                      // in the step
    int m_duration3ac;                  // whole frames
    Mob* m_subject3b0;
    Mob* m_target3b8;
    float m_progress3c0;                // of the step, 0 to 1
    int m_value3c4;
    Eva::EmVector m_startPosition3d0;   // of the camera shown before
    Eva::EmVector m_startInterest3e0;
    std::vector<Step> m_steps3f0[3];

private:
    int GetStepDuration(const std::vector<Step>& steps) const;
};
static_assert(offsetof(CameraSsp, m_subject3b0) == 0x3b0, "CameraSsp subject");
static_assert(offsetof(CameraSsp, m_startPosition3d0) == 0x3d0, "CameraSsp start");
static_assert(offsetof(CameraSsp, m_steps3f0) == 0x3f0, "CameraSsp steps");
}}}
