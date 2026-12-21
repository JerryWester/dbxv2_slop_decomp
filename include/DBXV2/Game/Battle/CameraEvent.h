#pragma once
#include "Game/Battle/CameraBase.h"
#include <stddef.h>

namespace XG { namespace Game { namespace Battle {
// Minimum caller view, not a recovered native sizeof or complete camera API.
class CameraEvent : public CameraBase {
public:
    CameraEvent(); // Declaration only: guessed anchor has no proven ctor role.
    ~CameraEvent() override; // Auxiliary source lifetime; no ordinary native VA.
    void vf01() override; // Own RTTI target only, unbounded/unread/unlisted.
    void vf02(float arg1, unsigned __int64 arg2, unsigned int arg3) override;
    void vf03(unsigned __int64 arg) override; // Own RTTI target only.
    void vf25() override; // Shared/folded target, unowned/unread/unlisted.
    void vf26(int value) override; // Own RTTI target only.

    unsigned char m_opaque3a0[8];
    int m_state3a8;
};
static_assert(offsetof(CameraEvent, m_state3a8) == 0x3a8, "observed caller offset");
}}}
