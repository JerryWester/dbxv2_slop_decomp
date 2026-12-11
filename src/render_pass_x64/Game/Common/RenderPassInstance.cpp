// The C entry points of render_pass_x64.dll: the host creates the one
// GameRenderPass through these and drives it as a RenderPass::IRenderPass.
#include "Game/Common/GameRenderPass.h"
#include "XG/HeapManager.h"

using XG::Game::Common::GameRenderPass;

// GUESS: name. File-local; not the Singleton<GameRenderPass> instance slot.
static GameRenderPass* s_instance;

// Creates the render pass on first use; returns its IRenderPass interface.
extern "C" __declspec(dllexport) XG::RenderPass::IRenderPass* CreateInstance() {
    if (!s_instance) s_instance = XG_NEW GameRenderPass;
    return s_instance;
}

// GUESS: return type. As CreateInstance, but hands back the object itself.
extern "C" __declspec(dllexport) GameRenderPass* CreateInstanceBIRD() {
    if (!s_instance) s_instance = XG_NEW GameRenderPass;
    return s_instance;
}

extern "C" __declspec(dllexport) void ReleaseInstance() {
    if (s_instance) {
        delete s_instance;
        s_instance = nullptr;
    }
}
