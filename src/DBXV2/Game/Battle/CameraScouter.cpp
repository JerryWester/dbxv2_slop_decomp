#include "Game/Battle/CameraScouter.h"
#include "Game/Battle/CameraInternal.h"
#include "Drv/Drv.h"
#include "Game/Common/CommonSceneShadow.h"
#include "Game/Common/Scene.h"
#include "MassPtcl/MassiveParticlesInterface.h"

namespace XG { namespace Game { namespace Battle {

CameraScouter::CameraScouter() : m_subject3a0(nullptr), m_inputRate428(1.0f) {
    CameraScouter::vf01();
}

void CameraScouter::vf03(unsigned __int64 pad) {
    if (!m_subject3a0) return;
    Eva::EmVector position;
    Eva::EmVector targetPosition;
    vf62(&position, m_subject3a0);
    CameraMobView* view = View(m_subject3a0);
    if ((unsigned int)view->m_targetMode2134 <= 1 && view->m_target2020) {
        vf62(&targetPosition, reinterpret_cast<Mob*>(view->m_target2020));
    }
    UpdateUnderGround(1);
    UpdateFilter();
    vf02(0.0f, pad, nullptr);
}

void CameraScouter::vf01() {
    CameraBase::vf01();
    m_subject3a0 = nullptr;
    m_target3a8 = nullptr;
    m_eyeOffset3e0 = Eva::EmMathConst::vZero;
    m_direction3f0 = Negate(Eva::EmMathConst::vZ);
    m_up400 = Eva::EmMathConst::vY;
    const Eva::EmVector interest = Negate(Eva::EmMathConst::vZ);
    CameraBase::vf22(&Eva::EmMathConst::vZero, &interest);
    m_turnRate420 = 4.0f;
    m_pitchLimit424 = 30.0f;
    m_filter42c = -1;
    m_lastFilter430 = 0;
    m_filterState434 = FILTER_NONE;
    m_filterFlag438 = 0;
}

void CameraScouter::vf26(int underGround) {
    m_word2f8 = underGround;
    m_lastFilter430 = 0;
    m_filterFlag438 = 0;
    m_filter42c = -1;
    m_filterState434 = FILTER_NONE;
}

void CameraScouter::SetSubject(Mob* mob) {
    m_subject3a0 = mob;
}

void CameraScouter::vf22(const Eva::EmVector* position, const Eva::EmVector* interest) {
    CameraBase::vf22(position, interest);
    m_eyeOffset3e0 = Eva::EmMathConst::vZero;
    m_direction3f0 = Negate(Eva::EmMathConst::vZ);
    m_turnRate420 = 4.0f;
    m_pitchLimit424 = 30.0f;
    m_direction3f0 = Sub(*interest, *position);
    NormalizeParts(&m_direction3f0);
    m_up400 = Eva::EmMathConst::vY;
    NormalizeParts(&m_up400);
    m_camera008->SetFovY(30.0f * kDegToRad);
}

static inline void TransformPosition(Eva::EmVector* v, const Eva::EmMatrix& m) {
    v->v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v->x), m.r[0]),
                                            _mm_mul_ps(_mm_set1_ps(v->y), m.r[1])),
                                 _mm_mul_ps(_mm_set1_ps(v->z), m.r[2])),
                      m.r[3]);
}

void CameraScouter::vf02(float, unsigned __int64 pad, void*) {
    if (!m_subject3a0) return;
    Eva::EmMatrix head;
    View(m_subject3a0)->m_body4d8->GetBoneMatrix(&head, 2);
    m_position3b0 = m_eyeOffset3e0;
    TransformPosition(&m_position3b0, head);
    UpdateTarget();
    if (m_target3a8) {
        FollowTarget();
        m_camera008->SetPosition(m_position3b0);
        m_camera008->SetInterest(m_interest3d0);
        m_camera008->SetUpVector(m_up400);
    }
    UpdateFreeLook(reinterpret_cast<const CameraStick*>(pad));
    CopyCamera(m_prevCamera010, m_camera008);
    UpdateUnderGround(1);
    UpdateFilter();
    m_word310 = 1;
}

// Returns 1 if the target changed.
int CameraScouter::UpdateTarget() {
    int isFirst = 0;
    int isChanged = 0;
    if (GetLookObject(m_subject3a0)->GetFirst()) {
        isFirst = m_target3a8 == nullptr;
        isChanged = m_target3a8 != GetLookObject(m_subject3a0)->GetFirst();
        m_target3a8 = GetLookObject(m_subject3a0)->GetFirst();
        GetTargetPosition(&m_targetPosition3c0);
    } else if (GetLookObject(m_subject3a0)->GetSecond()) {
        isFirst = m_target3a8 == nullptr;
        isChanged = m_target3a8 != GetLookObject(m_subject3a0)->GetSecond();
        m_target3a8 = GetLookObject(m_subject3a0)->GetSecond();
        GetTargetPosition(&m_targetPosition3c0);
    } else if (GetLookObject(m_subject3a0)->GetThird()) {
        isFirst = m_target3a8 == nullptr;
        isChanged = m_target3a8 != GetLookObject(m_subject3a0)->GetThird();
        m_target3a8 = GetLookObject(m_subject3a0)->GetThird();
        GetTargetPosition(&m_targetPosition3c0);
    } else if (View(m_subject3a0)->GetTarget()) {
        isFirst = m_target3a8 == nullptr;
        isChanged = m_target3a8 != View(m_subject3a0)->GetTarget();
        m_target3a8 = View(m_subject3a0)->GetTarget();
        GetTargetPosition(&m_targetPosition3c0);
    } else {
        isChanged = m_target3a8 != nullptr;
        m_target3a8 = nullptr;
    }
    if (!isChanged) return 0;
    if (isFirst) m_interest3d0 = m_targetPosition3c0;
    return isChanged;
}

void CameraScouter::GetTargetPosition(Eva::EmVector* position) {
    if (!m_subject3a0) return;
    if (GetLookObject(m_subject3a0)->GetFirst()) {
        *position = GetLookObject(m_subject3a0)->GetFirstPosition();
    } else if (GetLookObject(m_subject3a0)->GetSecond()) {
        *position = GetLookObject(m_subject3a0)->GetSecondPosition();
    } else if (GetLookObject(m_subject3a0)->GetThird()) {
        *position = GetLookObject(m_subject3a0)->GetThirdPosition();
    } else {
        Mob* target = reinterpret_cast<Mob*>(View(m_subject3a0)->GetTarget());
        CameraBase::vf62(position, target);
    }
}

// Turns the direction itself.
static inline void TurnDirection(Eva::EmVector* v, const Eva::EmMatrix& m) {
    v->v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v->x), m.r[0]),
                                 _mm_mul_ps(_mm_set1_ps(v->y), m.r[1])),
                      _mm_mul_ps(_mm_set1_ps(v->z), m.r[2]));
}
static inline void TransformTo(Eva::EmVector* out, const Eva::EmVector& v, const Eva::EmMatrix& m) {
    out->v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.y), m.r[1]),
                                   _mm_mul_ps(_mm_set1_ps(v.x), m.r[0])),
                        _mm_mul_ps(_mm_set1_ps(v.z), m.r[2]));
}
static inline float ClampCosine(const float& value) {
    if (value < -1.0f) return -1.0f;
    if (value > 1.0f) return 1.0f;
    return value;
}
static inline void NormalizeInOrder(Eva::EmVector* v) {
    const float x = v->x, y = v->y, z = v->z;
    const float length = sqrtf(x * x + y * y + z * z);
    if (length != 0.0f) v->v = _mm_mul_ps(_mm_set1_ps(1.0f / length), v->v);
}

static __forceinline Eva::EmQuat QuatFromAxis(const Eva::EmVector& axis, float angle) {
    const float s = sinf(angle * 0.5f);
    const float c = cosf(angle * 0.5f);
    Eva::EmQuat q;
    q.v = _mm_setr_ps(axis.x * s, axis.y * s, axis.z * s, c);
    return q;
}

// Adds to the turn what keeps the direction away from straight up and down.
void CameraScouter::LimitPitch(Eva::EmQuat* turn) {
    const float limit = m_pitchLimit424 * kDegToRad;
    Eva::EmVector direction = m_direction3f0;
    Eva::EmMatrix matrix;
    MatrixFromQuat(&matrix, turn);
    TurnDirection(&direction, matrix);
    NormalizeInOrder(&direction);
    const float down = acosf(ClampCosine(Dot(m_up400, direction)));
    if (limit > down) {
        Eva::EmQuat back = QuatFromAxis(Cross(direction, Negate(m_up400)), limit - down);
        MultiplyQuat(turn, &back);
    }
    const float up = acosf(Dot(Negate(m_up400), direction));
    if (limit > up) {
        Eva::EmQuat back = QuatFromAxis(Cross(direction, m_up400), limit - up);
        MultiplyQuat(turn, &back);
    }
}

// Sets the screen filter when it changes.
void CameraScouter::UpdateFilter() {
    if (m_filter42c != m_lastFilter430) {
        EventCameraRequestOwner* owner = g_14157f5b8;
        if (m_filter42c == -1) {
            sub_1402d1160(owner, m_word2f8 != 0, 0, m_word2f8 == 0 ? -1 : 0xfffdffff, 0);
            m_filterState434 = FILTER_OFF;
        } else {
            if (m_filterState434 == FILTER_NONE || m_filterState434 == FILTER_OFF) {
                switch (m_filter42c) {
                case 0x100:
                case 0x101:
                case 0x102:
                case 0x103:
                case 0x106:
                    m_filterState434 = FILTER_OTHER;
                    break;
                case 0x104:
                    m_filterState434 = FILTER_SCOUTER;
                    break;
                }
            }
            if (m_filterState434 != FILTER_NONE) {
                if (m_filterState434 == FILTER_OTHER) {
                    sub_1402d1160(owner, 0, 0, -1, 0);
                    sub_1402d1160(owner, m_filter42c, 0, 0x810c, 1);
                } else if (m_filterState434 == FILTER_SCOUTER) {
                    sub_1402d1160(owner, m_word2f8 != 0, 0, m_word2f8 == 0 ? -1 : 0xfffdffff, 0);
                    int parts = m_filterFlag438 == 0 ? 0x100 : 0x8100;
                    if (m_word2f8) {
                        sub_1402d1160(owner, 1, 0, 0xfffdffff, 0);
                    } else {
                        parts |= 0xc;
                    }
                    sub_1402d1160(owner, m_filter42c, 0, parts, 1);
                }
            }
        }
    }
    if (!m_filterFlag438 && m_filterState434 >= FILTER_SCOUTER) {
        if (m_word2f8 == 0) {
            sub_1402d1160(g_14157f5b8, 1, 0, 0xfffdffff, 0);
        } else {
            sub_1402d1160(g_14157f5b8, 0, 0, -1, 0);
        }
    }
    m_lastFilter430 = m_filter42c;
}

// Changes the filter and shadows while the camera is below the ground.
void CameraScouter::UpdateUnderGround(int) {
    if (!m_subject3a0) return;
    const Eva::EmVector position = m_camera008->GetPosition();
    m_camera008->GetInterest();
    const float ground = m_subject3a0->IsOverFloor() ? m_subject3a0->GetFloorHeight() : -9999.0f;
    int under = ground > position.y;
    if (position.y > ground && position.y < ground + 0.12f) {
        under = 0;
    } else if (position.y < ground && position.y > ground - 0.12f) {
        under = 1;
    }
    if ((unsigned int)m_filterState434 <= FILTER_SCOUTER && m_word2f8 != under) {
        EventCameraRequestOwner* owner = g_14157f5b8;
        int parts = 0x100;
        sub_1402d1160(owner, 0, 0, -1, 0);
        if (under) {
            sub_1402d1160(owner, 1, 0, 0xfffd7fff, 0);
        } else {
            parts |= 0xc;
        }
        if (m_filterFlag438) parts |= 0x8000;
        sub_1402d1160(owner, 0x104, 0, parts, 1);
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

// Without a target the pad's stick and the mouse turn the camera.
void CameraScouter::UpdateFreeLook(const CameraStick* pad) {
    if (m_target3a8) return;
    Eva::EmVector stick = Eva::EmMathConst::vZero;
    if (pad) stick = pad->m_stick110;
    const CameraMouse& mouse = reinterpret_cast<const CameraMouse&>(Drv::Mouse::GetInput(0));
    Eva::EmVector move = stick;
    move.x += mouse.m_moveX08 * 0.1f;
    move.y -= mouse.m_moveY0c * 0.1f;
    move.x *= m_stickRate410.x;
    move.y *= m_stickRate410.y;
    move = Mul(m_inputRate428 * m_turnRate420, move);
    Eva::EmQuat pitch = QuatFromAxis(Cross(m_up400, m_direction3f0), move.y * -kDegToRad);
    const Eva::EmQuat yaw = QuatFromAxis(m_up400, move.x * kDegToRad);
    LimitPitch(&pitch);
    Eva::EmQuat both = yaw;
    Eva::EmQuat turn = Eva::EmMathConst::qIdentity;
    both = *MultiplyQuat(&both, &pitch);
    MultiplyQuat(&turn, &both);
    Eva::EmMatrix matrix;
    MatrixFromQuat(&matrix, &turn);
    TransformTo(&m_direction3f0, m_direction3f0, matrix);
    const Eva::EmVector position = m_position3b0;
    const Eva::EmVector interest = Add(m_position3b0, Mul(11.0f, m_direction3f0));
    m_interest3d0 = interest;
    m_camera008->SetPosition(position);
    m_camera008->SetInterest(interest);
    m_camera008->SetUpVector(m_up400);
}

static inline void NormalizeAfter(Eva::EmVector* v) {
    const float x = v->x, y = v->y, z = v->z;
    const float length = sqrtf(x * x + y * y + z * z);
    if (length != 0.0f) v->v = _mm_mul_ps(v->v, _mm_set1_ps(1.0f / length));
}

// Moves the interest to the target, by 2 units a frame at most.
void CameraScouter::FollowTarget() {
    GetTargetPosition(&m_targetPosition3c0);
    Eva::EmVector step = Sub(m_targetPosition3c0, m_interest3d0);
    NormalizeAfter(&step);
    step = Mul(2.0f, step);
    if (Length(step) < Length(Sub(m_targetPosition3c0, m_interest3d0))) {
        m_interest3d0.v = _mm_add_ps(m_interest3d0.v, step.v);
    } else {
        m_interest3d0 = m_targetPosition3c0;
    }
    // Keep the interest from getting too near.
    const Eva::EmVector position = m_position3b0;
    Eva::EmVector flat = m_interest3d0;
    flat.y = 0.0f;
    const float x = position.x - flat.x;
    const float z = position.z - flat.z;
    if (x * x + z * z <= 1.6f * 1.6f) {
        Eva::EmVector away = Sub(Flat(position), flat);
        NormalizeAfter(&away);
        const Eva::EmVector back = Add(Flat(position), Mul(1.6f, Negate(away)));
        Eva::EmVector interest;
        interest.x = back.x;
        interest.z = back.z;
        interest.w = back.w;
        interest.y = m_interest3d0.y;
        m_interest3d0 = interest;
    }
    m_direction3f0 = Sub(m_interest3d0, position);
    NormalizeParts(&m_direction3f0);
}
}}}
