#include "Game/Event/BattleBlank.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Event {

IPhase* BattleBlank::Create(int mode) {
    return XG_NEW BattleBlank();
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
