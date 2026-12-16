#include "Game/Battle/CameraLocal.h"
#include "Game/Common/FrameTiming.h"
#include "XG/Heap.h"
#include <math.h>

namespace XG { namespace Game { namespace Battle {
// Anonymous external boundaries: minimum observed caller ABI only. C++ linkage
// is the source default; original signatures, names, exceptions and ownership are
// not recovered. No provider implementation or global symbol rename is supplied.
void sub_1400b14e0(CameraBase* receiver, Eva::EmVector* out, Mob* subject);
void sub_1400b2ee0(CameraBase* receiver, float delta);
void sub_1400b2190(CameraBase* receiver);
void sub_1400b17e0(CameraBase* receiver, float delta);
void sub_1400b2260(CameraBase* receiver);
unsigned int sub_1400c8360(Mob* subject);

CameraLocal::~CameraLocal() {}

void CameraLocal::vf03(unsigned __int64 arg) {
    vf62(&m_vector3f0, m_subject3a0);
    sub_1400b14e0(this, &m_vector410, m_subject3a0);
    m_vector430 = m_vector410 - m_vector3f0;
    const float length = sqrtf(m_vector430.x * m_vector430.x +
                               m_vector430.y * m_vector430.y +
                               m_vector430.z * m_vector430.z);
    if (length != 0.0f) {
        m_vector430.v = _mm_mul_ps(m_vector430.v, _mm_set1_ps(1.0f / length));
    }
    m_scalar480 = 0.0f;
    sub_1400b2ee0(this, 0.0f);
    sub_1400b2190(this);
    sub_1400b17e0(this, Common::GetFrameDelta());
    sub_1400b2260(this);
    CameraBase::vf03(arg);
}

void CameraLocal::vf22(const Eva::EmVector* from, const Eva::EmVector* to) {
    CameraBase::vf22(from, to);
    m_vector430 = *to - *from;
    m_vector430.y = 0.0f;
    const float length = sqrtf(m_vector430.x * m_vector430.x +
                               m_vector430.y * m_vector430.y +
                               m_vector430.z * m_vector430.z);
    if (length != 0.0f) {
        m_vector430.v = _mm_mul_ps(m_vector430.v, _mm_set1_ps(1.0f / length));
    }
    if (m_word3a8 == 0 && m_subject3a0 != 0) {
        m_vector410 = m_vector3f0 + m_vector430;
        m_vector410.w = 1.0f;
        m_vector420 = m_vector410;
        m_scalar480 = 0.0f;
        m_scalar484 = 0.0f;
        m_word3b0 = sub_1400c8360(m_subject3a0);
        m_word030 = 0;
    }
}

void CameraLocal::vf23(const Eva::EmVector* from) {
    // Capture the first own vector before the opaque imported call, and read
    // the incoming vector afterwards, preserving the observed call boundary.
    Eva::EmVector first = m_vector3f0 - m_vector410;
    const Eva::EmVector& interest = m_camera008->GetInterest();
    Eva::EmVector second = *from - interest;
    first.y = 0.0f;
    second.y = 0.0f;
    const float first_length = sqrtf(first.x * first.x + first.z * first.z);
    if (first_length != 0.0f) {
        first.v = _mm_mul_ps(first.v, _mm_set1_ps(1.0f / first_length));
    }
    const float second_length = sqrtf(second.x * second.x + second.z * second.z);
    if (second_length != 0.0f) {
        second.v = _mm_mul_ps(second.v, _mm_set1_ps(1.0f / second_length));
    }
    const Eva::EmVector& up = Eva::EmMathConst::vY;
    Eva::EmVector side(first.y * up.z - first.z * up.y,
                       first.z * up.x - first.x * up.z,
                       first.x * up.y - first.y * up.x,
                       first.w);
    const float side_length = sqrtf(side.x * side.x + side.y * side.y + side.z * side.z);
    if (side_length != 0.0f) {
        side.v = _mm_mul_ps(side.v, _mm_set1_ps(1.0f / side_length));
    }
    const float dot = side.x * second.x + side.y * second.y + side.z * second.z;
    m_scalar480 = (dot > 0.0f ? -0.5f : 0.5f) * m_scalar484;
}
}}}
