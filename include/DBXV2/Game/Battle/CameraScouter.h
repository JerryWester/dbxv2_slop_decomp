#pragma once
#include "Game/Battle/CameraBase.h"
#include <stddef.h>

namespace XG { namespace Game { namespace Battle {
// Bounded own-code view. Allocation extent and original base/tail ownership,
// nominal API/types/access remain unproved. Pointer subjects use the existing
// Mob caller ABI; store-only words retain raw bits instead of guessed semantics.
class CameraScouter : public CameraBase {
public:
    CameraScouter();
    // Only the inlined lifetime sequence observed in the claimed G is modeled.
    // No separate native ordinary-destructor address or matching credit.
    virtual ~CameraScouter() {}
    virtual void vf01() override;
    virtual void vf02(float arg1, unsigned __int64 arg2, unsigned int arg3) override;
    virtual void vf03(unsigned __int64 arg1) override;  // deferred: Mob private target-access contract
    virtual void vf22(const Eva::EmVector* arg1, const Eva::EmVector* arg2) override;
    // Own RTTI slot target only; unknown extent/API, body unread and unlisted.
    virtual void vf26(int value) override;

    Mob* m_subject3a0;
    unsigned __int64 m_word3a8;
    Eva::EmVector m_vector3b0;
    unsigned char m_opaque3c0[0x10];
    Eva::EmVector m_vector3d0;
    Eva::EmVector m_vector3e0;
    Eva::EmVector m_vector3f0;
    Eva::EmVector m_vector400;
    unsigned char m_opaque410[0x10];
    unsigned int m_word420;
    unsigned int m_word424;
    unsigned int m_word428;
    unsigned int m_word42c;
    unsigned int m_word430;
    unsigned int m_word434;
    unsigned int m_word438;
};
static_assert(offsetof(CameraScouter, m_subject3a0) == 0x3a0, "observed subject offset");
static_assert(offsetof(CameraScouter, m_vector3b0) == 0x3b0, "observed vector offset");
static_assert(offsetof(CameraScouter, m_vector3f0) == 0x3f0, "observed vector offset");
static_assert(offsetof(CameraScouter, m_word438) == 0x438, "last observed word; allocation extent unknown");
}}}
