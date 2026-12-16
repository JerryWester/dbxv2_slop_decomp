#include "Game/Battle/CameraDefault.h"
#include "Game/Common/FrameTiming.h"

// External C++ caller-ABI boundaries only. Provider bodies, nominal types,
// complete write extents, ownership and exception contracts remain unrecovered.
void sub_140096130(void* storage);
void sub_140093360(void* storage);
void sub_1400a4880(XG::Game::Battle::CameraDefault* self, void* out,
                 XG::Game::Battle::Mob* subject);
void sub_1400a6470(XG::Game::Battle::CameraDefault* self, float value);
void sub_1400a57d0(XG::Game::Battle::CameraDefault* self);
void sub_1400a4a50(XG::Game::Battle::CameraDefault* self, float delta);
void sub_1400a58a0(XG::Game::Battle::CameraDefault* self);
void sub_1400a5c60(XG::Game::Battle::CameraDefault* self, void* direction);

namespace {
inline void NormalizeXYZ(XG::Eva::EmVector& value) {
    const float x = value.x, y = value.y, z = value.z;
    const __m128 length = _mm_sqrt_ss(_mm_set_ss((y*y + x*x) + z*z));
    // UCOMISS/JE skips both zero and unordered lengths in the owned callers.
    if (_mm_comineq_ss(length, _mm_setzero_ps())) {
        const float scale = 1.0f / _mm_cvtss_f32(length);
        value.v = _mm_mul_ps(_mm_set1_ps(scale), value.v);
    }
}
inline void NormalizeXZ(XG::Eva::EmVector& value) {
    const float x = value.x, z = value.z;
    const __m128 length = _mm_sqrt_ss(_mm_set_ss(z*z + x*x));
    if (_mm_comineq_ss(length, _mm_setzero_ps())) {
        const float scale = 1.0f / _mm_cvtss_f32(length);
        value.v = _mm_mul_ps(_mm_set1_ps(scale), value.v);
    }
}
}

namespace XG { namespace Game { namespace Battle {
// The claimed G expands these two opaque calls before the base lifetime call.
// No separate native ordinary-destructor address or matching credit is assigned.
CameraDefault::~CameraDefault() {
    sub_140096130(m_opaque500);
    sub_140093360(m_opaque500);
}

void CameraDefault::vf03(unsigned __int64 arg) {
    vf62(&m_vector400, m_subject3a0);
    sub_1400a4880(this, &m_vector420, m_subject3a0);
    m_vector440 = m_vector420 - m_vector400;
    NormalizeXYZ(m_vector440);
    m_scalar490 = 0.0f;
    sub_1400a6470(this, 0.0f);
    sub_1400a57d0(this);
    sub_1400a4a50(this, Common::GetFrameDelta());
    sub_1400a58a0(this);
    CameraBase::vf03(arg);
}

void CameraDefault::vf22(const Eva::EmVector* from, const Eva::EmVector* to) {
    CameraBase::vf22(from, to);
    m_vector440 = *to - *from;
    m_vector440.y = 0.0f;
    NormalizeXYZ(m_vector440);
    vf23(from);
    sub_1400a5c60(this, &m_vector440);
}

void CameraDefault::vf23(const Eva::EmVector* from) {
    Eva::EmVector a = m_vector400 - m_vector420;
    a.y = 0.0f;
    const Eva::EmVector& interest = m_camera008->GetInterest();
    Eva::EmVector b = *from - interest;
    b.y = 0.0f;
    NormalizeXZ(a);
    NormalizeXZ(b);
    const Eva::EmVector& up = Eva::EmMathConst::vY;
    // The native scalar cross construction retains a.w in its fourth lane.
    Eva::EmVector cross(up.z*a.y - up.y*a.z,
                        up.x*a.z - up.z*a.x,
                        up.y*a.x - up.x*a.y, a.w);
    NormalizeXYZ(cross);
    const float dot = (cross.x*b.x + cross.y*b.y) + cross.z*b.z;
    const float sign = dot > 0.0f ? -1.0f : 1.0f;
    m_scalar490 = (m_scalar494 * 0.5f) * sign;
}
}}}
