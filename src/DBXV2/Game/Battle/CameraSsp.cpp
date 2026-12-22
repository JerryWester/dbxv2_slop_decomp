#include "Game/Battle/CameraSsp.h"
#include "Game/Battle/CameraInternal.h"
#include "Game/Common/CommonSceneShadow.h"
#include "Game/Common/Scene.h"
#include "MassPtcl/MassiveParticlesInterface.h"

namespace XG { namespace Game { namespace Battle {

// Partial views of other classes; names are GUESSES.
// The mobs that take part in an Ssp attack, at +0x4b40 of the battle.
struct CameraSspMembers {
    const Eva::EmVector* GetPosition(int index);  // 0x1401745a0
    int IsMember(int index);                      // 0x1401745c0
};
static inline CameraSspMembers* GetMembers(CameraBattleSystem* battle) {
    return reinterpret_cast<CameraSspMembers*>(reinterpret_cast<unsigned char*>(battle) + 0x4b40);
}

static inline float FixedToFloat(int fixed) {
    return static_cast<float>(fixed & 0xffff) * (1.0f / 65536.0f) + static_cast<float>(fixed >> 16);
}
static inline int FixedMul(int a, int b) { return static_cast<int>((static_cast<__int64>(a) * b) >> 16); }
static inline int FixedDiv(int a, int b) { return static_cast<int>((static_cast<__int64>(a) << 16) / b); }

static inline Eva::EmVector TurnedY(const Eva::EmVector& v, const Eva::EmMatrix& m) {
    Eva::EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.y), m.r[1]),
                                _mm_mul_ps(_mm_set1_ps(v.x), m.r[0])),
                     _mm_mul_ps(_mm_set1_ps(v.z), m.r[2]));
    return r;
}

inline int CameraSsp::GetStepDuration(const std::vector<Step>& steps) const {
    return FixedMul(steps[m_step3a4].length04, m_duration3ac);
}

CameraSsp::CameraSsp() : m_time3a8(0), m_duration3ac(0) {
    m_steps3f0[0].push_back(Step(STEP_TURN_TO_TARGET, 0x10000));
    m_steps3f0[1].push_back(Step(STEP_PASS_BEHIND, 0x8000));
    m_steps3f0[1].push_back(Step(STEP_TURN_AROUND_FAST, 0x8000));
    m_steps3f0[2].push_back(Step(STEP_PASS_ASIDE, 0x8000));
    m_steps3f0[2].push_back(Step(STEP_TURN_AROUND_SLOW, 0x8000));
    CameraSsp::vf01();
}

void CameraSsp::Stop(int sequence) {
    if (m_sequence3a0 == sequence) {
        m_subject3b0 = nullptr;
        m_target3b8 = nullptr;
    }
}

int CameraSsp::vf25() { return m_subject3b0 != nullptr; }

void CameraSsp::vf01() {
    CameraBase::vf01();
    m_positionRate040 = 1.0f;
    m_interestRate044 = 1.0f;
    m_sequence3a0 = 0;
    m_step3a4 = 0;
    m_time3a8 = 0;
    m_duration3ac = 0;
    m_subject3b0 = nullptr;
    m_target3b8 = nullptr;
    m_progress3c0 = 0.0f;
    m_value3c4 = 0;
    m_startPosition3d0 = m_camera008->GetPosition();
    m_startInterest3e0 = m_camera008->GetInterest();
}

void CameraSsp::Start(const StartParam* param) {
    if (!param->m_subject08) return;
    vf01();
    m_sequence3a0 = param->m_sequence00;
    m_duration3ac = param->m_duration18;
    m_subject3b0 = param->m_subject08;
    m_target3b8 = param->m_target10;
    m_value3c4 = param->m_value1c;
    Eva::EmCamera* camera = g_14157f168->GetCamera();
    if (camera) {
        CopyCamera(m_camera008, camera);
        m_startPosition3d0 = camera->GetPosition();
        m_startInterest3e0 = camera->GetInterest();
    }
}

void CameraSsp::vf02(float dt, unsigned __int64 pad, void*) {
    if (!vf25()) return;
    const std::vector<Step>& steps = m_steps3f0[m_sequence3a0];
    Eva::EmVector position = m_camera008->GetPosition();
    Eva::EmVector interest = m_camera008->GetInterest();
    switch (steps[m_step3a4].kind00) {
    case STEP_TURN_TO_TARGET: {
        if (!m_target3b8) return;
        Eva::EmVector center;
        Eva::EmVector target;
        vf62(&center, m_subject3b0);
        vf62(&target, m_target3b8);
        Eva::EmVector way = Sub(m_startInterest3e0, m_startPosition3d0);
        Normalize(&way);
        Eva::EmVector wayTo = Sub(target, center);
        Normalize(&wayTo);
        const float positionDistance = Length(Sub(m_startPosition3d0, center));
        const float interestDistance = Length(Sub(m_startInterest3e0, center));
        const float rate = Min(FixedToFloat(m_time3a8) * 0.1f, 0.8f);
        way = Add(way, Mul(rate, Sub(wayTo, way)));
        interest = Add(Mul(interestDistance, way), center);
        position = Sub(center, Mul(positionDistance, way));
        StopAtWall(&center, &position, GetWallDistance(0));
        break;
    }
    case STEP_BLEND_TO_TARGET: {
        if (!m_target3b8) return;
        Eva::EmVector center;
        Eva::EmVector target;
        vf62(&center, m_subject3b0);
        vf62(&target, m_target3b8);
        Eva::EmVector way = Sub(target, center);
        Normalize(&way);
        Eva::EmVector wayFrom = Sub(m_startInterest3e0, m_startPosition3d0);
        Normalize(&wayFrom);
        way = Lerp(way, wayFrom, m_progress3c0);
        interest = Add(Mul(Length(Sub(m_startInterest3e0, center)), way), center);
        position = Sub(center, Mul(Length(Sub(m_startPosition3d0, center)), way));
        StopAtWall(&center, &position, GetWallDistance(0));
        break;
    }
    case STEP_PASS_BEHIND: {
        CameraBattleSystem* battle = g_1415681c0;
        float depth = 0.0f;
        float count = 0.0f;
        Eva::EmVector left(0.0f, 1.0f, 0.0f, 1.0f);
        Eva::EmVector right(0.0f, 1.0f, 0.0f, 1.0f);
        for (int i = 0; i < 14; ++i) {
            if (!GetMembers(battle)->IsMember(i)) continue;
            const Eva::EmVector base = View(m_subject3b0)->m_pos1a70;
            Eva::EmVector offset = Sub(*GetMembers(battle)->GetPosition(i), base);
            m_subject3b0->RemoveYaw(&offset);
            depth += offset.z;
            count += 1.0f;
            if (offset.x > right.x) {
                right.x = offset.x;
            }
            if (offset.x >= left.x) continue;
            left.x = offset.x;
        }
        depth /= count;
        right.z = depth - 3.0f;
        left.z = depth - 3.0f;
        const float t = FixedToFloat(FixedDiv(m_time3a8, GetStepDuration(steps)));
        position = Lerp(right, left, t * t);
        interest = Eva::EmVector(position.x, 1.0f, depth, 1.0f);
        m_subject3b0->RotateToWorld(&interest);
        m_subject3b0->RotateToWorld(&position);
        interest = Add(interest, View(m_subject3b0)->m_pos1a70);
        position = Add(position, View(m_subject3b0)->m_pos1a70);
        break;
    }
    case STEP_TURN_AROUND_FAST:
        interest = m_camera008->GetInterest();
        position = m_camera008->GetPosition();
        if (m_time3a8 <= (40 << 16)) {
            Eva::EmVector axis = Eva::EmMathConst::vY;
            m_subject3b0->RotateToWorld(&axis);
            Eva::EmMatrix turn;
            RotationAxis(&turn, &axis, 7.5f * kDegToRad);
            position = Add(TurnedY(Sub(m_camera008->GetPosition(), m_camera008->GetInterest()), turn), interest);
        }
        break;
    case STEP_PASS_ASIDE: {
        CameraBattleSystem* battle = g_1415681c0;
        float depth = 0.0f;
        float count = 0.0f;
        Eva::EmVector left(0.0f, 1.0f, 0.0f, 1.0f);
        Eva::EmVector right(0.0f, 1.0f, 0.0f, 1.0f);
        for (int i = 0; i < 14; ++i) {
            if (!GetMembers(battle)->IsMember(i)) continue;
            const Eva::EmVector base = View(m_subject3b0)->m_pos1a70;
            Eva::EmVector offset = Sub(*GetMembers(battle)->GetPosition(i), base);
            m_subject3b0->RemoveYaw(&offset);
            depth += offset.z;
            count += 1.0f;
            if (offset.x > right.x) {
                right.x = offset.x;
            }
            if (offset.x >= left.x) continue;
            left.x = offset.x;
        }
        depth /= count;
        right.z = depth;
        left.z = depth;
        const float t = FixedToFloat(FixedDiv(m_time3a8, GetStepDuration(steps)));
        position = Lerp(right, left, t * t);
        interest = Eva::EmVector(position.x, 1.0f, depth, 1.0f);
        position.x -= 3.0f;
        m_subject3b0->RotateToWorld(&interest);
        m_subject3b0->RotateToWorld(&position);
        interest = Add(interest, View(m_subject3b0)->m_pos1a70);
        position = Add(position, View(m_subject3b0)->m_pos1a70);
        break;
    }
    case STEP_TURN_AROUND_SLOW:
        interest = m_camera008->GetInterest();
        position = m_camera008->GetPosition();
        if (m_time3a8 <= (30 << 16)) {
            Eva::EmVector axis = Eva::EmMathConst::vY;
            m_subject3b0->RotateToWorld(&axis);
            Eva::EmMatrix turn;
            RotationAxis(&turn, &axis, 3.6f * kDegToRad);
            position = Add(TurnedY(Sub(m_camera008->GetPosition(), m_camera008->GetInterest()), turn), interest);
        }
        break;
    case STEP_LOOK_AT_TARGET: {
        CameraMobView* subject = View(m_subject3b0);
        if ((unsigned int)subject->m_targetMode2134 <= 1 && subject->m_target2020) {
            const int rate = FixedDiv(m_time3a8, GetStepDuration(steps));
            Eva::EmVector target;
            vf62(&target, reinterpret_cast<Mob*>(subject->m_target2020));
            const Eva::EmVector& from = m_camera008->GetInterest();
            interest = Add(Mul(FixedToFloat(rate), Sub(target, from)), from);
            position = m_camera008->GetPosition();
        }
        break;
    }
    }
    m_camera008->SetInterest(interest);
    m_camera008->SetPosition(position);

    const int duration = GetStepDuration(steps);
    const int step = static_cast<int>(dt * (60.0f * 65536.0f));
    m_time3a8 += step;
    m_progress3c0 += FixedToFloat(FixedDiv(step, duration));
    if (m_progress3c0 > 1.0f) m_progress3c0 = 1.0f;
    if (m_time3a8 >= duration) {
        ++m_step3a4;
        if (m_step3a4 >= steps.size()) {
            m_subject3b0 = nullptr;
            m_target3b8 = nullptr;
            return;
        }
        m_progress3c0 = 0.0f;
        m_time3a8 -= duration;
        if (steps[m_step3a4].flags08 & 1) {
            m_subject3b0 = m_target3b8;
            m_target3b8 = m_target3b8 ? reinterpret_cast<Mob*>(View(m_target3b8)->GetTarget()) : nullptr;
        }
    }
    CameraBase::vf02(dt, pad, nullptr);
    UpdateUnderGround();
}

void CameraSsp::UpdateUnderGround() {
    EventCameraRequestOwner* owner = g_14157f5b8;
    if (!owner) return;
    const Eva::EmVector position = m_camera008->GetPosition();
    m_camera008->GetInterest();
    CameraRayHit hit;
    Eva::EmVector stop = Eva::EmMathConst::vZero;
    const Eva::EmVector from = position;
    Eva::EmVector to;
    to = position;
    to.y = -200.0f;
    sub_1401441f0(&from, &to, 0x1b, &stop, nullptr, &hit);
    to.y = 200.0f;
    int under = 0;
    if (sub_1401441f0(&from, &to, 0x1b, &stop, nullptr, &hit) && hit.m_bodies28[1].m_surface0c == 6) under = 1;
    if (m_word2f8 != under) {
        if (under) {
            sub_1402d1160(owner, 1, 0, -1, 0);
        } else {
            sub_1402d1160(owner, 0, 0, -1, 0);
        }
    }
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    if (scene) {
        Common::ShadowParam param;
        scene->GetShadowParam(param);
        param.force_scene_min_y = under ^ 1;
        scene->SetShadowParam(param);
    }
    if (under) {
        MassPtcl::MassiveParticlesInterface* particles = MassPtcl::MassiveParticlesInterface::GetInstancePtr();
        if (particles) particles->RequestSkipRender();
    }
    m_word2f8 = under;
}
}}}
