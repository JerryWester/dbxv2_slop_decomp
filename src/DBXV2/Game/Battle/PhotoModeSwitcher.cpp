#include "Game/Battle/PhotoModeSwitcher.h"
#include "Game/Common/GameRenderPass.h"
#include "XG/Heap.h"

// The original client imports this explicit render-pass specialization's data.
namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::GameRenderPass>;
}

namespace XG {
namespace Game {
namespace Battle {

PhotoModeSwitcher::~PhotoModeSwitcher() {
    if (m_enabled) {
        Common::GameRenderPassStateMgr* manager =
            Common::GameRenderPass::GetInstancePtr()->GetGRPStateMgr();
        if (manager) {
            Common::GameRenderPassState state;
            manager->GetCurrentState(state);
            state.unk4c = 0;
            state.unk50 = 0;
            manager->UpdateState(state);
        }
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
