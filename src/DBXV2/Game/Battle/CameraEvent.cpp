#include "Game/Battle/CameraEvent.h"
#include <float.h>
#include <math.h>

namespace XG { namespace Game { namespace Battle {
// Anonymous external boundaries and opaque views reflect this caller only.
// Original nominal types, names, exceptions, ownership and provider bodies
// remain unrecovered. No Quest source or private Mob contract is used.
struct EventCameraFlags {
    unsigned char m_opaque000[0xc8];
    unsigned int m_flags0c8;
};
struct EventCameraManager;
struct EventCameraRequestOwner;
extern EventCameraFlags* g_1415681b8;
extern EventCameraManager* g_14157f168;
extern EventCameraRequestOwner* g_14157f5b8;
int sub_1400b94f0(EventCameraManager* manager, unsigned int flags);
float sub_140098e10(CameraEvent* self, int mode);
void sub_1400ba0b0(Eva::EmVector* interest, Eva::EmVector* position, float factor);
void sub_1402d1160(EventCameraRequestOwner* owner, int a, int b, int c, int d);
void sub_1400ac9e0(CameraEvent* self, int state);
void sub_14009c740(CameraEvent* self, unsigned __int64 word, Eva::EmCamera* camera);

CameraEvent::~CameraEvent() {}

void CameraEvent::vf02(float, unsigned __int64, unsigned int) {
    Eva::EmVector interest = m_camera008->GetInterest();
    Eva::EmVector position = m_camera008->GetPosition();
    if (!(g_1415681b8->m_flags0c8 & 0x8000) &&
        (!g_14157f168 || !sub_1400b94f0(g_14157f168, 0x8000))) {
        sub_1400ba0b0(&interest, &position, sub_140098e10(this, 0));
        m_camera008->SetPosition(position);
    }

    const Eva::EmVector a(position.x, position.y, position.z, 0.0f);
    const Eva::EmVector b(interest.x, interest.y, interest.z, 0.0f);
    const Eva::EmVector difference = a - b;
    const int differs = (fabsf(difference.w) > FLT_EPSILON) |
                        (fabsf(difference.z) > FLT_EPSILON) |
                        (fabsf(difference.y) > FLT_EPSILON) |
                        (fabsf(difference.x) > FLT_EPSILON);
    if (!differs) {
        position.x += 0.2f;
        m_camera008->SetPosition(position);
    }

    if (g_1415681b8->m_flags0c8 & 0x8000) {
        if (g_14157f5b8 && m_state3a8 != 0) {
            sub_1402d1160(g_14157f5b8, 0, 0, -1, 0);
            m_state3a8 = 0;
        }
    } else {
        sub_1400ac9e0(this, m_state3a8);
    }
    sub_14009c740(this, m_word010, m_camera008);
}
}}}
