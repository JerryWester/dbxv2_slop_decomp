#include "Game/Lobby/AIBehaviorRun.h"
#include "Game/Lobby/AIBehaviorMoveMath.h"
#include "Game/Lobby/Command.h"
#include "Game/Lobby/ILobbyChara.h"

namespace XG {
namespace Game {
namespace Lobby {

using std::placeholders::_1;
using std::placeholders::_2;
using std::placeholders::_3;
using std::placeholders::_4;

AIBehaviorRun::AIBehaviorRun() : m_unk08(0), m_move_time(0.0f) {
    m_jump = Jump();
    m_step = std::bind(&AIBehaviorRun::Move, this, _1, _2, _3, _4);
}

AiConst::BehaviorResultType AIBehaviorRun::Update(float elapsed, const AiOrderParam& order, ILobbyChara* chara) {
    if (chara == nullptr || order.m_type == 0) {
        return AiConst::BEHAVIOR_FINISHED;
    }
    Command* command = chara->m_command628;
    if (command == nullptr) {
        if (chara->m_follow608 != nullptr && !(chara->m_state_id720 >= 0xa && chara->m_state_id720 <= 0x11)) {
            chara->m_follow608->sub_140494900();
        }
        m_move_time = 0.0f;
        return AiConst::BEHAVIOR_FINISHED;
    }
    if (m_step) {
        return m_step(elapsed, order, chara, command);
    }
    return AiConst::BEHAVIOR_FINISHED;
}

AiConst::BehaviorResultType AIBehaviorRun::Move(float elapsed, const AiOrderParam& order, ILobbyChara* chara, Command* command) {
    m_move_time += elapsed;
    const Eva::EmVector position = chara->m_position7f0;
    const Eva::EmVector way = Subtract(order.m_position, position);
    int state = order.m_state;
    if (state <= 0) {
        if (!IsArrived(order.m_position, position, 0, 0)) {
            state = 3;
        }
    }
    unsigned int buttons = 0;
    switch (state) {
    case 0x2:
    case 0x3:
        if (way.y > 1.0f) {
            buttons = LOBBY_BTN_JUMP;
        } else if (way.y < -1.0f) {
            buttons = LOBBY_BTN_FALL;
        }
        break;
    }
    command->InjectButtons(buttons);

    Eva::EmVector direction = way;
    direction.y = 0.0f;
    const float length = Length(direction);
    if (length != 0.0f) {
        direction.v = _mm_mul_ps(direction.v, _mm_set1_ps(1.0f / length));
    }
    command->InjectStick(way.x, way.z);
    if (state == 2) {
        command->SetStickTilt(0.2f);
    } else {
        command->SetStickTilt(1.0f);
    }
    if (chara->m_follow608 != nullptr) {
        chara->m_follow608->sub_140494910(direction);
    }
    return AiConst::BEHAVIOR_RUNNING;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
