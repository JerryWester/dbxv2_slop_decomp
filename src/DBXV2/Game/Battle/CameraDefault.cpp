#include "Game/Battle/CameraDefault.h"
#include "Game/Battle/CameraInternal.h"
#include "Game/Battle/MobAction.h"
#include "Drv/Drv.h"
#include "Game/Common/CommonSceneShadow.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/Scene.h"
#include "MassPtcl/MassiveParticlesInterface.h"

struct EventCameraRequestOwner;
extern EventCameraRequestOwner* g_14157f5b8;
void sub_1402d1160(EventCameraRequestOwner* owner, int a, int b, int c, int d);  // sets the fog (GUESS)

namespace XG { namespace Game { namespace Battle {

extern float g_slideDegrees141486d34;    // 0.0174533, one degree
extern float g_slidePitch141486d3c;      // 0.002618, 0.15 degrees
extern float g_nearAngleLimit141486d40;  // 3.14159

static const float kDegToRad = 0.01745329238474369f;

// The player's input for the camera.
struct CameraStick {
    unsigned char unk000[0x110];
    Eva::EmVector m_stick110;
};

// Drv::Mouse::Input as used here: the movement follows the position.
struct CameraMouse {
    int m_x00;
    int m_y04;
    int m_moveX08;
    int m_moveY0c;
};

// Mob +0x1fd0: what the mob looks at in place of its target. Names are GUESSES.
struct CameraLookObject {
    void* GetFirst();                    // 0x14010f260
    Eva::EmVector GetFirstPosition();    // 0x14010f2d0
    void* GetSecond();                   // 0x14010f310
    Eva::EmVector GetSecondPosition();   // 0x14010f360
    void* GetThird();                    // 0x14010f420
    Eva::EmVector GetThirdPosition();    // 0x14010f440
};
static inline CameraLookObject* GetLookObject(Mob* mob) {
    return reinterpret_cast<CameraLookObject*>(View(mob)->m_lookObject1fd0);
}

// What a ray hit, filled by the physics library.
struct CameraRayBody {
    void Reset() {
        m_body00 = 0xffffff;
        m_key04 = 0xffff;
        m_unk08 = -1;
        m_surface0c = 0;
        m_unk10 = -1;
        m_unk18 = nullptr;
    }
    unsigned int m_body00;
    unsigned short m_key04;
    int m_unk08;
    int m_surface0c;  // kind of ground
    int m_unk10;
    void* m_unk18;
};
struct CameraRayHit {
    CameraRayHit() : m_unk68(nullptr) {
        m_pos00.v = _mm_setzero_ps();
        m_normal10.v = _mm_setzero_ps();
        m_fraction20 = 3.40282e+38f;
        m_bodies28[0].Reset();
        m_bodies28[1].Reset();
    }
    Eva::EmVector m_pos00;
    Eva::EmVector m_normal10;
    float m_fraction20;
    CameraRayBody m_bodies28[2];
    void* m_unk68;
};

int GetViewKind(Mob* mob);        // 0x1400c8360 (GUESS: name)
int GetKind22ec(Mob* mob);        // 0x1400c8bb0 (GUESS: name)
int HasGround(Mob* mob);          // 0x1400d0e60 (GUESS: name)
float GetGroundHeight(Mob* mob);  // 0x1400c98e0 (GUESS: name)
int GetBacId(Mob* mob);           // 0x140120030 (GUESS: name)
int IsBacFrom300(Mob* mob);       // 0x1401204f0 (GUESS: name)
int IsState51Or52(Mob* mob);      // 0x140120bd0 (GUESS: name)

// Sphere tests against the stage. All move the end point to where the sphere stops.
int StopAtWall(const Eva::EmVector* from, Eva::EmVector* to, Eva::EmVector* normal, float radius);  // 0x1400ba030
int StopAtWall(const Eva::EmVector* from, Eva::EmVector* to, float radius);     // 0x1400ba0b0
int StopAtHit(const Eva::EmVector* from, Eva::EmVector* to, Eva::EmVector* normal, float radius);   // 0x1400ba600
int StopAtHit(const Eva::EmVector* from, Eva::EmVector* to, float radius);      // 0x1400ba640
void ApplyCameraView(void* view, Eva::EmCamera* camera);  // 0x1400ba750 (GUESS: name)

void GetAxisAngle(const Eva::EmQuat* q, Eva::EmVector* axis, float* angle);     // 0x140279130 (GUESS: name)
void InvertMatrix(Eva::EmMatrix* out, const Eva::EmMatrix* matrix);             // 0x140096320
void SetRotationAxis(Eva::EmMatrix* out, const Eva::EmVector* axis, float s, float c);  // 0x140096ce0

// Normalize with the parts read into locals first.
static inline void NormalizeParts(Eva::EmVector* v) {
    const float x = v->x, y = v->y, z = v->z;
    const float length = sqrtf(y * y + x * x + z * z);
    if (length != 0.0f) v->v = _mm_mul_ps(_mm_set1_ps(1.0f / length), v->v);
}

// The product with an angle that is known when compiling is not rounded to a float.
static inline void SetRotationYDegrees(Eva::EmMatrix* m, float degrees) {
    const float s = sinf(degrees * kDegToRad);
    const float c = cosf(degrees * kDegToRad);
    *m = Eva::EmMathConst::mIdentity;
    m->m[0][0] = c;
    m->m[0][2] = -s;
    m->m[2][0] = s;
    m->m[2][2] = c;
}

static __forceinline void RotationAxis(Eva::EmMatrix* out, const Eva::EmVector* axis, float angle) {
    const float s = sinf(angle);
    const float c = cosf(angle);
    SetRotationAxis(out, axis, s, c);
}

// The first is nearer than the limit to the second in x, y and z.
static __forceinline int IsSamePoint(const Eva::EmVector& a, const Eva::EmVector& b, float limit) {
    Eva::EmVector first;
    first.x = a.x;
    first.y = a.y;
    first.z = a.z;
    first.w = 0.0f;
    Eva::EmVector second;
    second.x = b.x;
    second.y = b.y;
    second.z = b.z;
    second.w = 0.0f;
    return IsNear(first, second, limit);
}

CameraDefault::CameraDefault()
    : m_subject3a0(nullptr), m_target3a8(nullptr), m_kind3b0(2), m_distanceBlend3b4(0.5f), m_heightBlend3b8(0.0f),
      m_data3c0(nullptr), m_dataSubject3c8(nullptr), m_dataCommon3d0(nullptr), m_dataKind5_3d8(nullptr),
      m_dataTarget12_3e0(nullptr), m_dataAlone3e8(nullptr), m_dataFight3f0(nullptr), m_dataKind6_3f8(nullptr),
      m_inputRate4a4(1.0f), m_wasFree4d0(1), m_snapDirection4d4(0), m_fixedTurn4d8(0),
      m_hover7d0(Eva::EmMathConst::vZero), m_clearFog7e0(0), m_smooth7e4(0), m_subjectIs12_7e8(0),
      m_targetIs12_7ec(0), m_wasKind6_7f0(0), m_sliding800(0), m_slideSide804(1.0f), m_stickTurn808(0.0f),
      m_slideTurn80c(0.0f), m_inputPosition810(Eva::EmMathConst::vZero), m_inputInterest820(Eva::EmMathConst::vZero),
      m_hoverTime830(0.0f), m_stopScene834(0), m_forceSide838(0), m_side83c(0) {
    CameraDefault::vf01();
    m_scene500.Init();
}

CameraDefault::~CameraDefault() {}

void CameraDefault::LookFromTo(const Eva::EmVector* from, const Eva::EmVector* to) {
    const Eva::EmVector dir = Sub(*to, *from);
    LookAlong(&dir);
}

// Turns the camera up or down to the angle of the direction.
void CameraDefault::LookAlong(const Eva::EmVector* dir) {
    UpdatePosition(0.0f);
    const Eva::EmVector& position = m_camera008->GetPosition();
    Eva::EmVector front = Sub(m_camera008->GetInterest(), position);
    NormalizeParts(&front);
    Eva::EmVector to = *dir;
    NormalizeParts(&to);
    const float angle = -ZeroIfInvalid(acosf(Clamp(Dot(to, front), -1.0f, 1.0f)));
    const float limit = m_dataCommon3d0->m_near004.kinds2c[m_kind3b0].angle04;
    const float low = limit * -kDegToRad;
    const float high = limit * kDegToRad;
    m_vector030.x = angle < Min(low, high) ? Min(low, high) : Min(angle, Max(low, high));
    SnapRates(0);
}

// Goes to the side of the target line that the other camera is on.
void CameraDefault::TakeSideOf(CameraBase* other) {
    const Eva::EmVector position = other->vf24()->GetPosition();
    Eva::EmVector way = Sub(m_position400, m_target420);
    const Eva::EmVector to = Sub(position, m_camera008->GetInterest());
    NormalizeParts(&way);
    const Eva::EmVector toDir = Normalized(to);
    Eva::EmVector side = Cross(way, Eva::EmMathConst::vY);
    NormalizeParts(&side);
    const float dot = Dot(side, toDir);
    float sign = 1.0f;
    if (dot > 0.0f) sign = -1.0f;
    m_angle490 = Min(m_angleLimit494, Abs(dot)) * sign;
    m_turn49c = 0.0f;
    m_snapDirection4d4 = 1;
}

void CameraDefault::StopScene() {
    if (m_scene500.m_kind70) m_scene500.Stop();
}

// Continues from where another camera is.
void CameraDefault::vf29(CameraBase* other) {
    if (!other) return;
    if (!other->vf28()) return;
    {
        const Eva::EmVector position = other->m_vector370;
        m_camera008->SetPosition(position);
    }
    {
        const Eva::EmVector interest = other->m_vector380;
        m_camera008->SetInterest(interest);
    }
    m_shownPosition470 = m_camera008->GetPosition();
    m_shownInterest480 = m_camera008->GetInterest();
    m_prevCamera010->SetPosition(m_camera008->GetPosition());
    m_prevCamera010->SetInterest(m_camera008->GetInterest());
    m_scene500.Update(this, 0.0f);
    UpdateSubjectView();
    UpdateTarget();
    vf62(&m_position400, m_subject3a0);
    GetTargetPosition(&m_target420, m_subject3a0);
    vf22(&m_camera008->GetPosition(), &m_camera008->GetInterest());
    UpdatePosition(0.0f);
    SnapRates(0);
}

Mob* CameraDefault::GetTarget() {
    Mob* target = m_subject3a0->m_sub1fd0.GetTarget();
    Mob* linked = GetLinkedMob();
    return linked ? linked : target;
}

int CameraDefault::IsAnyCommandKind7() {
    int kind = -1;
    int targetKind = -1;
    CameraMobView* subject = View(m_subject3a0);
    if (subject->m_command4e8 && subject->m_command4e8->m_stateDa8) {
        kind = subject->m_command4e8->m_stateDa8->m_kind4c;
    }
    CameraMobView* target = View(GetTarget());
    if (target && target->m_command4e8 && target->m_command4e8->m_stateDa8) {
        targetKind = target->m_command4e8->m_stateDa8->m_kind4c;
    }
    return kind == 7 || targetKind == 7;
}

void CameraDefault::vf03(unsigned __int64 arg) {
    vf62(&m_position400, m_subject3a0);
    GetTargetPosition(&m_target420, m_subject3a0);
    m_direction440 = Sub(m_target420, m_position400);
    NormalizeParts(&m_direction440);
    m_angle490 = 0.0f;
    UpdatePosition(0.0f);
    KeepAboveGround();
    KeepOutOfWalls(Common::GetFrameDelta());
    UpdateUnderGround();
    CameraBase::vf03(arg);
}

void CameraDefault::vf01() {
    CameraBase::vf01();
    m_lastPosition410 = m_position400 = Eva::EmMathConst::vW;
    m_target420 = Eva::EmMathConst::vW;
    m_target420.z = 0.1f;
    m_lastTarget430 = m_target420;
    m_direction440 = Eva::EmMathConst::vZ;
    m_shownPosition470 = Eva::EmMathConst::vW;
    m_shownInterest480 = Eva::EmMathConst::vW;
    m_positionRate040 = 0.5f;
    m_interestRate044 = 0.5f;
    m_target3a8 = nullptr;
    m_offset450.Set(0.0f, -0.25f, 0.0f, 1.0f);
    m_angle490 = 0.0f;
    m_angleLimit494 = 0.0f;
    m_time498 = 0.0f;
    m_turn49c = 0.0f;
    m_word4a8 = -1;
    m_directionRate4a0 = 0.0f;
    m_lastInterest4b0 = Eva::EmMathConst::vZero;
    m_interest4c0 = Eva::EmMathConst::vZero;
    m_vector030.x = 0.0f;
    m_vector030.y = 0.0f;
    m_snapDirection4d4 = 0;
    m_camera008->SetFovY(m_camera008->GetFovY());
    m_wasFree4d0 = 1;
    if (m_subject3a0) {
        const Eva::EmVector from = View(m_subject3a0)->m_vector430;
        const Eva::EmVector to = Add(from, Mul(10.0f, m_subject3a0->GetDir()));
        vf22(&from, &to);
        m_direction440 = m_subject3a0->GetDir();
    }
    m_hover7d0 = Eva::EmMathConst::vZero;
    m_slideTurn80c = 0.0f;
    m_hoverTime830 = 0.0f;
    m_stopScene834 = 0;
    m_forceSide838 = 0;
    m_side83c = 0;
    ResetTarget(&m_direction440);
    StopEffects();
}

void CameraDefault::ClearUnderGround() { m_word2f8 = 0; }

void CameraDefault::vf23(const Eva::EmVector* from) {
    Eva::EmVector way = Sub(m_position400, m_target420);
    way.y = 0.0f;
    Eva::EmVector to = Sub(*from, m_camera008->GetInterest());
    to.y = 0.0f;
    NormalizeParts(&way);
    NormalizeParts(&to);
    Eva::EmVector side = Cross(way, Eva::EmMathConst::vY);
    NormalizeParts(&side);
    const float dot = Dot(side, to);
    float sign = 1.0f;
    if (dot > 0.0f) sign = -1.0f;
    m_angle490 = m_angleLimit494 * 0.5f * sign;
}

void CameraDefault::vf04(int effect, float time, int flags, const CameraActionParam* action,
                         const CameraFixedView* view) {
    m_scene500.ResetUpVector(m_camera008);
    CameraBase::vf04(effect, time, flags, action, view);
}

void CameraDefault::SetSubject(Mob* mob) {
    if (m_subject3a0 == mob) return;
    m_subject3a0 = mob;
    m_data3c0 = nullptr;
    if (!mob) return;
    CameraSkillTable* table = g_141568308->GetTable();
    m_data3c0 = m_dataSubject3c8 = GetSkillCamera(View(mob)->m_skillCamera0c8, table);
    m_dataKind5_3d8 = GetSkillCamera(View(mob)->m_camera0cc, table);
    m_dataTarget12_3e0 = GetSkillCamera(View(mob)->m_camera0d0, table);
    m_dataAlone3e8 = GetSkillCamera(1000, table);
    m_dataFight3f0 = GetSkillCamera(1001, table);
    m_dataCommon3d0 = GetSkillCamera(999, table);
    m_dataKind6_3f8 = GetSkillCamera(View(mob)->m_camera0d4, table);
    if (!m_dataSubject3c8) m_data3c0 = m_dataSubject3c8 = GetSkillCamera(0, table);
    if (!m_dataKind5_3d8) m_dataKind5_3d8 = GetSkillCamera(0, table);
    if (!m_dataTarget12_3e0) m_dataTarget12_3e0 = GetSkillCamera(0, table);
    if (!m_dataAlone3e8) m_dataAlone3e8 = GetSkillCamera(0, table);
    if (!m_dataFight3f0) m_dataFight3f0 = GetSkillCamera(0, table);
    if (!m_dataCommon3d0) m_dataCommon3d0 = GetSkillCamera(0, table);
    if (!m_dataKind6_3f8) m_dataKind6_3f8 = GetSkillCamera(0, table);
}

void CameraDefault::SetSubjectPosition(const Eva::EmVector* position) {
    m_position400 = *position;
    m_position400.w = 1.0f;
    m_lastPosition410 = m_position400;
}

void CameraDefault::vf22(const Eva::EmVector* from, const Eva::EmVector* to) {
    CameraBase::vf22(from, to);
    m_direction440 = Sub(*to, *from);
    m_direction440.y = 0.0f;
    NormalizeParts(&m_direction440);
    vf23(from);
    ResetTarget(&m_direction440);
}

void CameraDefault::SetTargetPosition(const Eva::EmVector* position) {
    m_target420 = *position;
    m_target420.w = 1.0f;
    m_lastTarget430 = m_target420;
}

inline float CameraDefault::GetFovDegrees() {
    const CameraSkillData* data = m_data3c0;
    if (!data) return 30.0f;
    const float nearest = data->m_near004.fovY14;
    const float farthest = data->m_far084.fovY14;
    return Blend(nearest, farthest, m_distanceBlend3b4);
}

void CameraDefault::vf02(float dt, unsigned __int64 pad, void* view) {
    if (!m_subject3a0) return;
    m_time498 -= Common::GetFrameDelta();
    if (m_time498 < 0.0f) m_time498 = 0.0f;
    m_scene500.SetMobs(m_subject3a0, GetTarget(), m_camera008);
    if (m_stopScene834) m_scene500.Stop();
    m_camera008->SetPosition(m_shownPosition470);
    m_camera008->SetInterest(m_shownInterest480);
    UpdateBlends();
    UpdatePosition(dt);
    UpdateInput(dt, reinterpret_cast<const CameraStick*>(pad));
    m_scene500.Update(this, dt);
    m_shownPosition470 = m_camera008->GetPosition();
    m_shownInterest480 = m_camera008->GetInterest();
    UpdateHover();
    if (m_target3a8 && !(m_effectFlags0e4 & 0xf0000540)) {
        const float fovY = m_fovY048;
        m_fovY048 = GetFovDegrees() * kDegToRad;
        CameraBase::vf02(dt, pad, nullptr);
        m_fovY048 = fovY;
    } else {
        CameraBase::vf02(dt, pad, nullptr);
    }
    UpdateTracks(dt);
    if (view && (m_effectFlags0e4 & 0x2000000)) ApplyCameraView(view, m_camera008);
    KeepOutOfWalls(dt);
    KeepAboveGround();
    UpdateUnderGround();
    HideNearMobs();
    int action = GetBacId(m_subject3a0);
    if (m_subject3a0->GetSkillType() != -1) {
        reinterpret_cast<MobAction*>(&m_subject3a0->m_sub11d0)->GetCurrentBacBaseId();
        action = m_subject3a0->Func0C8770();
    }
    int targetAction = -1;
    Mob* target = GetTarget();
    if (target) {
        targetAction = GetBacId(target);
        if (target->GetSkillType() != -1) {
            reinterpret_cast<MobAction*>(&target->m_sub11d0)->GetCurrentBacBaseId();
            targetAction = target->Func0C8770();
        }
    }
    if (action == 0x19b || targetAction == 0x19b) StopEffects();
    // The camera must not be at the point it looks at.
    Eva::EmVector position = m_camera008->GetPosition();
    if (IsNear(position, m_camera008->GetInterest(), 1.1920929e-07f)) {
        position = Add(position, Eva::EmMathConst::vX);
        m_camera008->SetPosition(position);
    }
}

// A target up to 5 above is moved towards the subject's height, all the way up to 1.
void LowerTarget(float height, float* target) {
    const float above = *target - height;
    if (above > 0.0f && above < 5.0f) {
        const float t = above > 1.0f ? (5.0f - above) * 0.25f : 1.0f;
        *target = (1.0f - t) * *target + t * height;
    }
}

// Slow swaying while the subject is in the air.
void CameraDefault::UpdateHover() {
    Eva::EmVector position = m_shownPosition470;
    Eva::EmVector interest = m_shownInterest480;
    if ((View(m_subject3a0)->m_flags54 & 0x30) && position.y >= 0.1f) {
        m_hoverTime830 += 0.03f * (Common::GetNominalFrameRate() / Common::GetEffectiveFrameRate());
        const float side = sinf(m_hoverTime830 + 1.5707963f) * 0.01f;
        const float height = cosf(m_hoverTime830) * 0.06f;
        Eva::EmVector up = Eva::EmMathConst::vY;
        const Eva::EmVector& from = m_camera008->GetPosition();
        Eva::EmVector dir = Sub(m_camera008->GetInterest(), from);
        dir.y = 0.0f;
        NormalizeParts(&dir);
        Eva::EmMatrix matrix;
        SetRotationYDegrees(&matrix, 90.0f);
        dir = Transform(dir, matrix);
        up.y *= height;
        dir.x = -(dir.x * side);
        dir.z = -(dir.z * side);
        m_hover7d0 = Add(up, dir);
        position = Add(position, Add(up, dir));
        position.w = 1.0f;
        interest = Add(interest, Add(up, dir));
        interest.w = 1.0f;
        m_camera008->SetPosition(position);
        m_camera008->SetInterest(interest);
    } else {
        m_hover7d0 = Eva::EmMathConst::vZero;
        m_hoverTime830 = 0.0f;
    }
}

// Turns the camera along a steep wall it was pushed into. 0 if there is none.
int CameraDefault::SlideAlongWall(float, float distance, const Eva::EmVector* normal) {
    const float slope = Dot(Eva::EmMathConst::vY, *normal);
    if (slope > 0.9f || slope < -0.9f) return 0;
    Eva::EmVector wall = *normal;
    wall.y = 0.0f;
    NormalizeParts(&wall);
    const Eva::EmVector& zero = Eva::EmMathConst::vZero;
    if (wall.x == zero.x && wall.y == zero.y && wall.z == zero.z && 0.0f == zero.w) return 0;
    if (!m_sliding800) {
        Eva::EmVector way = Sub(m_camera008->GetPosition(), m_position400);
        way.y = 0.0f;
        NormalizeParts(&way);
        Eva::EmVector side = Cross(Eva::EmMathConst::vY, way);
        NormalizeParts(&side);
        m_slideSide804 = Dot(side, wall) > 0.0f ? 1.0f : -1.0f;
        m_sliding800 = 1;
    }
    const float sign = m_slideSide804;
    const Eva::EmVector& interest = m_camera008->GetInterest();
    float turn = (distance / Length(Sub(m_camera008->GetPosition(), interest)) + 1.0f) * g_slideDegrees141486d34 * sign;
    if (m_stickTurn808 > 0.0001f) turn *= 0.001f;
    m_slideTurn80c += turn;
    m_vector030.x += g_slidePitch141486d3c;
    m_vector030.y += m_slideTurn80c;
    const float limit = m_dataCommon3d0->m_near004.kinds2c[m_kind3b0].angle04;
    m_vector030.x = Clamp(m_vector030.x, limit * -kDegToRad, limit * kDegToRad);
    return 1;
}

// Turns the point the camera looks at around the center by the input angles.
void CameraDefault::TurnInterest(Eva::EmVector* out, const Eva::EmVector* center) {
    Eva::EmVector dir = Sub(m_camera008->GetInterest(), *center);
    NormalizeParts(&dir);
    const Eva::EmVector up = m_camera008->GetUpVector();
    const Eva::EmVector side = Cross(up, dir);
    dir = Cross(dir, side);
    Eva::EmMatrix pitch;
    RotationAxis(&pitch, &side, m_vector030.x);
    Eva::EmMatrix yaw;
    RotationAxis(&yaw, &dir, m_vector030.y);
    const Eva::EmVector way = Sub(m_camera008->GetInterest(), *center);
    *out = Add(*center, TransformNormal(TransformNormal(way, pitch), yaw));
    out->w = 1.0f;
}

void CameraDefault::TurnPosition(Eva::EmVector* out, const Eva::EmVector* center) {
    Eva::EmVector dir = Sub(m_camera008->GetInterest(), *center);
    NormalizeParts(&dir);
    const Eva::EmVector up = m_camera008->GetUpVector();
    const Eva::EmVector side = Cross(up, dir);
    dir = Cross(dir, side);
    Eva::EmMatrix pitch;
    RotationAxis(&pitch, &side, m_vector030.x);
    Eva::EmMatrix yaw;
    RotationAxis(&yaw, &dir, m_vector030.y);
    const Eva::EmVector way = Sub(*center, m_camera008->GetPosition());
    *out = Sub(*center, TransformNormal(TransformNormal(way, pitch), yaw));
    out->w = 1.0f;
}

// Where a distance is between those of the two sets.
static __forceinline void SetBlend(float* blend, float value, const float& nearest, const float& farthest) {
    if (value <= nearest) {
        *blend = 0.0f;
    } else if (value >= farthest) {
        *blend = 1.0f;
    } else {
        float range = farthest - nearest;
        if (range <= 0.0f) range = value;
        *blend = (value - nearest) / range;
        if (IsInfinite(*blend)) *blend = 0.0f;
        if (IsNan(*blend)) *blend = 0.0f;
    }
}

void CameraDefault::UpdateBlends() {
    const CameraSkillData* data = m_data3c0;
    if (!data) {
        m_distanceBlend3b4 = 0.5f;
        m_heightBlend3b8 = 0.5f;
        return;
    }
    SetBlend(&m_distanceBlend3b4, Length(Sub(m_target420, m_position400)), data->m_near004.distance00,
             data->m_far084.distance00);
    SetBlend(&m_heightBlend3b8, Abs(m_target420.y - m_position400.y), data->m_near004.height18,
             data->m_far084.height18);
}

// 1 if the data to use changed.
int CameraDefault::UpdateSubjectView() {
    const int previous = m_subjectIs12_7e8;
    if (m_subject3a0) {
        if (View(m_subject3a0)->m_flags0b0 & 0x10) {
            m_subjectIs12_7e8 = GetKind22ec(m_subject3a0) == 12;
        } else if (m_subjectIs12_7e8) {
            m_subjectIs12_7e8 = 0;
        }
    }
    const int is12 = m_subjectIs12_7e8;
    if (previous == is12) return 0;
    const CameraSkillData* data;
    if (is12) {
        data = m_target3a8 ? m_dataFight3f0 : m_dataAlone3e8;
    } else {
        data = m_dataSubject3c8;
    }
    m_data3c0 = data;
    return 1;
}

int CameraDefault::UpdateTarget() {
    int changed;
    if (GetLookObject(m_subject3a0)->GetFirst()) {
        changed = m_target3a8 != GetLookObject(m_subject3a0)->GetFirst();
        m_target3a8 = GetLookObject(m_subject3a0)->GetFirst();
        m_kind3b0 = 2;
    } else if (GetLookObject(m_subject3a0)->GetSecond()) {
        changed = m_target3a8 != GetLookObject(m_subject3a0)->GetSecond();
        m_target3a8 = GetLookObject(m_subject3a0)->GetSecond();
        m_kind3b0 = 2;
    } else if (GetLookObject(m_subject3a0)->GetThird()) {
        changed = m_target3a8 != GetLookObject(m_subject3a0)->GetThird();
        m_target3a8 = GetLookObject(m_subject3a0)->GetThird();
        m_kind3b0 = 5;
    } else if (GetTarget()) {
        changed = m_target3a8 != GetTarget();
        Mob* mob = GetTarget();
        m_target3a8 = mob;
        if (mob) m_kind3b0 = GetViewKind(mob);
        if (!m_subjectIs12_7e8) {
            const int previous = m_targetIs12_7ec;
            Mob* target = GetTarget();
            if (target) {
                if (View(target)->m_flags0b0 & 0x10) {
                    m_targetIs12_7ec = GetKind22ec(target) == 12;
                    if (GetKind22ec(target) == 12) m_kind3b0 = 5;
                } else if (m_targetIs12_7ec) {
                    m_targetIs12_7ec = 0;
                }
            }
            changed = previous != m_targetIs12_7ec;
            const int wasKind6 = m_wasKind6_7f0;
            m_wasKind6_7f0 = m_kind3b0 == 6;
            if (previous == m_targetIs12_7ec && wasKind6 != m_wasKind6_7f0) changed = 1;
        }
    } else {
        changed = m_target3a8 != nullptr;
        m_target3a8 = nullptr;
        if (m_wasFree4d0 == 1) {
            changed = 1;
            m_wasFree4d0 = 0;
        }
    }
    if (!changed) return 0;
    if (!m_subjectIs12_7e8) {
        if (m_targetIs12_7ec) {
            m_data3c0 = m_dataTarget12_3e0;
        } else if (m_kind3b0 == 6) {
            m_data3c0 = m_dataKind6_3f8;
        } else if (m_kind3b0 == 5) {
            m_data3c0 = m_dataKind5_3d8;
        } else {
            m_data3c0 = m_dataSubject3c8;
        }
    } else {
        m_data3c0 = m_target3a8 ? m_dataFight3f0 : m_dataAlone3e8;
    }
    m_time498 = 1.0f;
    m_vector030 = Eva::EmMathConst::vW;
    m_angle490 = m_vector030.y;
    const Eva::EmVector& position = m_camera008->GetPosition();
    m_direction440 = Sub(m_camera008->GetInterest(), position);
    NormalizeParts(&m_direction440);
    if (!m_target3a8) {
        m_direction440 = m_subject3a0->GetDir();
        m_direction440.y = 0.0f;
        NormalizeParts(&m_direction440);
        m_angle490 = 0.0f;
        m_sliding800 = 0;
        m_slideSide804 = 1.0f;
    }
    ResetTarget(&m_direction440);
    return changed;
}

static __forceinline void StopEffect(CameraDefault* camera, int effect) {
    if (camera->m_effectFlags0e4 & (1 << effect)) camera->vf04(effect, -1.0f, 0, nullptr, nullptr);
}

void CameraDefault::StopEffects() {
    StopEffect(this, 14);
    StopEffect(this, 0);
    StopEffect(this, 1);
    StopEffect(this, 2);
    StopEffect(this, 15);
    StopEffect(this, 6);
    StopEffect(this, 10);
    StopEffect(this, 7);
    StopEffect(this, 8);
    StopEffect(this, 13);
    StopEffect(this, 12);
    StopEffect(this, 17);
    StopEffect(this, 11);
    StopEffect(this, 18);
    StopEffect(this, 19);
    StopEffect(this, 20);
    StopEffect(this, 21);
    StopEffect(this, 22);
    StopEffect(this, 23);
    StopEffect(this, 24);
    StopEffect(this, 25);
    if (m_scene500.m_kind70) m_scene500.Stop();
}

// Turns away from the target line, on the side the camera is or on the forced one.
void CameraDefault::StartTurn(float dt) {
    if (m_scene500.m_kind70 == 15) return;
    float sign = 1.0f;
    if (m_angle490 < 0.0f) sign = -1.0f;
    if (m_forceSide838) sign = m_side83c ? 1.0f : -1.0f;
    m_turn49c = GetTurnRate(dt) * sign;
}

float CameraDefault::GetAngleLimit(float t) {
    if (t < 0.0f || t >= 1.0f) t = m_distanceBlend3b4;
    const CameraSkillData* data = m_data3c0;
    if (!data) return 0.0f;
    const float nearest = data->m_near004.kinds2c[m_kind3b0].angle04;
    const float farthest = data->m_far084.kinds2c[m_kind3b0].angle04;
    return Blend(nearest, farthest, t);
}

float CameraDefault::GetPitchLimit() {
    const CameraSkillData* data = m_data3c0;
    if (!data) return 45.0f;
    float nearest;
    float farthest;
    if (m_direction440.y > 0.0f) {
        nearest = data->m_near004.pitchUp20;
        farthest = data->m_far084.pitchUp20;
    } else if (m_direction440.y < 0.0f) {
        nearest = data->m_near004.pitchDown28;
        farthest = data->m_far084.pitchDown28;
    } else {
        return 45.0f;
    }
    return Blend(nearest, farthest, m_heightBlend3b8);
}

float CameraDefault::GetTurnRate(float) {
    const CameraSkillData* data = m_data3c0;
    if (!data) return 2.0f;
    return ZeroIfInvalid(BlendRef(data->m_near004.turnRate08, data->m_far084.turnRate08, m_distanceBlend3b4) *
                         (1.0f / 300.0f));
}

void CameraDefault::GetTargetPosition(Eva::EmVector* out, Mob* mob) {
    if (!mob) return;
    CameraLookObject* object = GetLookObject(mob);
    if (object->GetFirst()) {
        *out = object->GetFirstPosition();
    } else if (object->GetSecond()) {
        *out = object->GetSecondPosition();
    } else if (object->GetThird()) {
        *out = object->GetThirdPosition();
    } else {
        const int kind = m_kind3b0;
        Mob* target = GetTarget();
        if (kind != 5) {
            CameraBase::vf62(out, target);
        } else {
            CameraBase::vf63(out, target);
        }
    }
}

int CameraDefault::IsTargetNear() {
    if (m_kind3b0 == 5 || m_kind3b0 == 6) return 0;
    if (!m_target3a8) return 0;
    const Eva::EmVector position = m_position400;
    Eva::EmVector target = m_target420;
    Eva::EmVector flat;
    flat.x = position.x;
    flat.y = 0.0f;
    flat.z = position.z;
    flat.w = position.w;
    target.y = 0.0f;
    if (Length(Sub(flat, target)) < m_data3c0->m_near004.distance00 * 0.5f) return 1;
    return 0;
}

void CameraDefault::KeepOutOfWalls(float dt) {
    CameraBattleSystem* battle = g_1415681c0;
    if (battle && (battle->m_word6f28 || !(battle->m_flags24 & 0x8000))) return;
    const Eva::EmVector position = m_camera008->GetPosition();
    Eva::EmVector interest = m_camera008->GetInterest();
    Eva::EmVector stop = position;
    Eva::EmVector normal;
    Eva::EmVector dir;
    float distance;
    if (!m_target3a8) {
        StopAtWall(&m_position400, &stop, &normal, GetWallDistance(1));
        if (!m_fixedTurn4d8) {
            if (!IsSamePoint(stop, position, 1.1920929e-07f)) {
                if (SlideAlongWall(dt, Length(Sub(position, stop)), &normal)) {
                    // Do the input turn again with the new angles.
                    Eva::EmVector turned = m_inputPosition810;
                    Eva::EmVector turnedInterest = m_inputInterest820;
                    m_camera008->SetPosition(turned);
                    m_camera008->SetInterest(turnedInterest);
                    TurnPosition(&turned, &m_position400);
                    TurnInterest(&turnedInterest, &m_position400);
                    stop = turned;
                    StopAtWall(&m_position400, &stop, GetWallDistance(1));
                }
            } else {
                m_sliding800 = 0;
                m_slideSide804 = 1.0f;
            }
        }
        m_camera008->SetPosition(stop);
        m_wallPosition4f0 = stop;
        distance = Max(Length(Sub(position, stop)), 0.0f);
        dir = Normalized(Sub(m_position400, position));
        distance += GetWallDistance(1);
    } else {
        if (!IsTargetNear() && StopAtHit(&interest, &stop, &normal, GetWallDistance(1)) &&
            Abs(Dot(Eva::EmMathConst::vY, normal)) < 0.8f) {
            // Look on which side of the subject there is more room.
            const float stopLength = LengthSquared(Sub(stop, interest));
            const float angle = atan2f(stopLength, LengthSquared(Sub(position, interest)) + stopLength);
            const float limit = Max(GetAngleLimit(1.0f) * kDegToRad, 0.0f);
            Eva::EmVector way = Sub(m_position400, m_target420);
            const float length = Max(Length(way), 4.0f);
            NormalizeParts(&way);
            const Eva::EmVector behind = Add(m_position400, Mul(length, way));
            float turn = limit - angle;
            Eva::EmMatrix matrix;
            SetRotationY(&matrix, limit);
            const Eva::EmVector left = Sub(behind, Mul(length, TransformNormal(way, matrix)));
            Eva::EmVector hit = left;
            StopAtHit(&behind, &hit, GetWallDistance(1));
            const Eva::EmVector leftMove = Sub(hit, left);
            SetRotationY(&matrix, -limit);
            const Eva::EmVector right = Sub(behind, Mul(length, TransformNormal(way, matrix)));
            hit = right;
            StopAtHit(&behind, &hit, GetWallDistance(1));
            const Eva::EmVector rightMove = Sub(hit, right);
            if (LengthSquared(leftMove) >= LengthSquared(rightMove)) turn = angle - limit;
            m_angle490 += turn * 0.2f;
        }
        dir = Normalized(m_direction440);
        stop = position;
        StopAtWall(&m_position400, &stop, GetWallDistance(1));
        distance = Length(Sub(position, stop));
        if (distance > 1.1920929e-07f) stop = Add(stop, Mul(0.5f, Sub(m_position400, stop)));
        m_camera008->SetPosition(stop);
        m_wallPosition4f0 = stop;
        distance = Max(distance, 0.0f);
    }
    interest = Add(interest, Mul(distance, dir));
    m_camera008->SetInterest(interest);
}

// Keeps the direction from being too steep. Returns how much farther the camera has to be.
float CameraDefault::LimitPitch(Eva::EmVector* dir) {
    const float distance = Length(Sub(m_target420, m_position400));
    if (distance < m_data3c0->m_near004.height18) return 0.0f;
    Eva::EmVector flat = *dir;
    flat.y = 0.0f;
    NormalizeParts(&flat);
    float angle = acosf(Clamp(Dot(flat, *dir), -1.0f, 1.0f));
    if (IsInfinite(angle)) angle = 0.0f;
    if (IsNan(angle)) return 0.0f;
    if (angle <= 0.00001f) return 0.0f;
    float limit = Min(GetPitchLimit() * kDegToRad, angle);
    angle -= limit;
    if (limit < 85.0f * kDegToRad) {
        if (dir->y < 0.0f) limit = -limit;
        const Eva::EmVector side = Cross(flat, Eva::EmMathConst::vY);
        Eva::EmMatrix matrix;
        RotationAxis(&matrix, &side, limit);
        flat = TransformNormal(flat, matrix);
        NormalizeParts(&flat);
        *dir = flat;
    }
    const CameraSkillData* data = m_data3c0;
    const float length = Min(data->m_far084.height18, distance);
    float range = (90.0f - GetPitchLimit()) * kDegToRad;
    if (!(angle > 0.00001f || angle < -0.00001f)) return 0.0f;
    if (range <= 0.00001f) range = 1.0f;
    float over = angle / range;
    if (IsInfinite(over)) over = 0.0f;
    if (IsNan(over)) over = 0.0f;
    float rate = 0.0f;
    if (data) {
        const float height = m_position400.y - m_target420.y;
        if (height < 0.0f) {
            rate = Blend(data->m_near004.distanceBelow1c, data->m_far084.distanceBelow1c, m_heightBlend3b8);
        } else if (height > 0.0f) {
            rate = Blend(data->m_near004.distanceAbove24, data->m_far084.distanceAbove24, m_heightBlend3b8);
        }
    }
    return rate * length * over;
}

void CameraDefault::KeepAboveGround() {
    if (m_word310 || !m_subject3a0) return;
    Eva::EmVector position = m_camera008->GetPosition();
    m_camera008->GetInterest();
    const float ground = HasGround(m_subject3a0) ? GetGroundHeight(m_subject3a0) : -9999.0f;
    if (position.y > ground && position.y < ground + 0.1f) {
        position.y = ground + 0.1f;
    } else if (position.y < ground && position.y > ground - 0.3f) {
        position.y = ground - 0.3f;
    } else {
        return;
    }
    m_camera008->SetPosition(position);
    SnapRates(0);
}

// Changes the fog and shadows while the camera is below the ground.
void CameraDefault::UpdateUnderGround() {
    EventCameraRequestOwner* owner = g_14157f5b8;
    if (m_clearFog7e0) {
        sub_1402d1160(owner, m_word2f8 != 0, 0, m_word2f8 ? 0xfffdffff : -1, 0);
        m_clearFog7e0 = 0;
    }
    if (m_word310 || !m_subject3a0) return;
    const Eva::EmVector position = m_camera008->GetPosition();
    m_camera008->GetInterest();
    const float ground = HasGround(m_subject3a0) ? GetGroundHeight(m_subject3a0) : -9999.0f;
    const float height = position.y;
    int under = ground > height;
    if (IsState51Or52(m_subject3a0)) {
        CameraRayHit hit;
        Eva::EmVector stop = Eva::EmMathConst::vZero;
        const Eva::EmVector from = position;
        Eva::EmVector to;
        to.x = position.x;
        to.y = 200.0f;
        to.z = position.z;
        to.w = position.w;
        if (sub_1401441f0(&from, &to, 0x1b, &stop, nullptr, &hit) && hit.m_bodies28[1].m_surface0c == 6) under = 1;
        to.y = -200.0f;
        if (sub_1401441f0(&from, &to, 0x1b, &stop, nullptr, &hit) && hit.m_bodies28[1].m_surface0c == 6) under = 0;
    } else if (height > ground && height < ground + 0.1f) {
        under = 0;
    } else if (height < ground && height > ground - 0.1f) {
        under = 1;
    }
    if (m_word2f8 != under) {
        sub_1402d1160(owner, under ? 1 : 0, 0, under ? 0xfffdffff : -1, 0);
    }
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    if (scene) {
        Common::ShadowParam param;
        scene->GetShadowParam(param);
        param.force_scene_min_y = under == 0;
        scene->SetShadowParam(param);
    }
    if (under) {
        MassPtcl::MassiveParticlesInterface* particles = MassPtcl::MassiveParticlesInterface::GetInstancePtr();
        if (particles) particles->RequestSkipRender();
    }
    m_word2f8 = under;
}

// Without a target, looks along a direction.
void CameraDefault::ResetTarget(const Eva::EmVector* dir) {
    if (!m_target3a8 && m_subject3a0) {
    m_target420 = Add(*dir, m_position400);
    m_target420.w = 1.0f;
    m_lastTarget430 = m_target420;
    m_angle490 = 0.0f;
    m_angleLimit494 = 0.0f;
    m_kind3b0 = GetViewKind(m_subject3a0);
    m_vector030.x = 0.0f;
    m_vector030.y = 0.0f;
    }
}

// Keeps the angle to the target line while the subject and the target move.
void CameraDefault::UpdateAngle(float dt) {
    const Eva::EmVector way = Sub(m_target420, m_position400);
    const Eva::EmVector lastWay = Sub(m_lastTarget430, m_lastPosition410);
    const float moved = LengthSquared(Sub(m_target420, m_lastTarget430));
    float change = 0.0f;
    const CameraSkillData* data = m_data3c0;
    float limit = data ? Blend(data->m_near004.kinds2c[m_kind3b0].angle04, data->m_far084.kinds2c[m_kind3b0].angle04,
                               m_distanceBlend3b4)
                       : 0.0f;
    limit = Max(limit * kDegToRad, 0.0f);
    m_angleLimit494 = limit;
    const Eva::EmVector dir = Normalized(way);
    const Eva::EmVector lastDir = Normalized(lastWay);
    if (IsTargetNear()) limit = g_nearAngleLimit141486d40;
    Eva::EmMatrix view = m_camera008->GetViewMatrix();
    InvertMatrix(&view, &view);
    if (Dot(view.Row(0), lastDir) * Dot(view.Row(0), dir) < 0.0f && moved < 25.0f) {
        // They changed sides on the screen.
        if (IsTargetNear()) {
            int mirror;
            if (View(m_subject3a0)->m_state15c0 == 4) {
                mirror = 1;
            } else {
                Mob* target = GetTarget();
                mirror = target && View(target)->m_state15c0 == 4 ? 1 : IsAnyCommandKind7();
            }
            if (mirror) {
                if (m_angle490 != 0.0f) {
                    const float sign = m_angle490 < 0.0f ? 1.0f : -1.0f;
                    m_angle490 = (g_nearAngleLimit141486d40 - Abs(m_angle490)) * sign;
                }
            } else {
                m_angle490 = -m_angle490;
            }
        } else {
            m_angle490 = -m_angle490;
        }
    }
    if (!IsAnyCommandKind7()) {
        if (m_angle490 == 0.0f) {
            m_lastPosition410 = m_camera008->GetPosition();
            const Eva::EmVector& interest = m_camera008->GetInterest();
            m_lastTarget430 = interest;
            m_direction440 = Sub(interest, m_lastPosition410);
            NormalizeParts(&m_direction440);
        }
        Eva::EmVector flat = Sub(m_target420, m_position400);
        Eva::EmVector lastFlat = Sub(m_lastTarget430, m_lastPosition410);
        flat.y = 0.0f;
        lastFlat.y = 0.0f;
        NormalizeParts(&flat);
        NormalizeParts(&lastFlat);
        Eva::EmVector middle = Add(flat, lastFlat);
        NormalizeParts(&middle);
        Eva::EmQuat turn;
        turn.v = _mm_setr_ps(flat.y * middle.z - flat.z * middle.y, flat.z * middle.x - flat.x * middle.z,
                             flat.x * middle.y - flat.y * middle.x, Dot(flat, middle));
        GetAxisAngle(&turn, nullptr, &change);
        if (change >= 3.1415927f) change -= 6.2831855f;
        if (IsNan(change)) change = 0.0f;
    }
    if (IsBacFrom300(m_subject3a0)) StartTurn(dt);
    if (m_effectFlags0e4 & 0x4000000) StartTurn(dt);
    if (IsAnyCommandKind7()) m_turn49c = 0.0f;
    m_angle490 = Clamp(m_turn49c + change + m_angle490, -limit, limit);
    if (m_turn49c != 0.0f) {
        if (m_turn49c < 0.0f) {
            if (m_angle490 < -m_angleLimit494 || m_angle490 > 0.0f) {
                m_angle490 = -m_angleLimit494;
                m_turn49c = 0.0f;
            }
        } else if (m_turn49c > 0.0f) {
            if (m_angle490 > m_angleLimit494 || m_angle490 < 0.0f) {
                m_angle490 = m_angleLimit494;
                m_turn49c = 0.0f;
            }
        }
    }
    if (IsTargetNear()) {
        // Go back slowly to the usual limit.
        float back = 0.0f;
        if (m_angle490 >= 0.0f) {
            if (m_angle490 > m_angleLimit494) back = -0.006f;
        } else if (m_angle490 < -m_angleLimit494) {
            back = 0.006f;
        }
        m_angle490 += back;
    }
}

void CameraDefault::UpdatePosition(float dt) {
    if (!m_subject3a0) return;
    UpdateSubjectView();
    UpdateTarget();
    m_lastPosition410 = m_position400;
    m_lastTarget430 = m_target420;
    vf62(&m_position400, m_subject3a0);
    GetTargetPosition(&m_target420, m_subject3a0);
    if (View(m_subject3a0)->m_charaId0bc == 0x3a) m_position400.y -= 1.0f;
    if (!m_target3a8) {
        m_position400.y += m_subject3a0 ? m_dataCommon3d0->m_near004.kinds2c[m_kind3b0].height08 : 0.0f;
        m_position400.w = 1.0f;
        m_target420 = Add(m_target420, Sub(m_position400, m_lastPosition410));
    } else {
        CameraMobView* target = View(m_subject3a0)->GetTarget();
        if (target && target->m_charaId0bc == 0x3a) m_target420.y -= 1.0f;
    }
    LowerTarget(m_position400.y, &m_target420.y);
    if (m_target3a8) UpdateAngle(dt);
    UpdateDirection(dt);

    const Eva::EmVector way = Sub(m_target420, m_position400);
    Eva::EmVector half = Mul(0.5f, way);
    float distance = Length(half);
    distance += m_target3a8 ? 0.0f : m_dataCommon3d0->m_near004.kinds2c[m_kind3b0].distanceRate00;
    half.y = Abs(m_direction440.y) * half.y;
    GetBacId(m_subject3a0);
    if (m_subject3a0->GetSkillType() != -1) {
        reinterpret_cast<MobAction*>(&m_subject3a0->m_sub11d0)->GetCurrentBacBaseId();
        const int skill = m_subject3a0->Func0C8770();
        if (skill == 5190 || skill == 5490 || skill == 5491) distance += 5.0f;
    }
    const float extra = LimitPitch(&m_direction440);
    const Eva::EmVector middle = Add(m_position400, half);
    const CameraSkillData* data = m_data3c0;
    const float height = data ? Blend(data->m_near004.kinds2c[m_kind3b0].height08,
                                      data->m_far084.kinds2c[m_kind3b0].height08, m_heightBlend3b8)
                              : -0.25f;
    distance = distance * 1.2f + 3.0f + extra;
    Eva::EmVector center;
    center.x = middle.x;
    center.y = middle.y;
    center.z = middle.z;
    center.w = 1.0f;
    m_offset450.y = height - 0.25f;
    const Eva::EmVector behind = Add(Sub(center, Mul(distance, m_direction440)), m_offset450);
    Eva::EmVector position;
    position.x = behind.x;
    position.y = behind.y;
    position.z = behind.z;
    position.w = 1.0f;
    const float distanceRate = data ? (data->m_far084.kinds2c[m_kind3b0].distanceRate00 -
                                       data->m_near004.kinds2c[m_kind3b0].distanceRate00) * m_distanceBlend3b4 +
                                          data->m_near004.kinds2c[m_kind3b0].distanceRate00
                                    : 1.0f;
    Eva::EmVector back = Sub(position, m_position400);
    const float length = Length(back);
    NormalizeParts(&back);
    position = Add(m_position400, Mul(length * distanceRate, back));
    m_lastInterest4b0 = m_interest4c0;
    const float interestRate = data ? Blend(data->m_near004.interestRate04, data->m_far084.interestRate04,
                                            m_distanceBlend3b4)
                                    : 0.5f;
    Eva::EmVector interest = Add(m_position400, Mul(interestRate, way));
    interest.w = 1.0f;
    if (m_target3a8) {
        Eva::EmVector toCamera = Sub(position, interest);
        NormalizeParts(&toCamera);
        interest = Add(interest, Mul(1.7f, toCamera));
        const float above = m_position400.y - m_target420.y;
        float heightRate = 0.0f;
        if (data) {
            if (above < -3.0f) {
                heightRate = data->m_near004.heightRate10;
            } else if (above > 3.0f) {
                heightRate = data->m_far084.heightRate10;
            }
        }
        position.y -= above * heightRate;
    }
    const Eva::EmVector& zero = Eva::EmMathConst::vZero;
    if (zero.x == m_lastInterest4b0.x && zero.y == m_lastInterest4b0.y && zero.z == m_lastInterest4b0.z &&
        zero.w == m_lastInterest4b0.w) {
        m_lastInterest4b0 = interest;
    }
    m_interest4c0 = interest;
    if (m_smooth7e4 && m_target3a8) position = Lerp(m_shownPosition470, position, data->m_near004.followRate0c);
    m_camera008->SetPosition(position);
    m_camera008->SetInterest(m_interest4c0);
}

// Turns the direction towards the target line, off by the angle.
void CameraDefault::UpdateDirection(float dt) {
    Eva::EmVector goal = Sub(m_target420, m_position400);
    Normalize(&goal);
    Eva::EmMatrix matrix;
    SetRotationY(&matrix, m_angle490);
    goal = TransformNormal(goal, matrix);
    float rate = Clamp01(GetTurnRate(dt));
    m_directionRate4a0 = rate;
    if (m_scene500.m_kind70) m_directionRate4a0 = rate = 1.0f;
    if (m_snapDirection4d4) {
        m_directionRate4a0 = rate = 1.0f;
        m_snapDirection4d4 = 0;
    }
    m_direction440 = Lerp(m_direction440, goal, rate);
    NormalizeParts(&m_direction440);
}

// Turns the camera around the subject by stick and mouse while there is no target.
void CameraDefault::UpdateInput(float dt, const CameraStick* stick) {
    if (m_target3a8 || m_tracksEnabled0cc) return;
    if (g_1415681c0 && g_1415681c0->m_word6f28) return;
    Eva::EmVector position = m_camera008->GetPosition();
    Eva::EmVector interest = m_camera008->GetInterest();
    const float time = dt + dt;
    m_inputInterest820 = interest;
    m_inputPosition810 = position;
    m_stickTurn808 = 0.0f;
    if (m_fixedTurn4d8) {
        float yaw = m_vector030.y;
        const float goal = m_turnGoal4e0.y;
        if (Abs(yaw - goal) > 6.2831855f) yaw = goal;
        m_vector030.z = 0.0f;
        m_turnGoal4e0.z = 0.0f;
        m_vector030.y = (goal - yaw) * dt + yaw;
        m_vector030.x = (m_turnGoal4e0.x - m_vector030.x) * dt + m_vector030.x;
    }
    if (stick) {
        const Eva::EmVector way = stick->m_stick110;
        if (Abs(way.y) > 0.05f) {
            m_vector030.x -= way.y * time * m_stickRate460.y * m_inputRate4a4 * m_dataCommon3d0->m_near004.turnRate08;
            const float limit = m_dataCommon3d0->m_near004.kinds2c[m_kind3b0].angle04;
            m_vector030.x = Clamp(m_vector030.x, limit * -kDegToRad, limit * kDegToRad);
        }
        if (Abs(way.x) > 0.05f) {
            const float turn = way.x * time * m_stickRate460.x * m_inputRate4a4 * m_dataCommon3d0->m_near004.turnRate08;
            m_stickTurn808 = Abs(turn);
            m_vector030.y += turn;
        }
        const float slide = m_slideTurn80c;
        m_slideTurn80c = slide * 0.7f;
        m_vector030.y += slide;
        const CameraMouse& mouse = reinterpret_cast<const CameraMouse&>(Drv::Mouse::GetInput(0));
        m_vector030.x += mouse.m_moveY0c * 0.05f * m_stickRate460.y * m_inputRate4a4 * m_dataCommon3d0->m_near004.turnRate08;
        const float limit = m_dataCommon3d0->m_near004.kinds2c[m_kind3b0].angle04;
        m_vector030.x = Clamp(m_vector030.x, limit * -kDegToRad, limit * kDegToRad);
        m_vector030.y += mouse.m_moveX08 * 0.005f * m_stickRate460.x * m_inputRate4a4 * m_dataCommon3d0->m_near004.turnRate08;
    }
    TurnPosition(&position, &m_position400);
    TurnInterest(&interest, &m_position400);
    if (m_smooth7e4) position = Lerp(m_shownPosition470, position, m_data3c0->m_near004.followRate0c);
    m_camera008->SetPosition(position);
    m_camera008->SetInterest(interest);
}
}}}
