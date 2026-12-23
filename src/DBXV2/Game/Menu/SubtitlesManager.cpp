#include "Game/Menu/SubtitlesManager.h"

namespace XG {
namespace Game {
namespace Menu {

SubtitlesManager* SubtitlesManager::GetInstance() {
    static SubtitlesManager s_instance;
    return &s_instance;
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
