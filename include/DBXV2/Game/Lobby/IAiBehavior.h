#pragma once
#include "XG/Heap.h"
#include "Game/Lobby/AiOrderParam.h"

namespace XG {
namespace Game {
namespace Lobby {

class ILobbyChara;
class Command;

namespace AiConst {
// The name comes from RTTI; the names of the values are GUESSES.
enum BehaviorResultType {
    BEHAVIOR_RUNNING = 1,
    BEHAVIOR_FINISHED = 2,
};
}  // namespace AiConst

// RTTI: XG::Game::Lobby::IAiBehavior, vtable 0x14109cae0.
class IAiBehavior {
public:
    IAiBehavior() {}
    virtual ~IAiBehavior() {}  // deleting 0x140480a30
    virtual AiConst::BehaviorResultType Update(float elapsed, const AiOrderParam& order, ILobbyChara* chara) = 0;
    virtual int GetId() const = 0;  // GUESS: name
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
