#pragma once
#include "Game/Battle/CameraBase.h"
#include <stddef.h>

namespace XG { namespace Game { namespace Battle {
// Bounded caller view. The observed +0x840 footprint is not an original sizeof,
// allocation, field-ownership or recovered API claim. Deferred declarations keep
// the existing base's slot placeholders; their bodies and argument contracts
// remain unavailable, including vf02's known wider opaque incoming argument.
class CameraDefault : public CameraBase {
public:
    CameraDefault(); // deferred: Mob private-field and opaque member contracts
    ~CameraDefault() override; // auxiliary source lifetime, no ordinary native VA
    void vf01() override; // deferred: private Mob fields
    void vf02(float arg1, unsigned __int64 arg2, unsigned int arg3) override;
    void vf03(unsigned __int64 arg) override;
    void vf04(int effect, float time, int flags, const struct CameraActionParam* action,
              const struct CameraFixedView* view) override; // deferred
    void vf22(const Eva::EmVector* from, const Eva::EmVector* to) override;
    void vf23(const Eva::EmVector* from) override;
    void vf26(int value) override; // own RTTI pointer only; unbounded/unread/unlisted body
    void vf29() override; // deferred: incoming nominal interface unresolved

    Mob* m_subject3a0;
    unsigned __int64 m_word3a8;
    unsigned char m_opaque3b0[0x50];
    Eva::EmVector m_vector400;
    unsigned char m_opaque410[0x10];
    Eva::EmVector m_vector420;
    unsigned char m_opaque430[0x10];
    Eva::EmVector m_vector440;
    unsigned char m_opaque450[0x20];
    Eva::EmVector m_vector470;
    Eva::EmVector m_vector480;
    float m_scalar490;
    float m_scalar494;
    unsigned char m_opaque498[0x68];
    // Callers pass +0x500 to opaque lifetime boundaries. This whole tail is a
    // storage footprint, not a recovered embedded type or provider write limit.
    unsigned char m_opaque500[0x340];
};
static_assert(offsetof(CameraDefault, m_subject3a0) == 0x3a0, "observed subject offset");
static_assert(offsetof(CameraDefault, m_vector400) == 0x400, "observed vector offset");
static_assert(offsetof(CameraDefault, m_vector440) == 0x440, "observed direction offset");
static_assert(offsetof(CameraDefault, m_scalar490) == 0x490, "observed scalar offset");
static_assert(offsetof(CameraDefault, m_opaque500) == 0x500, "opaque lifetime caller boundary");
static_assert(sizeof(CameraDefault) == 0x840, "minimum footprint, not original allocation proof");
}}}
