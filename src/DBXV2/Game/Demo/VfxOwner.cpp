#include "XG/Heap.h"
#include "Game/Demo/VfxOwner.h"
#include "Game/Common/Chara.h"
#include "Game/Common/FrameTiming.h"
#include "Eva/Skeleton.h"
#include <cmath>

namespace XG { namespace Game {
namespace Battle {
void SetRotationFromBasis(Eva::EmVector* out, const Eva::EmMatrix* basis);
void GetEulerAngles(const Eva::EmQuat* rotation, float* pitch, float* yaw, float* roll);
}
namespace Demo {

// C713: bounded caller view only; both providers remain external.
struct BattlePauseView { int IsPaused(); };
extern BattlePauseView* dat_1415681c0;
extern void* dat_1415681e0;
int sub_1403795a0(void* system);

namespace {

inline Eva::EmMatrix YawBasis(Common::IChara* chara) {
    Eva::EmMatrix basis;
    chara->vf62(basis);
    Eva::EmVector rotation;
    Battle::SetRotationFromBasis(&rotation, &basis);
    float length_squared = rotation.y * rotation.y + rotation.x * rotation.x +
                           rotation.z * rotation.z + rotation.w * rotation.w;
    Eva::EmQuat quaternion;
    if (length_squared == 0.0f) {
        quaternion = Eva::EmMathConst::qIdentity;
    } else {
        quaternion.v = _mm_div_ps(rotation.v, _mm_set1_ps(sqrtf(length_squared)));
    }
    float pitch, yaw, roll;
    Battle::GetEulerAngles(&quaternion, &pitch, &yaw, &roll);
    float sine = sinf(yaw);
    float cosine = cosf(yaw);
    Eva::EmMatrix turn = Eva::EmMathConst::mIdentity;
    turn.m[0][0] = turn.m[2][2] = cosine;
    turn.m[0][2] = -sine;
    turn.m[2][0] = sine;
    return turn;
}

}  // namespace

VfxOwner::~VfxOwner() {}

void VfxOwner::GetNodeLocalPosition(Eva::EmVector& out, unsigned int node) {
    if (m_chara08 != nullptr) {
        Eva::Skeleton* skeleton = m_chara08->vf166();
        if (skeleton != nullptr) {
            out = skeleton->GetNodeLocalTransform(node).translate;
        }
    }
}

void VfxOwner::vf09(void* out, unsigned int node) {
    if (m_chara08 != nullptr) {
        Eva::Skeleton* skeleton = m_chara08->vf166();
        if (skeleton != nullptr) {
            *static_cast<Eva::EmVector*>(out) = skeleton->GetNodeLocalTransform(node).rotate;
        }
    }
}

void VfxOwner::vf10(Eva::EmVector& out) {
    if (m_chara08 != nullptr) {
        Eva::EmMatrix turn = YawBasis(m_chara08);
        __m128 result = _mm_add_ps(_mm_mul_ps(_mm_setzero_ps(), turn.r[0]),
                                  _mm_mul_ps(_mm_setzero_ps(), turn.r[1]));
        result = _mm_add_ps(result, _mm_mul_ps(_mm_set1_ps(-1.0f), turn.r[2]));
        out.v = _mm_add_ps(result, turn.r[3]);
    } else {
        out = Eva::EmMathConst::vY;
    }
}

void VfxOwner::vf11(Eva::EmVector& out) {
    if (m_chara08 != nullptr) {
        Eva::EmMatrix turn = YawBasis(m_chara08);
        __m128 result = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(1.0f), turn.r[1]),
                                  _mm_mul_ps(_mm_setzero_ps(), turn.r[0]));
        result = _mm_add_ps(result, _mm_mul_ps(_mm_setzero_ps(), turn.r[2]));
        out.v = _mm_add_ps(result, turn.r[3]);
    } else {
        out = Eva::EmMathConst::vY;
    }
}

namespace {

// A factor in 16.16 fixed point, like Battle::MobStatusTime.
struct Rate16 {
    explicit Rate16(float rate) : value(static_cast<int>(rate * 65536.0f)) {}
    int value;
};

}  // namespace

Vfx::EffectSfix32 VfxOwner::GetMotionStep() {
    Vfx::EffectSfix32 step(static_cast<int>(Common::GetFrameDelta() * 3932160.0f));
    if (m_chara08 != nullptr) {
        const Rate16 rate(m_chara08->vf84());
        step.value = static_cast<int>((static_cast<long long>(rate.value) * step.value) >> 16);
    }
    if (sub_1403795a0(dat_1415681e0) != 0) {
        step.value = 0;
    }
    if (dat_1415681c0 != nullptr && dat_1415681c0->IsPaused() != 0) {
        step.value = 0;
    }
    return step;
}

void* VfxOwner::vf17() {
    return m_chara08 != nullptr ? m_chara08->vf112() : nullptr;
}

} } }  // namespace XG::Game::Demo
