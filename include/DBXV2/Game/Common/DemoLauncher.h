#pragma once
#include "Game/Common/CmnDemoListFactory.h"

namespace XG { namespace Game { namespace Common {
class CmnDemoPlayer;

// Runs one demo scene for a menu; owns the CmnDemoPlayer. GUESS: all names.
class DemoLauncher {
public:
    DemoLauncher();   // 0x1402b8670
    ~DemoLauncher();  // 0x1402b8790

    void Release();              // 0x1402b8820
    void Initialize();           // 0x1402b8880
    int IsReturned();            // 0x1402b8920
    int IsPrepared();            // 0x1402b8970
    int IsActive();              // 0x1402b8990
    int IsFadedOut();            // 0x1402b89b0
    void Play();                 // 0x1402b89e0
    void Prepare();              // 0x1402b8a70
    void SetSetting(int value);  // 0x1402b8c30
    void Reset();                // 0x1402b8c50
    int Start(const void* demo, float fade_out, float fade_in);  // 0x1402b8ca0, not read
    void Finish();               // 0x1402b8e00
    void Update();               // 0x1402b8e30, not read

private:
    enum Flag { kFlagInitialized = 1, kFlagStarted = 2, kFlagPlaying = 4 };

    void ReleaseImpl();

    CmnDemoSetting m_setting00;  // the scene, its music and its stage
    CmnDemoPlayer* m_player50;   // owned
    unsigned int m_flags58;
    float m_unk5c;  // GUESS: with m_unk60 the times of the fades
    float m_unk60;
};
static_assert(sizeof(DemoLauncher) == 0x68, "member of Event::Archive");

}}}  // namespace XG::Game::Common
