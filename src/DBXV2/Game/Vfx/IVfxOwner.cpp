#include "XG/Heap.h"
#include "Game/Pe/Manager.h"
#include "Game/Vfx/IVfxOwner.h"
#include "Game/Vfx/Manager.h"

// Shared readiness helper; its provider remains outside this unit's scope.
int sub_14019b3e0(XG::Game::Vfx::Manager* manager);

namespace XG {
namespace Game {
namespace Vfx {

IVfxOwner::~IVfxOwner() {
    Manager* manager = Manager::GetInstancePtr();
    Pe::Manager* pe = Pe::Manager::GetInstancePtr();
    if (manager && sub_14019b3e0(manager)) {
        manager->Func964270(this);
    }
    if (pe) {
        pe->Detach(this);
    }
}

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
