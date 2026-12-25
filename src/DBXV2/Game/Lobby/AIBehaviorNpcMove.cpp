#include "Game/Lobby/AIBehaviorNpcMove.h"
#include "Game/Lobby/Command.h"
#include "Game/Lobby/ILobbyChara.h"

// The game has a copy of its own at 0x140482360, which the constructor calls at 0x1404824fb.
extern template std::function<XG::Game::Lobby::AiConst::BehaviorResultType(
    float, const XG::Game::Lobby::AiOrderParam&, XG::Game::Lobby::ILobbyChara*, XG::Game::Lobby::Command*)>&
std::function<XG::Game::Lobby::AiConst::BehaviorResultType(
    float, const XG::Game::Lobby::AiOrderParam&, XG::Game::Lobby::ILobbyChara*, XG::Game::Lobby::Command*)>::operator=(
    decltype(std::bind(static_cast<XG::Game::Lobby::AiConst::BehaviorResultType (XG::Game::Lobby::AIBehaviorNpcMove::*)(
                           float, const XG::Game::Lobby::AiOrderParam&, XG::Game::Lobby::ILobbyChara*,
                           XG::Game::Lobby::Command*)>(nullptr),
                       static_cast<XG::Game::Lobby::AIBehaviorNpcMove*>(nullptr), std::placeholders::_1,
                       std::placeholders::_2, std::placeholders::_3, std::placeholders::_4))&&);

namespace XG {
namespace Game {
namespace Lobby {

using std::placeholders::_1;
using std::placeholders::_2;
using std::placeholders::_3;
using std::placeholders::_4;

AIBehaviorNpcMove::AIBehaviorNpcMove() : m_unk08(0), m_move_time(0.0f), m_near_time(0.0f), m_last_state(-1) {
    m_jump = Jump();
    m_step = std::bind(&AIBehaviorNpcMove::Move, this, _1, _2, _3, _4);
}

AiConst::BehaviorResultType AIBehaviorNpcMove::Update(float elapsed, const AiOrderParam& order, ILobbyChara* chara) {
    if (chara == nullptr || order.m_type == 0) {
        return AiConst::BEHAVIOR_FINISHED;
    }
    Command* command = chara->m_command628;
    if (command == nullptr) {
        Stop(chara);
        return AiConst::BEHAVIOR_FINISHED;
    }
    switch (chara->m_state_id720) {
    case 0x13:
    case 0x14:
    case 0x15:
        Stop(chara);
        return AiConst::BEHAVIOR_FINISHED;
    }
    if (m_step) {
        return m_step(elapsed, order, chara, command);
    }
    return AiConst::BEHAVIOR_FINISHED;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
