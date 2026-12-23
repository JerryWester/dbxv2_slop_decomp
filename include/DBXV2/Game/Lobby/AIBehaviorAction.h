#pragma once
#include <functional>
#include "Game/Lobby/IAiBehavior.h"

namespace XG {
namespace Game {
namespace Lobby {

// Lets an AI character play one action: move to its place, turn, play it and wait for its end.
// RTTI: XG::Game::Lobby::AIBehaviorAction, vtable 0x14109cb00.
class AIBehaviorAction : public IAiBehavior {
public:
    AIBehaviorAction();                 // 0x140480950
    // The destructor is implicit: 0x1404809c0 (deleting) does not set the vtable again.
    virtual AiConst::BehaviorResultType Update(float elapsed, const AiOrderParam& order, ILobbyChara* chara) override;  // 0x140480a70
    virtual int GetId() const override;  // 0x140088800 (shared body, 2)

private:
    // The steps; GUESS: names.
    AiConst::BehaviorResultType Start(float elapsed, const AiOrderParam& order, ILobbyChara* chara);       // 0x140480ba0
    AiConst::BehaviorResultType WaitAction(float elapsed, const AiOrderParam& order, ILobbyChara* chara);  // 0x140480d90
    AiConst::BehaviorResultType Teleport(float elapsed, const AiOrderParam& order, ILobbyChara* chara);    // 0x140480de0
    AiConst::BehaviorResultType Arrive(float elapsed, const AiOrderParam& order, ILobbyChara* chara);      // 0x140480f10

    typedef std::function<AiConst::BehaviorResultType(float, const AiOrderParam&, ILobbyChara*)> Step;

    void* m_unk08;  // +0x08
    Step m_step;    // +0x10
};

static_assert(sizeof(AIBehaviorAction) == 0x50, "AIBehaviorAction size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
