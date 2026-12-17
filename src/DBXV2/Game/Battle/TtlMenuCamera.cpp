#include "Game/Battle/TtlMenuCamera.h"

namespace XG { namespace Game { namespace Battle {
// Caller-only view of an unread constant table. Values and original type are unknown.
struct TtlMenuCameraFrame {
    Eva::EmVector position;
    Eva::EmVector interest;
    float limit;
    unsigned char opaque24[12];
};
static_assert(sizeof(TtlMenuCameraFrame) == 48, "observed table stride");
extern const TtlMenuCameraFrame dat_14111c4c0[];

TtlMenuCamera::~TtlMenuCamera() {}

void TtlMenuCamera::vf02(float elapsed, unsigned __int64, unsigned int) {
    Eva::EmVector position;
    Eva::EmVector interest;
    if (m_index3a8 < 1) {
        const int index = m_index3a8;
        const TtlMenuCameraFrame& current = dat_14111c4c0[index];
        const TtlMenuCameraFrame& next = dat_14111c4c0[index + 1];
        const __m128 weight = _mm_set1_ps(m_elapsed3ac);
        position.v = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(next.position.v, current.position.v), weight), current.position.v);
        interest.v = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(next.interest.v, current.interest.v), weight), current.interest.v);
        m_elapsed3ac += elapsed;
        if (m_elapsed3ac >= current.limit) {
            m_elapsed3ac = current.limit;
            m_index3a8 = index + 1;
        }
    } else {
        position = dat_14111c4c0[1].position;
        interest = dat_14111c4c0[1].interest;
    }
    m_camera008->SetInterest(interest);
    m_camera008->SetPosition(position);
}
}}}
