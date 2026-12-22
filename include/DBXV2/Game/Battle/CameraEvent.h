#pragma once
#include "Game/Battle/CameraBase.h"
#include <stddef.h>

namespace XG { namespace Game { namespace Battle {
// Camera for scripted scenes. The BattleEventCamera_* classes move it.
class CameraEvent : public CameraBase {
public:
    CameraEvent();                                                            // 0x1400a77b0
    ~CameraEvent() override;
    void vf01() override;                                                     // 0x1400a83d0
    void vf02(float dt, unsigned __int64 pad, void* view) override;           // 0x1400ac6f0
    void vf03(unsigned __int64 pad) override;                                 // 0x1400a83c0
    int vf25() override;                                                      // 0x1400a83b0
    void vf26(int value) override;                                            // 0x1400a83f0

    int m_mode3a0;
    int m_word3a4;
    int m_checkGround3a8;  // 1: set the fog in the next update even without a change

private:
    void UpdateUnderGround(int force);                                        // 0x1400ac9e0
};
static_assert(offsetof(CameraEvent, m_checkGround3a8) == 0x3a8, "observed caller offset");
}}}
