#include "Game/Vfx/Manager.h"
#include "Game/Common/GameRenderPass.h"
#include <cstddef>

namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::GameRenderPass>;

namespace Game {
namespace Vfx {

// GUESS names: borrowed caller-only views for the existing query boundaries.
struct CameraManagerView {
    const Eva::EmCamera* GetScreenCamera(unsigned int screen);  // 0x1400b90a0
};
struct MapCameraView {
    const Eva::EmCamera* GetCamera();  // ICF 0x140022660
};
struct CameraProviderView {
    const Eva::EmCamera* GetCamera();  // 0x140376380
};
struct CameraLinkPrefix {
    unsigned char unknown00[0x88];
    CameraProviderView* camera;  // 0x88
};
struct CameraStateView {
    unsigned char unknown00[0x18];
    CameraLinkPrefix* link;  // 0x18

    int GetFlag();  // ICF 0x1400431a0, C615 +0x0c int getter
    CameraProviderView* GetProvider() {
        return link ? link->camera : nullptr;
    }
};
static_assert(offsetof(CameraStateView, link) == 0x18, "borrowed camera link offset");
static_assert(offsetof(CameraLinkPrefix, camera) == 0x88, "borrowed camera provider offset");

extern CameraManagerView* dat_14157f168;
extern MapCameraView* dat_1415851c8;
extern CameraStateView* dat_1415681e0;

const Eva::EmCamera* Manager::GetCamera() {
    CameraManagerView* manager = dat_14157f168;
    if (manager) {
        unsigned int screen = 0;
        Common::GameRenderPass* render_pass =
            Singleton<Common::GameRenderPass>::GetInstancePtr();
        if (render_pass) screen = render_pass->GetDevidedScreenIndex();
        return manager->GetScreenCamera(screen);
    }
    MapCameraView* map = dat_1415851c8;
    if (map) return map->GetCamera();

    CameraStateView* state = dat_1415681e0;
    if (state) {
        CameraProviderView* camera = state->GetProvider();
        if (camera && state->GetFlag()) return camera->GetCamera();
    }
    return nullptr;
}

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
