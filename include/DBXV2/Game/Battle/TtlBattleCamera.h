#pragma once
#include "Game/Battle/CameraBase.h"
#include <stddef.h>

namespace XG { namespace Game { namespace Battle {
struct TtlCameraVectorProvider;
// Minimum caller view. Allocation size, nominal field types and ownership are unknown.
class TtlBattleCamera : public CameraBase {
public:
    TtlBattleCamera(); // Declaration only; guessed lifetime anchor remains unproved.
    explicit TtlBattleCamera(Mob* mob);  // 0x140872f70
    ~TtlBattleCamera() override; // Auxiliary source lifetime, no ordinary native VA.
    void vf01() override;
    void vf02(float arg1, unsigned __int64 arg2, void* arg3) override;
    void vf03(unsigned __int64 arg) override; // Folded target, unowned/unread/unlisted.

    TtlCameraVectorProvider* m_provider3a0;
    float m_offset3a8;
    float m_height3ac;
    Eva::EmVector m_fallback3b0;
    unsigned int m_flags3c0;
    unsigned char m_opaque3c4[0xc];
    Eva::EmVector m_position3d0;
    Eva::EmVector m_interest3e0;
    union {
        unsigned __int64 m_axisMasks3f0;
        struct {
            unsigned int m_positionMask3f0;
            unsigned int m_interestMask3f4;
        };
    };
    unsigned int m_word3f8;
};
static_assert(offsetof(TtlBattleCamera, m_provider3a0) == 0x3a0, "observed caller offset");
static_assert(offsetof(TtlBattleCamera, m_flags3c0) == 0x3c0, "observed caller offset");
static_assert(offsetof(TtlBattleCamera, m_position3d0) == 0x3d0, "observed caller offset");
static_assert(offsetof(TtlBattleCamera, m_axisMasks3f0) == 0x3f0, "observed caller offset");
static_assert(offsetof(TtlBattleCamera, m_word3f8) == 0x3f8, "observed caller offset");
}}}
