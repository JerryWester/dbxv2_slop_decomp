#include "Game/Battle/CameraScouter.h"
#include "Game/Battle/Mob.h"

// External caller ABI declarations only: names/ownership and provider contracts
// remain unknown. No provider body, C-linkage assumption or implementation shim.
void sub_1400b6280(XG::Game::Battle::CameraScouter* self);
void sub_1400b70f0(XG::Game::Battle::CameraScouter* self);
void sub_1400b6da0(XG::Game::Battle::CameraScouter* self, unsigned __int64 arg);
void sub_14009c740(XG::Game::Battle::CameraScouter* self, unsigned __int64 arg,
                   XG::Eva::EmCamera* camera);
void sub_1400b6b00(XG::Game::Battle::CameraScouter* self, unsigned int arg);
void sub_1400b6920(XG::Game::Battle::CameraScouter* self);

namespace XG { namespace Game { namespace Battle {

CameraScouter::CameraScouter() : m_subject3a0(nullptr), m_word428(0x3f800000) {
    CameraBase::vf01();
    m_subject3a0 = nullptr;
    m_word3a8 = 0;
    m_vector3e0 = Eva::EmMathConst::vZero;
    const Eva::EmVector& z = Eva::EmMathConst::vZ;
    m_vector3f0.Set(-z.x, -z.y, -z.z, -z.w);
    m_vector400 = Eva::EmMathConst::vY;
    Eva::EmVector negativeZ(-z.x, -z.y, -z.z, -z.w);
    CameraBase::vf22(&Eva::EmMathConst::vZero, &negativeZ);
    m_word420 = 0x40800000;
    m_word424 = 0x41f00000;
    m_word42c = 0xffffffff;
    m_word430 = 0;
    m_word434 = 0xffffffff;
    m_word438 = 0;
}

void CameraScouter::vf01() {
    CameraBase::vf01();
    m_subject3a0 = nullptr;
    m_word3a8 = 0;
    m_vector3e0 = Eva::EmMathConst::vZero;
    const Eva::EmVector& z = Eva::EmMathConst::vZ;
    m_vector3f0.Set(-z.x, -z.y, -z.z, -z.w);
    m_vector400 = Eva::EmMathConst::vY;
    Eva::EmVector negativeZ(-z.x, -z.y, -z.z, -z.w);
    CameraBase::vf22(&Eva::EmMathConst::vZero, &negativeZ);
    m_word420 = 0x40800000;
    m_word424 = 0x41f00000;
    m_word42c = 0xffffffff;
    m_word430 = 0;
    m_word434 = 0xffffffff;
    m_word438 = 0;
}

void CameraScouter::vf02(float, unsigned __int64 arg2, unsigned int) {
    if (m_subject3a0 == nullptr) return;
    Eva::EmMatrix matrix;
    m_subject3a0->GetBody()->vf72(matrix, 2);
    const __m128 vector = m_vector3e0.v;
    const __m128 x = _mm_shuffle_ps(vector, vector, _MM_SHUFFLE(0, 0, 0, 0));
    const __m128 y = _mm_shuffle_ps(vector, vector, _MM_SHUFFLE(1, 1, 1, 1));
    const __m128 z = _mm_shuffle_ps(vector, vector, _MM_SHUFFLE(2, 2, 2, 2));
    __m128 result = _mm_add_ps(_mm_mul_ps(y, matrix.r[1]), _mm_mul_ps(x, matrix.r[0]));
    result = _mm_add_ps(result, _mm_mul_ps(z, matrix.r[2]));
    m_vector3b0.v = _mm_add_ps(result, matrix.r[3]);
    sub_1400b6280(this);
    if (m_word3a8 != 0) {
        sub_1400b70f0(this);
        m_camera008->SetPosition(m_vector3b0);
        m_camera008->SetInterest(m_vector3d0);
        m_camera008->SetUpVector(m_vector400);
    }
    sub_1400b6da0(this, arg2);
    sub_14009c740(this, m_word010, m_camera008);
    sub_1400b6b00(this, 1);
    sub_1400b6920(this);
    m_word310 = 1;
}

// vf03 definition deferred: the existing Mob target fields are private.
// C187 permits only MobBody::vf72 declaration; no access workaround is used.

void CameraScouter::vf22(const Eva::EmVector* arg1, const Eva::EmVector* arg2) {
    CameraBase::vf22(arg1, arg2);
    m_vector3e0 = Eva::EmMathConst::vZero;
    const Eva::EmVector& z = Eva::EmMathConst::vZ;
    m_vector3f0.Set(-z.x, -z.y, -z.z, -z.w);
    m_word420 = 0x40800000;
    m_word424 = 0x41f00000;
    m_vector3f0 = *arg2 - *arg1;
    float x = m_vector3f0.x, y = m_vector3f0.y, zz = m_vector3f0.z;
    __m128 length = _mm_sqrt_ss(_mm_set_ss((y*y + x*x) + zz*zz));
    // COMINEQ preserves the observed UCOMISS/JE zero-or-unordered guard.
    if (_mm_comineq_ss(length, _mm_setzero_ps())) {
        float scale = 1.0f / _mm_cvtss_f32(length);
        m_vector3f0.v = _mm_mul_ps(_mm_set1_ps(scale), m_vector3f0.v);
    }
    m_vector400 = Eva::EmMathConst::vY;
    x = m_vector400.x; y = m_vector400.y; zz = m_vector400.z;
    length = _mm_sqrt_ss(_mm_set_ss((y*y + x*x) + zz*zz));
    if (_mm_comineq_ss(length, _mm_setzero_ps())) {
        float scale = 1.0f / _mm_cvtss_f32(length);
        m_vector400.v = _mm_mul_ps(_mm_set1_ps(scale), m_vector400.v);
    }
    m_camera008->SetFovY(0.5235987901687622f);
}
}}}
