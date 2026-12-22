#pragma once
#include "Game/Battle/CameraBase.h"
#include <stddef.h>

namespace XG { namespace Game { namespace Battle {
struct CameraSkillData;

// Camera that takes over while m_kind70 is not 0. Only what CameraDefault uses
// is known; all names are GUESSES. It holds the camera and three objects of its
// own at the start.
class CameraScene {
public:
    CameraScene();                  // 0x140093010
    ~CameraScene() {
        Clear();
        Release();
    }
    void Clear();                   // 0x140096130
    void Release();                 // 0x140093360
    void Init();                    // 0x1400962d0
    void SetMobs(Mob* subject, Mob* target, Eva::EmCamera* camera);  // 0x1400933d0
    void Stop();                    // 0x140093570
    void ResetUpVector(Eva::EmCamera* camera);  // 0x140096c90
    void Update(class CameraDefault* camera, float dt);  // 0x140097340

    void* m_objects00[3];
    unsigned char unk18[0x70 - 0x18];
    int m_kind70;
    unsigned char unk74[0x2d0 - 0x74];
};

// The usual battle camera: behind the player, looking at the target. vfNN gives
// the vtable slot; the names of the other methods and fields are GUESSES.
class CameraDefault : public CameraBase {
public:
    CameraDefault();
    ~CameraDefault() override;
    void vf01() override;
    void vf02(float dt, unsigned __int64 pad, void* view) override;
    void vf03(unsigned __int64 arg) override;
    void vf04(int effect, float time, int flags, const struct CameraActionParam* action,
              const struct CameraFixedView* view) override;
    void vf22(const Eva::EmVector* from, const Eva::EmVector* to) override;
    void vf23(const Eva::EmVector* from) override;
    void vf26(int value) override;  // shared body, not in this unit
    void vf29(CameraBase* other) override;

    void LookFromTo(const Eva::EmVector* from, const Eva::EmVector* to);  // 0x1400a1be0
    void LookAlong(const Eva::EmVector* dir);         // 0x1400a1c00
    void TakeSideOf(CameraBase* other);               // 0x1400a1de0
    void StopScene();                                 // 0x1400a2040
    Mob* GetTarget();                                 // 0x1400a21d0
    int IsAnyCommandKind7();                          // 0x1400a2220
    void ClearUnderGround();                          // 0x1400a25e0
    void SetTurnGoal(const Eva::EmVector* goal);      // 0x1400a2910
    void SetSubject(Mob* mob);                        // 0x1400a2950
    void SetSubjectPosition(const Eva::EmVector* position);  // 0x1400a2b10
    void SetTargetPosition(const Eva::EmVector* position);   // 0x1400a2bf0
    void UpdateHover();                               // 0x1400a30d0
    int SlideAlongWall(float dt, float distance, const Eva::EmVector* normal);  // 0x1400a33a0
    void TurnInterest(Eva::EmVector* out, const Eva::EmVector* center);  // 0x1400a37c0
    void TurnPosition(Eva::EmVector* out, const Eva::EmVector* center);  // 0x1400a3a30
    void UpdateBlends();                              // 0x1400a3ca0
    int UpdateSubjectView();                          // 0x1400a3e50
    int UpdateTarget();                               // 0x1400a3ef0
    void StopEffects();                               // 0x1400a4300
    void StartTurn(float dt);                         // 0x1400a4690
    float GetAngleLimit(float t);                     // 0x1400a4700
    float GetPitchLimit();                            // 0x1400a4770
    float GetTurnRate(float dt);                      // 0x1400a47e0
    void GetTargetPosition(Eva::EmVector* out, Mob* mob);  // 0x1400a4880
    int IsTargetNear();                               // 0x1400a4980
    void KeepOutOfWalls(float dt);                    // 0x1400a4a50
    float LimitPitch(Eva::EmVector* dir);             // 0x1400a5380
    void KeepAboveGround();                           // 0x1400a57d0
    void UpdateUnderGround();                         // 0x1400a58a0
    void ResetTarget(const Eva::EmVector* dir);       // 0x1400a5c60
    void UpdateAngle(float dt);                       // 0x1400a5ce0
    void UpdatePosition(float dt);                    // 0x1400a6470
    void UpdateDirection(float dt);                   // 0x1400a6b70
    void UpdateInput(float dt, const struct CameraStick* stick);  // 0x1400a6d60

    float GetFovDegrees();                            // inlined into vf02
    float GetHeightOffset();                          // inlined into UpdatePosition, as the next two
    float GetDistanceRate();
    float GetInterestRate();

    Mob* m_subject3a0;
    const void* m_target3a8;             // a mob or one of the objects a mob can look at
    int m_kind3b0;                       // index in CameraViewSet::kinds2c
    float m_distanceBlend3b4;            // 0: near set, 1: far set
    float m_heightBlend3b8;
    const CameraSkillData* m_data3c0;    // one of the next
    const CameraSkillData* m_dataSubject3c8;
    const CameraSkillData* m_dataCommon3d0;     // id 999
    const CameraSkillData* m_dataKind5_3d8;
    const CameraSkillData* m_dataTarget12_3e0;  // the target's m_viewKind22ec is 12
    const CameraSkillData* m_dataAlone3e8;      // id 1000; the subject's is 12, no target
    const CameraSkillData* m_dataFight3f0;      // id 1001; as above with a target
    const CameraSkillData* m_dataKind6_3f8;
    Eva::EmVector m_position400;         // of the subject
    Eva::EmVector m_lastPosition410;
    Eva::EmVector m_target420;
    Eva::EmVector m_lastTarget430;
    Eva::EmVector m_direction440;        // the way the camera looks
    Eva::EmVector m_offset450;
    Eva::EmVector m_stickRate460;
    Eva::EmVector m_shownPosition470;    // last frame's result
    Eva::EmVector m_shownInterest480;
    float m_angle490;                    // between the camera and the line to the target
    float m_angleLimit494;
    float m_time498;
    float m_turn49c;
    float m_directionRate4a0;
    float m_inputRate4a4;
    int m_word4a8;
    int m_pad4ac;
    Eva::EmVector m_lastInterest4b0;
    Eva::EmVector m_interest4c0;
    int m_wasFree4d0;                    // no target at the last look
    int m_snapDirection4d4;
    int m_fixedTurn4d8;                  // input turn goes to m_turnGoal4e0
    int m_pad4dc;
    Eva::EmVector m_turnGoal4e0;
    Eva::EmVector m_wallPosition4f0;
    CameraScene m_scene500;
    Eva::EmVector m_hover7d0;
    int m_clearFog7e0;
    int m_smooth7e4;
    int m_subjectIs12_7e8;
    int m_targetIs12_7ec;
    int m_wasKind6_7f0;
    int m_pad7f4[3];
    int m_sliding800;                    // along a wall; the side is kept meanwhile
    float m_slideSide804;
    float m_stickTurn808;
    float m_slideTurn80c;
    Eva::EmVector m_inputPosition810;    // before the player's input
    Eva::EmVector m_inputInterest820;
    float m_hoverTime830;
    int m_stopScene834;
    int m_forceSide838;
    int m_side83c;
};
static_assert(offsetof(CameraDefault, m_subject3a0) == 0x3a0, "subject");
static_assert(offsetof(CameraDefault, m_position400) == 0x400, "position");
static_assert(offsetof(CameraDefault, m_direction440) == 0x440, "direction");
static_assert(offsetof(CameraDefault, m_angle490) == 0x490, "angle");
static_assert(offsetof(CameraDefault, m_wallPosition4f0) == 0x4f0, "wall position");
static_assert(offsetof(CameraDefault, m_hover7d0) == 0x7d0, "hover");
static_assert(offsetof(CameraDefault, m_side83c) == 0x83c, "last field");
static_assert(sizeof(CameraDefault) == 0x840, "size, a lower bound");
}}}
