#pragma once
// Free functions of namespace XG::RenderPass (render_pass_x64.dll exports).
#include "XG/Api.h"

namespace XG {
namespace Game { namespace Common { class MainFrameCapture; } }
namespace Eva { class EmDrawContext; class EmTask; }
namespace RenderPass {

struct RenderTaskWork {
    int state_index;                    // 0x00: index for GetTaskState
};

struct PostParam {
    int mode;                           // 0x00
    float params[4];                    // 0x04  GUESS
};

// Per-task render state. Only the fields used so far are named.
// A task the render pass runs: function, name for the profiler, argument. GUESS names.
struct TaskEntry {
    void (*func)(Eva::EmTask& task);
    const char* name;
    int arg;
};

class State {
public:
    unsigned char m_unk000[0x300];
    TaskEntry m_decal_task;             // 0x300  DecalManager::MakeDecalRenderPassTaskState
    unsigned char m_unk318[0x8];
    Game::Common::MainFrameCapture* m_main_frame_capture;  // 0x320
};

// Index of a render pass technique (see GetTechIndex). Values are not named yet.
enum RenderTechniqueId { };

RENDERPASS_API int GetTechIndex(RenderTechniqueId id);
RENDERPASS_API State* GetTaskState(int index);
RENDERPASS_API State* GetNextTaskState();
RENDERPASS_API void BeginRender(Eva::EmDrawContext* context, RenderTaskWork* work);
RENDERPASS_API void EndRender(Eva::EmDrawContext* context, RenderTaskWork* work);
RENDERPASS_API void GetScreenSizeByMode(float& x, float& y, float& w, float& h, PostParam* param);
RENDERPASS_API void DrawRectangleBase(Eva::EmDrawContext* context, float x, float y, float w, float h, float u, float v);

}  // namespace RenderPass
}  // namespace XG
