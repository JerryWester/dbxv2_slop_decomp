#pragma once
#include "Game/Battle/CameraBase.h"
#include <stddef.h>

namespace XG { namespace Game { namespace Battle {
struct CameraSkillData;

// A second camera behind a fighter, without the player's input and the scenes
// of CameraDefault. It can change over to look from the target instead. vfNN
// gives the vtable slot; the names of the other methods and fields are GUESSES.
class CameraLocal : public CameraBase {
public:
    // Bits of m_flags514; what sets the last three has not been read.
    enum Flag {
        kAvoidWalls = 1,       // turns around the subject if something is in between
        kSwapIfBlocked = 2,    // no free angle: look from the target
        kSwapInThrow = 4,      // the target throws: look from the nearer one
        kFollowState32 = 8,    // look from the one in state 32
        kWatchState32 = 0x10,  // the target in state 32: look right at it
    };

    CameraLocal();                                    // 0x1400af9e0
    ~CameraLocal() override;
    void vf01() override;                             // 0x1400afea0
    void vf02(float dt, unsigned __int64 pad, void* view) override;  // 0x1400b0680
    void vf03(unsigned __int64 arg) override;         // 0x1400afda0
    void vf22(const Eva::EmVector* from, const Eva::EmVector* to) override;  // 0x1400b0570
    void vf23(const Eva::EmVector* from) override;    // 0x1400b00c0
    void vf26(int value) override;                    // 0x1400b0410

    void ShakePad(Mob* mob, int effect, float time, int flags);  // 0x1400b0370
    void SetTarget(const void* target);               // 0x1400b0670
    void SetSubject(Mob* mob);                        // 0x1400b0430
    void UpdateBlends();                              // 0x1400b0990
    void StopEffects();                               // 0x1400b0b40
    int UpdateSwap();                                 // 0x1400b0e90
    int UpdateTarget();                               // 0x1400b1090
    float GetAngleLimit(float t);                     // 0x1400b1320
    float GetPitchLimit();                            // 0x1400b1390
    float GetInterestRate();                          // 0x1400b1410
    Mob* GetTarget();                                 // 0x1400b1470
    void GetTargetPosition(Eva::EmVector* out, Mob* mob);  // 0x1400b14e0
    int IsTargetNear();                               // 0x1400b1620
    int IsAnyThrowing();                              // 0x1400b16f0
    void KeepOutOfWalls(float dt);                    // 0x1400b17e0
    float LimitPitch(Eva::EmVector* dir);             // 0x1400b1d50
    void KeepAboveGround();                           // 0x1400b2190
    void UpdateUnderGround();                         // 0x1400b2260
    void UpdateAngle(float dt);                       // 0x1400b2620
    void UpdatePosition(float dt);                    // 0x1400b2ee0
    void UpdateDirection(float dt);                   // 0x1400b3640
    void UpdateHover();                               // 0x1400b3a90
    float GetTurnRate(float dt);                      // same code as CameraDefault's, 0x1400a47e0

    float GetFovDegrees();                            // inlined into vf02
    float GetHeightOffset();                          // inlined into UpdatePosition
    float GetDistanceRate();                          // the same
    __forceinline void ResetTarget();                            // inlined

    Mob* m_subject3a0;
    const void* m_target3a8;             // a mob or one of the objects a mob can look at
    int m_kind3b0;                       // index in CameraViewSet::kinds2c
    float m_distanceBlend3b4;            // 0: near set, 1: far set
    float m_heightBlend3b8;
    const CameraSkillData* m_data3c0;    // one of the next
    const CameraSkillData* m_dataSubject3c8;
    const CameraSkillData* m_dataKind5_3d0;
    const CameraSkillData* m_dataTarget12_3d8;  // the target's form kind is 12
    const CameraSkillData* m_dataFight3e0;      // id 1001; the subject's is 12
    const CameraSkillData* m_dataKind6_3e8;
    Eva::EmVector m_position3f0;         // of the subject
    Eva::EmVector m_lastPosition400;
    Eva::EmVector m_target410;
    Eva::EmVector m_lastTarget420;
    Eva::EmVector m_direction430;        // the way the camera looks
    Eva::EmVector m_offset440;
    Eva::EmVector m_vector450;
    Eva::EmVector m_shownPosition460;    // last frame's result
    Eva::EmVector m_shownInterest470;
    float m_angle480;                    // between the camera and the line to the target
    float m_angleLimit484;
    float m_turn488;
    float m_directionRate48c;
    float m_inputRate490;
    int m_word494;
    int m_pad498[2];
    Eva::EmVector m_lastInterest4a0;
    Eva::EmVector m_interest4b0;
    int m_wasFree4c0;
    int m_snapDirection4c4;
    int m_fixedTurn4c8;
    int m_pad4cc[5];
    Eva::EmVector m_wallPosition4e0;
    Eva::EmVector m_hover4f0;
    int m_clearFog500;
    int m_smooth504;
    float m_hoverTime508;
    int m_swap50c;                       // look from the target at the next update
    int m_swapped510;                    // and not again before the view is free
    int m_flags514;
    int m_watch518;                      // looks right at the target
    int m_subjectIs12_51c;
    int m_targetIs12_520;
};
static_assert(offsetof(CameraLocal, m_subject3a0) == 0x3a0, "subject");
static_assert(offsetof(CameraLocal, m_position3f0) == 0x3f0, "position");
static_assert(offsetof(CameraLocal, m_direction430) == 0x430, "direction");
static_assert(offsetof(CameraLocal, m_angle480) == 0x480, "angle");
static_assert(offsetof(CameraLocal, m_wallPosition4e0) == 0x4e0, "wall position");
static_assert(offsetof(CameraLocal, m_targetIs12_520) == 0x520, "last field");
static_assert(sizeof(CameraLocal) == 0x530, "size, a lower bound");
}}}
