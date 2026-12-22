#pragma once
#include "Game/Battle/CameraBase.h"
#include <stddef.h>

namespace XG { namespace Game { namespace Battle {

// Camera at the eyes of a mob, for looking through the scouter. It turns to what
// the mob looks at; without a target the pad and the mouse turn it.
// vfNN names give the vtable slot. Names of the other members are GUESSES.
class CameraScouter : public CameraBase {
public:
    CameraScouter();
    virtual ~CameraScouter() {}
    virtual void vf01() override;
    virtual void vf02(float dt, unsigned __int64 pad, void* arg3) override;
    virtual void vf03(unsigned __int64 pad) override;
    virtual void vf22(const Eva::EmVector* position, const Eva::EmVector* interest) override;
    virtual void vf26(int underGround) override;

    void SetFilterFlag(int flag);                     // 0x1400b5dd0
    void SetFilter(int filter);                       // 0x1400b6150
    void SetSubject(Mob* mob);                        // 0x1400b5fd0
    int UpdateTarget();                               // 0x1400b6280
    void GetTargetPosition(Eva::EmVector* position);  // 0x1400b6460
    void LimitPitch(Eva::EmQuat* turn);               // 0x1400b6560
    void UpdateFilter();                              // 0x1400b6920
    void UpdateUnderGround(int unused);               // 0x1400b6b00
    void UpdateFreeLook(const struct CameraStick* stick);  // 0x1400b6da0
    void FollowTarget();                              // 0x1400b70f0

    enum FilterState {
        FILTER_NONE = -1,
        FILTER_OFF = 0,
        FILTER_SCOUTER = 1,  // filter 0x104: also depends on the fog and the ground
        FILTER_OTHER = 2,
    };

    Mob* m_subject3a0;
    const void* m_target3a8;            // a mob or one of the objects a mob can look at
    Eva::EmVector m_position3b0;
    Eva::EmVector m_targetPosition3c0;
    Eva::EmVector m_interest3d0;        // follows the target's position
    Eva::EmVector m_eyeOffset3e0;       // from the bone of the head
    Eva::EmVector m_direction3f0;
    Eva::EmVector m_up400;
    Eva::EmVector m_stickRate410;
    float m_turnRate420;
    float m_pitchLimit424;              // smallest angle to the up vector, in degrees
    float m_inputRate428;
    int m_filter42c;                    // screen filter to show, or -1
    int m_lastFilter430;
    int m_filterState434;               // FilterState
    int m_filterFlag438;                // adds 0x8000 to the filter's parts
};
static_assert(offsetof(CameraScouter, m_subject3a0) == 0x3a0, "CameraScouter subject");
static_assert(offsetof(CameraScouter, m_position3b0) == 0x3b0, "CameraScouter position");
static_assert(offsetof(CameraScouter, m_direction3f0) == 0x3f0, "CameraScouter direction");
static_assert(offsetof(CameraScouter, m_filterFlag438) == 0x438, "CameraScouter last field");
}}}
