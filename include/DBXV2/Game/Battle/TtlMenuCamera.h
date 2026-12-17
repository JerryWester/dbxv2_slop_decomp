#pragma once
#include "Game/Battle/CameraBase.h"
#include <stddef.h>

namespace XG { namespace Game { namespace Battle {
// Minimum caller view; original layout extent and ownership are unproved.
class TtlMenuCamera : public CameraBase {
public:
    TtlMenuCamera(); // Declaration only; guessed lifetime anchor remains unproved.
    ~TtlMenuCamera() override; // Auxiliary source lifetime, no ordinary native VA.
    void vf02(float elapsed, unsigned __int64 arg2, unsigned int arg3) override;

    unsigned char m_opaque3a0[8];
    int m_index3a8;
    float m_elapsed3ac;
};
static_assert(offsetof(TtlMenuCamera, m_index3a8) == 0x3a8, "observed caller offset");
static_assert(offsetof(TtlMenuCamera, m_elapsed3ac) == 0x3ac, "observed caller offset");
}}}
