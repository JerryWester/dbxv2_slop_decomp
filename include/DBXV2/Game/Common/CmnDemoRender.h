#pragma once
#include "Job/Helper.h"  // before anything that includes windows.h
#include "Eva/EmDrawContext.h"
#include "Eva/EmMath.h"
#include "Game/Common/MapShadowManager.h"
#include "PostFx/PostFxState.h"

namespace XG {
namespace Game {
namespace Common {

// RTTI name, vtable 0x140fa4108. Only CmnDemoRender derives from it.
class CmnDemoRenderLayoutFixer {
public:
    virtual ~CmnDemoRenderLayoutFixer() {}  // 0x1402b3f10 (deleting)
};

// Draws the scene while a cutscene plays, and puts the procedures of the
// scene, its post effects and its lights back afterwards. RTTI name, vtable
// 0x140fa4118. The names of the members are guesses.
class CmnDemoRender : public Job::Helper, public CmnDemoRenderLayoutFixer {
public:
    CmnDemoRender();           // 0x1402b3800
    virtual ~CmnDemoRender();  // 0x1402b3d70 (deleting)

    void Restore();         // 0x1402b3f50 post effects and lights
    void RestorePostFx();   // 0x1402b4030
    void Save();            // 0x1402b4190
    void Start();           // 0x1402b4360
    void sub_1402b4710();   // not written; GUESS: starts to draw
    int IsEnabled() const { return m_isEnabled; }

    typedef void (*Procedure)(Eva::EmDrawContext* context);

private:
    typedef void (CmnDemoRender::*JobCallback)(Job::HandlePrefix* job);
    enum { PROCEDURE_NUM = 8, LIGHT_NUM = 2 };

    Job::HandlePrefix* RegisterJob(int section, JobCallback callback, void* owner);  // 0x1402b40a0
    void PostRender(Job::HandlePrefix* job);        // 0x1402b44e0
    void Render(Job::HandlePrefix* job);            // 0x1402b4540
    void WaitForScene(Job::HandlePrefix* job);      // 0x1402b4770
    void Idle(Job::HandlePrefix* job) {}            // folded into 0x14001f580

    void* m_unknown20[32];                          // +0x020
    Procedure m_procedure5;                         // +0x120 those of the scene, by their number
    Procedure m_procedure6;                         // +0x128
    Procedure m_procedure0;                         // +0x130
    Procedure m_procedure1;                         // +0x138
    Procedure m_procedure2;                         // +0x140
    Procedure m_procedure10;                        // +0x148
    Procedure m_procedure11;                        // +0x150
    Procedure m_procedure13;                        // +0x158
    MapShadowManager::Callback m_shadow;            // +0x160
    PostFx::PostFxState_Yebis m_postFx;             // +0x170
    PostFx::PostFxColorFilterState_Yebis m_filter;  // +0x2e0
    Eva::EmVector m_backgroundLight;                // +0x330 directions
    Eva::EmVector m_lights[LIGHT_NUM];              // +0x340
    Job::HandlePrefix* m_updateJob;                 // +0x360
    Job::HandlePrefix* m_renderJob;                 // +0x368
    Job::HandlePrefix* m_postRenderJob;             // +0x370
    int m_isSaved;                                  // +0x378
    int m_isEnabled;                                // +0x37c
};
static_assert(sizeof(CmnDemoRender) == 0x380, "observed field extent");

}  // namespace Common
}  // namespace Game
}  // namespace XG
