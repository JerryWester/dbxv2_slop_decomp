#include "Game/Lobby/AIBehaviorFw.h"
#include "Game/Lobby/Command.h"
#include "Game/Lobby/ILobbyChara.h"

namespace XG {
namespace Game {
namespace Lobby {

AIBehaviorFw::AIBehaviorFw() {
}

AiConst::BehaviorResultType AIBehaviorFw::Update(float elapsed, const AiOrderParam& order, ILobbyChara* chara) {
    if (chara != nullptr) {
        Command* command = chara->m_command628;
        if (command != nullptr) {
            command->InjectButtons(0);
            command->InjectStick(0.0f, 0.0f);
            command->SetStickTilt(0.0f);
        }
    }
    if (order.m_type != 0 && chara != nullptr) {
        chara->sub_14048c0f0(order.m_yaw, 0);
    }
    return AiConst::BEHAVIOR_FINISHED;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
