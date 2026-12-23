#pragma once
#include <functional>
#include "Game/Lobby/IAiBehavior.h"

namespace XG {
namespace Game {
namespace Lobby {

// Lets an AI character run towards the place of its order without ever stopping there.
// RTTI: XG::Game::Lobby::AIBehaviorRun, vtable 0x14109cda8. Method and member names are GUESSES.
class AIBehaviorRun : public IAiBehavior {
public:
    AIBehaviorRun();                     // 0x140482d40
    // The destructor is implicit: 0x140482e90 (deleting) does not set the vtable again.
    virtual AiConst::BehaviorResultType Update(float elapsed, const AiOrderParam& order, ILobbyChara* chara) override;  // 0x140482f00
    virtual int GetId() const override;  // 0x14001fa10 (shared body, 1)

private:
    // As in AIBehaviorMove; only the constructor touches it here.
    struct Jump {
        Jump() : m_started(0), m_state(-1) {}

        int m_started;  // +0x00
        int m_state;    // +0x04, -1: none
    };

    AiConst::BehaviorResultType Move(float elapsed, const AiOrderParam& order, ILobbyChara* chara, Command* command);  // 0x140482fe0

    typedef std::function<AiConst::BehaviorResultType(float, const AiOrderParam&, ILobbyChara*, Command*)> Step;

    int m_unk08;        // +0x08
    Jump m_jump;        // +0x0c
    float m_move_time;  // +0x14
    Step m_step;        // +0x18
};

static_assert(sizeof(AIBehaviorRun) == 0x58, "AIBehaviorRun size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
