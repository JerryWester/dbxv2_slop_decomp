// XG::Game::Battle::ShenronActionCreator / ShenronActionFactory / ShenronActionHolder
#include "Game/Battle/ShenronActionCreator.h"

namespace XG {
namespace Game {
namespace Battle {

ShenronActionFactory::ShenronActionFactory() {}

ShenronAction* ShenronActionFactory::Create(signed char type, const ShenronActionParam* param) {
    ShenronAction* action = nullptr;
    switch (type) {
    case 0: {
        ShenronSkillActionCreator creator;
        action = creator.Create(param);
        break;
    }
    case 1: {
        ShenronAnimActionCreator creator;
        action = creator.Create(param);
        break;
    }
    default:
        break;
    }
    return action;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
