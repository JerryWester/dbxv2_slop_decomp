#pragma once
#include "Game/Lobby/IAiBehavior.h"

namespace XG {
namespace Game {
namespace Lobby {

// Releases the input of an AI character, turns it to the ordered angle and ends at once.
// RTTI: XG::Game::Lobby::AIBehaviorFw, vtable 0x14109cb58.
class AIBehaviorFw : public IAiBehavior {
public:
    AIBehaviorFw();                      // 0x140480f70
    // The destructor is implicit: slot 0 is the one of IAiBehavior (0x140480a30).
    virtual AiConst::BehaviorResultType Update(float elapsed, const AiOrderParam& order, ILobbyChara* chara) override;  // 0x140480f90
    virtual int GetId() const override;  // 0x14001f590 (shared body, 0)

private:
    // GUESS: name. A type with its own constructor: a plain int is cleared before the vtable is stored.
    struct State {
        State() : m_unk00(0) {}

        int m_unk00;  // +0x00
    };

    State m_state;  // +0x08
};

static_assert(sizeof(AIBehaviorFw) == 0x10, "AIBehaviorFw size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
