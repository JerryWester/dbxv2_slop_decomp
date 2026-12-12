#pragma once
#include "Game/Menu/LoadNormal.h"

namespace XG { namespace Game { namespace Menu {
// Loading screen before a quest battle: waits for the battle state flags while
// four jobs render the first frames behind it. RTTI names LoadNormal as the
// only parent; own virtuals are ??_G, vf09 and vf18. GUESS: member names.
class LoadQuest : public LoadNormal {
public:
    explicit LoadQuest(int kind);       // 0x140562980
    ~LoadQuest() override;              // expanded in ??_G 0x1405629d0
    void vf09(float elapsed) override;  // 0x140562a20
    void vf18() override;               // 0x140563070

private:
    enum State { kWaitStart, kWaitQuest, kWaitSound, kWaitEnd, kFinished };
    enum { kJobCount = 4 };

    void ReleaseJobs();                          // 0x140562cd0
    void RenderJob(Job::HandlePrefix* job);      // 0x140562dc0
    void CameraJob(Job::HandlePrefix* job);      // 0x140562ec0
    void LightingJob(Job::HandlePrefix* job);    // 0x140562f20
    void ShadowJob(Job::HandlePrefix* job);      // 0x140562f40

    unsigned char m_unknown248[8];         // +0x248, not set by the constructor
    int m_state;                           // +0x250
    Job::HandlePrefix* m_jobs[kJobCount];  // +0x258
};
static_assert(sizeof(LoadQuest) == 0x278, "observed member range");
}}}  // namespace XG::Game::Menu
