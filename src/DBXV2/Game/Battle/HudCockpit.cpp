#include "Game/Battle/HudCockpit.h"

namespace XG {
namespace Game {
namespace Battle {

HudCockpit::~HudCockpit() {
    Finalize();
    XG::Afx::IFramework::GetInstance()->vf03(this);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
