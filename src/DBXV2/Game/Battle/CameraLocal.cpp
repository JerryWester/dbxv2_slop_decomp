#include "Game/Battle/CameraLocal.h"
#include "Game/Battle/CameraInternal.h"
#include "Game/Battle/MobAction.h"
#include "Game/Common/CommonSceneShadow.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/Scene.h"
#include "MassPtcl/MassiveParticlesInterface.h"

namespace XG { namespace Game { namespace Battle {

extern float g_nearAngleLimit141486d5c;  // 3.14159

int IsState19To21(int state);  // 0x1401208d0 (GUESS: name)
int IsCharaDM2(Mob* mob);      // 0x140279860, compares the character with the one named DM2

// Angles of a rotation, applied in the order x, y, z.
void GetEulerAngles(const Eva::EmQuat* q, float* x, float* y, float* z) {
    Eva::EmQuat n;
    const float square = q->x * q->x + q->y * q->y + q->z * q->z + q->w * q->w;
    if (square == 0.0f) {
        n = Eva::EmMathConst::qIdentity;
    } else {
        n.v = _mm_div_ps(q->v, _mm_set1_ps(sqrtf(square)));
    }
    const float x2 = n.x * n.x;
    const float y2 = n.y * n.y;
    const float z2 = n.z * n.z;
    const float xy = n.x * n.y;
    const float xz = n.x * n.z;
    const float yz = n.y * n.z;
    const float wx = n.w * n.x;
    const float wy = n.w * n.y;
    const float wz = n.w * n.z;
    const float m00 = 1.0f - ((y2 + y2) + (z2 + z2));
    const float m01 = (wz + wz) + (xy + xy);
    float m02 = xz - wy;
    m02 += m02;
    const float square02 = 1.0f - m02 * m02;
    *y = atan2f(-m02, square02 > 0.0f ? sqrtf(square02) : 0.0f);
    float sz = 0.0f;
    float cz = 1.0f;
    const float length = sqrtf(m01 * m01 + m00 * m00);
    if (length != 0.0f) {
        const float scale = 1.0f / length;
        sz = scale * m01;
        cz = scale * m00;
    }
    float m10 = xy - wz;
    m10 += m10;
    const float m11 = 1.0f - ((x2 + x2) + (z2 + z2));
    const float m20 = (wy + wy) + (xz + xz);
    float m21 = yz - wx;
    m21 += m21;
    *x = atan2f(sz * m20 - cz * m21, cz * m11 - sz * m10);
    *z = atan2f(sz, cz);
}

static inline int IsThrowAction(int action) {
    switch (action) {
    case 410:
    case 415:
    case 421:
    case 426:
        return 1;
    }
    return 0;
}

CameraLocal::CameraLocal()
    : m_subject3a0(nullptr), m_target3a8(nullptr), m_kind3b0(2), m_distanceBlend3b4(0.5f), m_heightBlend3b8(0.0f),
      m_data3c0(nullptr), m_dataSubject3c8(nullptr), m_dataKind5_3d0(nullptr), m_dataTarget12_3d8(nullptr),
      m_dataFight3e0(nullptr), m_dataKind6_3e8(nullptr), m_inputRate490(1.0f), m_wasFree4c0(1),
      m_snapDirection4c4(0), m_fixedTurn4c8(0), m_hover4f0(Eva::EmMathConst::vZero), m_clearFog500(0),
      m_smooth504(0), m_hoverTime508(0.0f), m_swap50c(0), m_swapped510(0), m_flags514(0), m_watch518(0),
      m_subjectIs12_51c(0), m_targetIs12_520(0) {
    CameraLocal::vf01();
    m_flags514 |= kAvoidWalls | kSwapInThrow;
}

CameraLocal::~CameraLocal() {}

// Without a target, looks along the direction.
__forceinline void CameraLocal::ResetTarget() {
    if (!m_target3a8 && m_subject3a0) {
        const Eva::EmVector target = Add(m_position3f0, m_direction430);
        Eva::EmVector* out = &m_target410;
        *out = target;
        out->w = 1.0f;
        m_lastTarget420 = *out;
        m_angle480 = 0.0f;
        m_angleLimit484 = 0.0f;
        m_kind3b0 = m_subject3a0->Func0C8360();
        m_vector030.x = 0.0f;
        m_vector030.y = 0.0f;
    }
}

void CameraLocal::vf03(unsigned __int64 arg) {
    vf62(&m_position3f0, m_subject3a0);
    GetTargetPosition(&m_target410, m_subject3a0);
    m_direction430 = Sub(m_target410, m_position3f0);
    NormalizeParts(&m_direction430);
    m_angle480 = 0.0f;
    UpdatePosition(0.0f);
    KeepAboveGround();
    KeepOutOfWalls(Common::GetFrameDelta());
    UpdateUnderGround();
    CameraBase::vf03(arg);
}

void CameraLocal::vf01() {
    CameraBase::vf01();
    m_lastPosition400 = m_position3f0 = Eva::EmMathConst::vW;
    m_target410 = Eva::EmMathConst::vW;
    m_target410.z = 0.1f;
    m_lastTarget420 = m_target410;
    m_direction430 = Eva::EmMathConst::vZ;
    m_shownPosition460 = Eva::EmMathConst::vW;
    m_shownInterest470 = Eva::EmMathConst::vW;
    m_positionRate040 = 0.5f;
    m_interestRate044 = 0.5f;
    m_offset440.Set(0.0f, -0.25f, 0.0f, 1.0f);
    m_angle480 = 0.0f;
    m_angleLimit484 = 0.0f;
    m_word494 = -1;
    m_turn488 = 0.0f;
    m_directionRate48c = 0.0f;
    m_lastInterest4a0 = Eva::EmMathConst::vZero;
    m_interest4b0 = Eva::EmMathConst::vZero;
    m_vector030.x = 0.0f;
    m_vector030.y = 0.0f;
    m_snapDirection4c4 = 0;
    m_camera008->SetFovY(m_camera008->GetFovY());
    m_wasFree4c0 = 1;
    if (m_subject3a0) {
        const Eva::EmVector from = View(m_subject3a0)->m_vector430;
        const Eva::EmVector to = Add(from, Mul(10.0f, m_subject3a0->GetDir()));
        vf22(&from, &to);
        m_direction430 = m_subject3a0->GetDir();
    }
    m_hover4f0 = Eva::EmMathConst::vZero;
    m_hoverTime508 = 0.0f;
    ResetTarget();
}

// Goes to the side of the target line that the point is on.
void CameraLocal::vf23(const Eva::EmVector* from) {
    Eva::EmVector way = Flat(Sub(m_position3f0, m_target410));
    Eva::EmVector to = Flat(Sub(*from, m_camera008->GetInterest()));
    NormalizeParts(&way);
    NormalizeParts(&to);
    Eva::EmVector side = Cross(way, Eva::EmMathConst::vY);
    NormalizeParts(&side);
    const float dot = Dot(side, to);
    m_angle480 = (dot > 0.0f ? -0.5f : 0.5f) * m_angleLimit484;
}

void CameraLocal::ShakePad(Mob* mob, int effect, float time, int /*flags*/) {
    if (time <= 0.0f) {
        m_effectFlags0e4 &= ~(1 << effect);
        vf05(0);
        return;
    }
    if (!g_1415681c0) {
        m_effectFlags0e4 &= ~(1 << effect);
        vf05(0);
        return;
    }
    if (!mob) {
        vf05(0);
        return;
    }
    switch (effect) {
    case 0:
    case 14:
        View(mob)->m_command4e8->ShakeWeak(time, 0);
        break;
    case 1:
        View(mob)->m_command4e8->ShakeMiddle(time, 0);
        break;
    case 2:
    case 15:
        View(mob)->m_command4e8->ShakeStrong(time, 0);
        break;
    }
}

void CameraLocal::vf26(int value) {
    m_clearFog500 = 1;
    m_word2f8 = value;
}

void CameraLocal::SetSubject(Mob* mob) {
    if (m_subject3a0 == mob) return;
    m_subject3a0 = mob;
    m_data3c0 = nullptr;
    if (!mob) return;
    CameraSkillTable* table = g_141568308->GetTable();
    m_data3c0 = m_dataSubject3c8 = GetSkillCamera(View(mob)->m_skillCamera0c8, table);
    if (!m_dataSubject3c8) m_data3c0 = m_dataSubject3c8 = GetSkillCamera(0, table);
    m_dataKind5_3d0 = GetSkillCamera(View(mob)->m_camera0cc, table);
    if (!m_dataKind5_3d0) m_dataKind5_3d0 = GetSkillCamera(0, table);
    m_dataTarget12_3d8 = GetSkillCamera(View(mob)->m_camera0d0, table);
    if (!m_dataTarget12_3d8) m_dataTarget12_3d8 = GetSkillCamera(0, table);
    m_dataFight3e0 = GetSkillCamera(1001, table);
    if (!m_dataFight3e0) m_dataFight3e0 = GetSkillCamera(0, table);
    m_dataKind6_3e8 = GetSkillCamera(View(mob)->m_camera0d4, table);
    if (!m_dataKind6_3e8) m_dataKind6_3e8 = GetSkillCamera(0, table);
}

void CameraLocal::vf22(const Eva::EmVector* from, const Eva::EmVector* to) {
    CameraBase::vf22(from, to);
    m_direction430 = Sub(*to, *from);
    m_direction430.y = 0.0f;
    NormalizeParts(&m_direction430);
    ResetTarget();
}

inline float CameraLocal::GetFovDegrees() {
    const CameraSkillData* data = m_data3c0;
    if (!data) return 30.0f;
    const float nearest = data->m_near004.fovY14;
    const float farthest = data->m_far084.fovY14;
    return Blend(nearest, farthest, m_distanceBlend3b4);
}

void CameraLocal::vf02(float dt, unsigned __int64 pad, void*) {
    if (!m_subject3a0) return;
    m_camera008->SetPosition(m_shownPosition460);
    m_camera008->SetInterest(m_shownInterest470);
    UpdateBlends();
    UpdatePosition(dt);
    m_shownPosition460 = m_camera008->GetPosition();
    m_shownInterest470 = m_camera008->GetInterest();
    UpdateHover();
    KeepAboveGround();
    KeepOutOfWalls(dt);
    UpdateUnderGround();
    if (m_target3a8 && !(m_effectFlags0e4 & 0xf0000540)) {
        const float fovY = m_fovY048;
        m_fovY048 = GetFovDegrees() * kDegToRad;
        CameraBase::vf02(dt, pad, nullptr);
        m_fovY048 = fovY;
    } else {
        CameraBase::vf02(dt, pad, nullptr);
    }
    UpdateTracks(dt);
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

void CameraLocal::UpdateBlends() {
    const CameraSkillData* data = m_data3c0;
    if (!data) {
        m_distanceBlend3b4 = 0.5f;
        m_heightBlend3b8 = 0.5f;
        return;
    }
    SetBlend(&m_distanceBlend3b4, Length(Sub(m_target410, m_position3f0)), data->m_near004.distance00,
             data->m_far084.distance00);
    SetBlend(&m_heightBlend3b8, Abs(m_target410.y - m_position3f0.y), data->m_near004.height18,
             data->m_far084.height18);
}

static __forceinline void StopEffect(CameraLocal* camera, int effect) {
    if (camera->m_effectFlags0e4 & (1 << effect)) camera->vf04(effect, -1.0f, 0, nullptr, nullptr);
}

void CameraLocal::StopEffects() {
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
}

// Looks from the target from now on, if there is a reason to. 1 if it does.
int CameraLocal::UpdateSwap() {
    Mob* target = static_cast<Mob*>(const_cast<void*>(m_target3a8));
    if (!target) return 0;
    if (m_flags514 & kFollowState32) {
        if (View(m_subject3a0)->m_state15c0 == 32) return 0;
        if (View(target)->m_state15c0 == 32) {
            m_snapDirection4c4 = 1;
            m_angle480 = (m_angle480 > 0.0f ? 3.1415927f : -3.1415927f) - m_angle480;
            m_subject3a0 = target;
            return 1;
        }
    }
    if (m_swap50c) {
        m_swap50c = 0;
        if (!m_swapped510) {
            m_subject3a0 = target;
            m_swapped510 = 1;
            return 1;
        }
    }
    if (m_flags514 & kWatchState32) {
        const int state = View(target)->m_state15c0;
        if (m_watch518) {
            if (state != 32) m_watch518 = 0;
        } else if (state == 32 && m_distanceBlend3b4 <= 0.0f) {
            m_watch518 = 1;
        }
    }
    if (m_distanceBlend3b4 <= 0.0f &&
        (IsState120650(View(m_subject3a0)->m_state15c0) || IsState19To21(View(m_subject3a0)->m_state15c0)) &&
        !IsState120650(View(target)->m_state15c0) && !IsState19To21(View(target)->m_state15c0)) {
        m_subject3a0 = target;
        return 1;
    }
    if (m_flags514 & kSwapInThrow) {
        const int action = View(target)->m_bacId1288;
        if (action == 410 || action == 415 || action == 421 || action == 426) {
            const Eva::EmVector way = Sub(m_position3f0, m_shownPosition460);
            const Eva::EmVector targetWay = Sub(m_target410, m_shownPosition460);
            if (LengthSquared(way) > LengthSquared(targetWay)) {
                m_subject3a0 = target;
                return 1;
            }
        }
    }
    return 0;
}

// 1 if the target changed.
int CameraLocal::UpdateTarget() {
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
    } else {
        Mob* mob = GetTarget();
        if (mob) {
            changed = m_target3a8 != mob;
            m_target3a8 = mob;
            m_kind3b0 = mob->Func0C8360();
        } else {
            return 0;
        }
    }
    if (changed) {
        if (m_kind3b0 == 5) {
            m_data3c0 = m_dataKind5_3d0;
        } else if (m_kind3b0 == 6) {
            m_data3c0 = m_dataKind6_3e8;
        } else {
            m_data3c0 = m_dataSubject3c8;
        }
        m_vector030 = Eva::EmMathConst::vW;
        m_angle480 = m_vector030.y;
        const Eva::EmVector& position = m_camera008->GetPosition();
        m_direction430 = Sub(m_camera008->GetInterest(), position);
        NormalizeParts(&m_direction430);
        ResetTarget();
    }
    return changed;
}

float CameraLocal::GetAngleLimit(float t) {
    const CameraSkillData* data = m_data3c0;
    if (!data) return 0.0f;
    if (t < 0.0f || t >= 1.0f) t = m_distanceBlend3b4;
    const float nearest = data->m_near004.kinds2c[m_kind3b0].angle04;
    const float farthest = data->m_far084.kinds2c[m_kind3b0].angle04;
    return Blend(nearest, farthest, t);
}

float CameraLocal::GetPitchLimit() {
    const CameraSkillData* data = m_data3c0;
    if (!data) return 45.0f;
    const float height = m_position3f0.y - m_target410.y;
    float nearest;
    float farthest;
    if (height < 0.0f) {
        nearest = data->m_near004.pitchUp20;
        farthest = data->m_far084.pitchUp20;
    } else if (height > 0.0f) {
        nearest = data->m_near004.pitchDown28;
        farthest = data->m_far084.pitchDown28;
    } else {
        return 45.0f;
    }
    return Blend(nearest, farthest, m_heightBlend3b8);
}

// How far the point the camera looks at is on the way to the target.
float CameraLocal::GetInterestRate() {
    const CameraSkillData* data = m_data3c0;
    if (!data) return 0.5f;
    if (m_watch518) return 1.0f;
    return BlendRef(data->m_near004.interestRate04, data->m_far084.interestRate04, m_distanceBlend3b4);
}

Mob* CameraLocal::GetTarget() {
    Mob* target = m_subject3a0->m_sub1fd0.GetTarget();
    Mob* linked = GetLinkedMob();
    if (linked) target = linked;
    if (!target) return static_cast<Mob*>(const_cast<void*>(m_target3a8));
    return target;
}

void CameraLocal::GetTargetPosition(Eva::EmVector* out, Mob* mob) {
    if (!mob) return;
    CameraLookObject* object = GetLookObject(mob);
    if (object->GetFirst()) {
        *out = object->GetFirstPosition();
    } else if (object->GetSecond()) {
        *out = object->GetSecondPosition();
    } else if (object->GetThird()) {
        *out = object->GetThirdPosition();
    } else {
        Mob* target = GetTarget();
        if (m_kind3b0 == 5) {
            CameraBase::vf63(out, target);
        } else {
            CameraBase::vf62(out, target);
            if (target && IsCharaDM2(target)) {
                CameraMobBody* body = View(target)->m_body4d8;
                const int bone = body->GetPartBone(6);
                body->GetPartPosition(out, bone);
            }
        }
    }
}

int CameraLocal::IsTargetNear() {
    if (m_kind3b0 == 5 || m_kind3b0 == 6) return 0;
    if (!m_target3a8) return 0;
    const Eva::EmVector position = m_position3f0;
    Eva::EmVector target = m_target410;
    Eva::EmVector flat;
    flat.x = position.x;
    flat.y = 0.0f;
    flat.z = position.z;
    flat.w = position.w;
    target.y = 0.0f;
    if (Length(Sub(flat, target)) < m_data3c0->m_near004.distance00 * 0.5f) return 1;
    return 0;
}

int CameraLocal::IsAnyThrowing() {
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
    return IsThrowAction(action) || IsThrowAction(targetAction);
}

void CameraLocal::KeepOutOfWalls(float) {
    if (g_1415681c0 && g_1415681c0->m_word6f28) return;
    const Eva::EmVector position = m_camera008->GetPosition();
    Eva::EmVector interest = m_camera008->GetInterest();
    if ((m_flags514 & kAvoidWalls) && !IsTargetNear()) {
        const Eva::EmVector center = interest;
        Eva::EmVector stop = position;
        Eva::EmVector normal;
        if (StopAtHit(&m_position3f0, &stop, &normal, GetWallDistance(0))) {
            if (Abs(Dot(Eva::EmMathConst::vY, normal)) < 0.9f) {
                // Try angles from one limit to the other; take the one nearest to the camera.
                const float limit = Max(GetAngleLimit(1.0f) * kDegToRad, 0.0f);
                Eva::EmVector way = Sub(m_position3f0, m_target410);
                const float length = Length(Sub(position, interest));
                NormalizeParts(&way);
                float nearest = 100000.0f;
                float best = 0.0f;
                int found = 0;
                int last = 0;
                float angle = limit;
                do {
                    if (-limit >= angle) last = 1;
                    angle = Max(-limit, angle);
                    Eva::EmMatrix matrix;
                    SetRotationY(&matrix, angle);
                    stop = Add(center, Mul(length, TransformNormal(way, matrix)));
                    if (!StopAtHit(&m_position3f0, &stop, GetWallDistance(0))) {
                        const float distance = LengthSquared(Sub(stop, position));
                        if (distance < nearest) {
                            nearest = distance;
                            best = angle;
                            found = 1;
                        }
                    }
                    angle -= 10.0f * kDegToRad;
                } while (!last);
                if (found) {
                    m_angle480 = (best - m_angle480) * 0.2f + m_angle480;
                } else if (m_flags514 & kSwapIfBlocked) {
                    m_swap50c = 1;
                }
            }
        } else {
            m_swapped510 = 0;
        }
    }
    const Eva::EmVector dir = Normalized(m_direction430);
    Eva::EmVector stop = position;
    StopAtWall(&m_position3f0, &stop, GetWallDistance(0));
    float distance = Length(Sub(position, stop));
    if (distance > 1.1920929e-07f) stop = Add(stop, Mul(0.5f, Sub(m_position3f0, stop)));
    m_camera008->SetPosition(stop);
    distance = Max(distance, 0.0f);
    m_wallPosition4e0 = stop;
    interest = Add(interest, Mul(distance, dir));
    m_camera008->SetInterest(interest);
}

// Keeps the direction from being too steep. Returns how much farther the camera has to be.
float CameraLocal::LimitPitch(Eva::EmVector* dir) {
    const float height = m_target410.y - m_position3f0.y;
    const float distance = Length(Sub(m_target410, m_position3f0));
    if (distance < m_data3c0->m_near004.height18) return 0.0f;
    Eva::EmVector flat = *dir;
    flat.y = 0.0f;
    NormalizeParts(&flat);
    float angle = acosf(Clamp(Dot(flat, *dir), -1.0f, 1.0f));
    if (IsInfinite(angle)) angle = 0.0f;
    if (IsNan(angle)) return 0.0f;
    if (angle <= 0.1f) return 0.0f;
    float limit = Min(GetPitchLimit() * kDegToRad, angle);
    angle -= limit;
    if (limit < 85.0f * kDegToRad) {
        if (height < 0.0f) limit = -limit;
        const Eva::EmVector side = Cross(flat, Eva::EmMathConst::vY);
        Eva::EmMatrix matrix;
        RotationAxis(&matrix, &side, limit);
        *dir = flat;
        *dir = TransformNormal(*dir, matrix);
        NormalizeVector(dir);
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
        const float above = m_position3f0.y - m_target410.y;
        if (above < 0.0f) {
            rate = Blend(data->m_near004.distanceBelow1c, data->m_far084.distanceBelow1c, m_heightBlend3b8);
        } else if (above > 0.0f) {
            rate = Blend(data->m_near004.distanceAbove24, data->m_far084.distanceAbove24, m_heightBlend3b8);
        }
    }
    return rate * length * over;
}

void CameraLocal::KeepAboveGround() {
    if (m_word310 || !m_subject3a0) return;
    Eva::EmVector position = m_camera008->GetPosition();
    m_camera008->GetInterest();
    const float ground = m_subject3a0->IsOverFloor() ? m_subject3a0->GetFloorHeight() : -9999.0f;
    if (ground < position.y && position.y < ground + 0.05f) {
        position.y = ground + 0.05f;
    } else if (ground > position.y && position.y > ground - 0.05f) {
        position.y = ground - 0.05f;
    } else {
        return;
    }
    m_camera008->SetPosition(position);
    SnapRates(0);
}

// Changes the fog and shadows while the camera is below the ground.
void CameraLocal::UpdateUnderGround() {
    EventCameraRequestOwner* owner = g_14157f5b8;
    if (m_clearFog500) {
        sub_1402d1160(owner, m_word2f8 != 0, 0, m_word2f8 ? 0xfffdffff : -1, 0);
        m_clearFog500 = 0;
    }
    if (m_word310 || !m_subject3a0) return;
    const Eva::EmVector position = m_camera008->GetPosition();
    m_camera008->GetInterest();
    const float ground = m_subject3a0->IsOverFloor() ? m_subject3a0->GetFloorHeight() : -9999.0f;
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
    } else if (ground < height && ground + 0.05f > height) {
        under = 0;
    } else if (ground > height && ground - 0.05f < height) {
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

// Keeps the angle to the target line while the subject and the target move.
void CameraLocal::UpdateAngle(float dt) {
    const Eva::EmVector way = Sub(m_target410, m_position3f0);
    const Eva::EmVector lastWay = Sub(m_lastTarget420, m_lastPosition400);
    const float moved = LengthSquared(Sub(m_target410, m_lastTarget420));
    float limit = GetAngleLimit(-1.0f) * kDegToRad > 0.0f ? GetAngleLimit(-1.0f) * kDegToRad : 0.0f;
    const int isNear = IsTargetNear();
    const Eva::EmVector dir = Normalized(way);
    const Eva::EmVector lastDir = Normalized(lastWay);
    m_angleLimit484 = limit;
    if (isNear) limit = g_nearAngleLimit141486d5c;
    Eva::EmMatrix view = m_camera008->GetViewMatrix();
    InvertMatrix(&view, &view);
    if (Dot(view.Row(0), lastDir) * Dot(view.Row(0), dir) < 0.0f && moved < 25.0f) {
        // They changed sides on the screen.
        Mob* target;
        if (isNear && (View(m_subject3a0)->m_state15c0 == 4 ||
                     ((target = GetTarget()) != nullptr && View(target)->m_state15c0 == 4) || IsAnyThrowing())) {
            if (m_angle480 != 0.0f) {
                const float sign = m_angle480 < 0.0f ? 1.0f : -1.0f;
                m_angle480 = (g_nearAngleLimit141486d5c - Abs(m_angle480)) * sign;
            }
        } else {
            m_angle480 = -m_angle480;
        }
    }
    if (m_angle480 == 0.0f) {
        // Start on the side the camera is.
        Eva::EmVector toTarget = Sub(m_target410, m_camera008->GetPosition());
        NormalizeParts(&toTarget);
        const Eva::EmVector& y = Eva::EmMathConst::vY;
        const Eva::EmVector down(-y.x, -y.y, -y.z, -y.w);
        const Eva::EmVector side = Cross(down, toTarget);
        m_angle480 = Dot(side, dir) * 0.0001f;
        if (IsInfinite(m_angle480)) m_angle480 = 0.0f;
        if (IsNan(m_angle480)) m_angle480 = 0.0f;
    }
    Eva::EmVector flat = Flat(Sub(m_target410, m_position3f0));
    Eva::EmVector lastFlat = Flat(Sub(m_lastTarget420, m_lastPosition400));
    NormalizeParts(&flat);
    NormalizeParts(&lastFlat);
    Eva::EmVector middle = Add(flat, lastFlat);
    NormalizeParts(&middle);
    Eva::EmQuat turn;
    turn.v = _mm_setr_ps(flat.y * middle.z - flat.z * middle.y, flat.z * middle.x - flat.x * middle.z,
                         flat.x * middle.y - flat.y * middle.x, Dot(flat, middle));
    float x;
    float change;
    float z;
    GetEulerAngles(&turn, &x, &change, &z);
    if (IsNan(change)) change = 0.0f;
    // Move out of the middle.
    if (Abs(m_angle480) < m_angleLimit484 * 0.2f) {
        change += (m_angle480 > 0.0f ? 0.01f : -0.01f) * m_angleLimit484;
    }
    const int isBac = IsBacFrom300(m_subject3a0);
    const float angle = m_angle480;
    if (isBac) m_turn488 = GetTurnRate(dt) * (angle < 0.0f ? -1.0f : 1.0f);
    if (m_effectFlags0e4 & 0x4000000) m_turn488 = GetTurnRate(dt) * (angle < 0.0f ? -1.0f : 1.0f);
    if (IsAnyThrowing()) m_turn488 = 0.0f;
    float next = m_turn488 + change + m_angle480;
    if (m_turn488 != 0.0f) {
        if (m_turn488 < 0.0f) {
            if (next < -m_angleLimit484 || next > 0.0f) {
                next = -m_angleLimit484;
                m_turn488 = 0.0f;
            }
        } else if (m_turn488 > 0.0f) {
            if (next > m_angleLimit484 || next < 0.0f) {
                next = m_angleLimit484;
                m_turn488 = 0.0f;
            }
        }
    }
    m_angle480 = Clamp(next, -limit, limit);
    if (isNear) {
        // Go back slowly to the usual limit.
        float back = 0.0f;
        if (m_angle480 >= 0.0f) {
            if (m_angle480 > m_angleLimit484) back = -0.006f;
        } else if (m_angle480 < -m_angleLimit484) {
            back = 0.006f;
        }
        m_angle480 += back;
    }
}

inline float CameraLocal::GetHeightOffset() {
    const CameraSkillData* data = m_data3c0;
    if (!data) return -0.25f;
    const float nearest = data->m_near004.kinds2c[m_kind3b0].height08;
    const float farthest = data->m_far084.kinds2c[m_kind3b0].height08;
    return Blend(nearest, farthest, m_heightBlend3b8);
}

inline float CameraLocal::GetDistanceRate() {
    const CameraSkillData* data = m_data3c0;
    if (!data) return 1.0f;
    const float nearest = data->m_near004.kinds2c[m_kind3b0].distanceRate00;
    return (data->m_far084.kinds2c[m_kind3b0].distanceRate00 - nearest) * m_distanceBlend3b4 + nearest;
}

void CameraLocal::UpdatePosition(float dt) {
    UpdateSwap();
    UpdateTarget();
    int subjectIs12 = 0;
    if (View(m_subject3a0)->m_flags0b0 & 0x10) subjectIs12 = m_subject3a0->GetFormKind() == 12;
    Mob* target = GetLinkedMob() ? GetLinkedMob() : GetTarget();
    int targetIs12 = 0;
    if (target && (View(target)->m_flags0b0 & 0x10)) targetIs12 = target->GetFormKind() == 12;
    if (m_subjectIs12_51c != subjectIs12 || m_targetIs12_520 != targetIs12) {
        const CameraSkillData* next;
        if (subjectIs12) {
            next = m_dataFight3e0;
        } else if (targetIs12) {
            next = m_dataTarget12_3d8;
            m_kind3b0 = 5;
        } else {
            next = m_dataSubject3c8;
        }
        m_data3c0 = next;
    }
    m_lastPosition400 = m_position3f0;
    m_lastTarget420 = m_target410;
    vf62(&m_position3f0, m_subject3a0);
    GetTargetPosition(&m_target410, m_subject3a0);
    if (View(m_subject3a0)->m_charaId0bc == 0x3a) m_position3f0.y -= 1.0f;
    if (m_target3a8) {
        Mob* mob = GetTarget();
        if (mob && View(mob)->m_charaId0bc == 0x3a) m_target410.y -= 1.0f;
    }
    LowerTarget(m_position3f0.y, &m_target410.y);
    if (m_target3a8) UpdateAngle(dt);
    UpdateDirection(dt);

    const Eva::EmVector way = Sub(m_target410, m_position3f0);
    Eva::EmVector part = Mul(m_watch518 ? GetInterestRate() : 0.5f, way);
    float distance = Length(part);
    part.y = Abs(m_direction430.y) * part.y;
    GetBacId(m_subject3a0);
    if (m_subject3a0->GetSkillType() != -1) {
        reinterpret_cast<MobAction*>(&m_subject3a0->m_sub11d0)->GetCurrentBacBaseId();
        const int skill = m_subject3a0->Func0C8770();
        if (skill == 5190 || skill == 5490 || skill == 5491) distance += 5.0f;
    }
    const float extra = LimitPitch(&m_direction430);
    const Eva::EmVector middle = Add(m_position3f0, part);
    const CameraSkillData* data = m_data3c0;
    m_offset440.y = GetHeightOffset() - 0.25f;
    distance = distance * 1.2f + 3.0f + extra;
    Eva::EmVector center;
    center.x = middle.x;
    center.y = middle.y;
    center.z = middle.z;
    center.w = 1.0f;
    Eva::EmVector behind = Sub(center, Mul(distance, m_direction430));
    behind = Add(behind, m_offset440);
    Eva::EmVector position;
    position.x = behind.x;
    position.y = behind.y;
    position.z = behind.z;
    position.w = 1.0f;
    if (m_watch518) {
        const Eva::EmVector close = Add(Sub(center, Mul(extra + 10.0f, m_direction430)), m_offset440);
        position.x = close.x;
        position.y = close.y;
        position.z = close.z;
    } else {
        const float distanceRate = GetDistanceRate();
        Eva::EmVector back = Sub(position, m_position3f0);
        const float length = Length(back);
        NormalizeParts(&back);
        position = Add(m_position3f0, Mul(length * distanceRate, back));
    }
    m_lastInterest4a0 = m_interest4b0;
    const Eva::EmVector point = Add(m_position3f0, Mul(GetInterestRate(), way));
    Eva::EmVector interest;
    interest.x = point.x;
    interest.y = point.y;
    interest.z = point.z;
    interest.w = 1.0f;
    if (m_target3a8) {
        Eva::EmVector toCamera = Sub(position, interest);
        NormalizeParts(&toCamera);
        interest.v = _mm_add_ps(interest.v, _mm_mul_ps(_mm_set1_ps(1.7f), toCamera.v));
        const float above = m_position3f0.y - m_target410.y;
        float heightRate = 0.0f;
        if (data) {
            if (above < -3.0f) {
                heightRate = data->m_near004.heightRate10;
            } else if (above > 3.0f) {
                heightRate = data->m_far084.heightRate10;
            }
        }
        position.y -= heightRate * above;
    }
    const Eva::EmVector& zero = Eva::EmMathConst::vZero;
    if (m_lastInterest4a0.x == zero.x && m_lastInterest4a0.y == zero.y && m_lastInterest4a0.z == zero.z &&
        m_lastInterest4a0.w == zero.w) {
        m_lastInterest4a0 = interest;
    }
    m_interest4b0 = interest;
    if (m_smooth504 && m_target3a8) position = Lerp(m_shownPosition460, position, data->m_near004.followRate0c);
    m_camera008->SetPosition(position);
    m_camera008->SetInterest(m_interest4b0);
}

// Turns the direction towards the target line, off by the angle.
void CameraLocal::UpdateDirection(float dt) {
    Eva::EmVector goal = Sub(m_target410, m_position3f0);
    Normalize(&goal);
    float rate = Clamp01(GetTurnRate(dt));
    const float angle = m_angle480;
    m_directionRate48c = rate;
    Eva::EmMatrix matrix;
    SetRotationY(&matrix, angle);
    goal = TransformNormal(goal, matrix);
    Eva::EmVector flat(m_direction430.x, 0.0f, m_direction430.z, 0.0f);
    NormalizeParts(&flat);
    Eva::EmVector flatGoal(goal.x, 0.0f, goal.z, 0.0f);
    NormalizeParts(&flatGoal);
    if (Dot(flat, flatGoal) < 0.0f) {
        // More than a quarter turn: choose the way around.
        Eva::EmMatrix step = Eva::EmMathConst::mIdentity;
        float left;
        float right;
        if (Abs(angle) > 1.5707963f) {
            left = 10.0f * kDegToRad;
            right = -10.0f * kDegToRad;
        } else {
            left = -10.0f * kDegToRad;
            right = 10.0f * kDegToRad;
        }
        if (!IsTargetNear()) SetRotationY(&step, m_angle480 <= 0.0f ? right : left);
        m_direction430 = TransformNormal(m_direction430, step);
        rate = m_directionRate48c;
    }
    if (m_snapDirection4c4) {
        m_directionRate48c = rate = 1.0f;
        m_snapDirection4c4 = 0;
    }
    m_direction430 = Lerp(m_direction430, goal, rate);
    NormalizeParts(&m_direction430);
}

// Slow swaying while the subject is in the air.
void CameraLocal::UpdateHover() {
    if (View(m_subject3a0)->m_flags54 & 0x30) {
        m_hoverTime508 += 0.06f * Common::GetFrameRateRatio();
        const float side = sinf(m_hoverTime508 + 1.5707963f) * 0.01f;
        const float height = cosf(m_hoverTime508) * 0.06f;
        Eva::EmVector up = Eva::EmMathConst::vY;
        const Eva::EmVector& from = m_camera008->GetPosition();
        Eva::EmVector dir = Flat(Sub(m_camera008->GetInterest(), from));
        NormalizeParts(&dir);
        Eva::EmMatrix matrix;
        SetRotationYDegrees(&matrix, 90.0f);
        dir = Transform(dir, matrix);
        up.y *= height;
        dir.x = -(dir.x * side);
        dir.z = -(dir.z * side);
        m_hover4f0 = Add(up, dir);
        Eva::EmVector position = Add(m_shownPosition460, Add(up, dir));
        position.w = 1.0f;
        Eva::EmVector interest = Add(m_shownInterest470, Add(up, dir));
        interest.w = 1.0f;
        m_camera008->SetPosition(position);
        m_camera008->SetInterest(interest);
    } else {
        m_hover4f0 = Eva::EmMathConst::vZero;
        m_hoverTime508 = 0.0f;
    }
}
}}}
