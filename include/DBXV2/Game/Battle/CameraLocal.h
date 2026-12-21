#pragma once
#include "Game/Battle/CameraBase.h"
#include <stddef.h>

namespace XG { namespace Game { namespace Battle {
// Minimum caller ABI view. Observed accesses reach +0x50c, not a native sizeof,
// allocation, nominal field ownership or recovered API claim. Deferred methods
// retain the existing base's caller-view declarations; provider types are opaque.
class CameraLocal : public CameraBase {
public:
    CameraLocal(); // declaration only; constructor role/address/body unrecovered
    ~CameraLocal() override; // auxiliary ordinary source lifetime, no native VA
    void vf01() override; // deferred: private Mob pointee contract
    void vf02(float arg1, unsigned __int64 arg2, unsigned int arg3) override;
    void vf03(unsigned __int64 arg) override;
    void vf22(const Eva::EmVector* from, const Eva::EmVector* to) override;
    void vf23(const Eva::EmVector* from) override;
    void vf26(int value) override; // own RTTI pointer only; unbounded/unread/unlisted

    Mob* m_subject3a0; // inherited caller ABI assumption, original type unknown
    unsigned __int64 m_word3a8;
    unsigned int m_word3b0;
    unsigned char m_opaque3b4[0x3c];
    Eva::EmVector m_vector3f0;
    unsigned char m_opaque400[0x10];
    Eva::EmVector m_vector410;
    Eva::EmVector m_vector420;
    Eva::EmVector m_vector430;
    unsigned char m_opaque440[0x40];
    float m_scalar480;
    float m_scalar484;
    unsigned char m_opaque488[0x84];
};
static_assert(offsetof(CameraLocal, m_subject3a0) == 0x3a0, "observed caller offset");
static_assert(offsetof(CameraLocal, m_vector3f0) == 0x3f0, "observed vector offset");
static_assert(offsetof(CameraLocal, m_vector410) == 0x410, "observed vector offset");
static_assert(offsetof(CameraLocal, m_vector420) == 0x420, "observed vector offset");
static_assert(offsetof(CameraLocal, m_vector430) == 0x430, "observed direction offset");
static_assert(offsetof(CameraLocal, m_scalar480) == 0x480, "observed scalar offset");
static_assert(offsetof(CameraLocal, m_scalar484) == 0x484, "observed scalar offset");
static_assert(sizeof(CameraLocal) == 0x510, "rounded minimum view, not original allocation proof");
}}}
