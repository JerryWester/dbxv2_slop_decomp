#include "Game/Lobby/AIBehaviorMove.h"
#include <math.h>
#include "Game/Lobby/CharaRide.h"
#include "Game/Lobby/Command.h"
#include "Game/Lobby/ILobbyChara.h"

namespace XG {
namespace Game {
namespace Lobby {

using std::placeholders::_1;
using std::placeholders::_2;
using std::placeholders::_3;
using std::placeholders::_4;

static inline Eva::EmVector Subtract(Eva::EmVector a, const Eva::EmVector& b) {
    a.v = _mm_sub_ps(a.v, b.v);
    return a;
}

static inline float LengthSquared(const Eva::EmVector& v) {
    const float x = v.x;
    const float y = v.y;
    const float z = v.z;
    return y * y + x * x + z * z;
}

static inline float Length(const Eva::EmVector& v) {
    const float x = v.x;
    const float y = v.y;
    const float z = v.z;
    return sqrtf(y * y + x * x + z * z);
}

static __forceinline float Abs(float value) {
    *reinterpret_cast<unsigned int*>(&value) &= 0x7fffffff;
    return value;
}

// GUESS: name.
int IsArrived(const Eva::EmVector& target, const Eva::EmVector& position, int wide, int flat) {
    float range = 0.5f;
    float distance = Length(Subtract(target, position));
    const Eva::EmVector way = Subtract(target, position);
    if (flat) {
        Eva::EmVector a = target;
        Eva::EmVector b = position;
        a.y = 0.0f;
        b.y = 0.0f;
        distance = Length(Subtract(a, b));
    }
    if (wide) {
        range = 2.0f;
    }
    if (distance >= range && LengthSquared(way) >= 1.0f) {
        return 0;
    }
    return 1;
}

AIBehaviorMove::AIBehaviorMove()
    : m_unk08(0), m_move_time(0.0f), m_near_time(0.0f), m_step_time(0.0f), m_unk20(0.0f), m_teleporting(0), m_last_state(-1) {
    m_jump = Jump();
    m_step = std::bind(&AIBehaviorMove::Move, this, _1, _2, _3, _4);
}

AiConst::BehaviorResultType AIBehaviorMove::Update(float elapsed, const AiOrderParam& order, ILobbyChara* chara) {
    if (chara == nullptr || order.m_type == 0) {
        return AiConst::BEHAVIOR_FINISHED;
    }
    Command* command = chara->m_command628;
    if (command == nullptr) {
        Stop(chara);
        return AiConst::BEHAVIOR_FINISHED;
    }
    if (!chara->IsTalking() && order.m_state != 0x15) {
        if (chara->m_state_id720 >= 0x13 && chara->m_state_id720 <= 0x15) {
            Stop(chara);
            return AiConst::BEHAVIOR_FINISHED;
        }
        if (chara->m_unk5a8 != nullptr && m_teleporting == 0) {
                const int action = order.m_action;
                const int state = order.m_state;
                if (chara->m_state_id720 != state && state >= 0xb && state <= 0xf) {
                    chara->sub_140487330(state);
                }
                if (chara->IsWalkOnlyAction(action)) {
                    chara->m_flags3c8 |= 0x20000;
                }
        }
    }
    if (m_step) {
        return m_step(elapsed, order, chara, command);
    }
    return AiConst::BEHAVIOR_FINISHED;
}

void AIBehaviorMove::ReleaseInput(Command* command) {
    if (command != nullptr) {
        command->InjectButtons(0);
        command->InjectStick(0.0f, 0.0f);
        command->SetStickTilt(0.0f);
    }
}

void AIBehaviorMove::Stop(ILobbyChara* chara) {
    if (chara != nullptr) {
        ReleaseInput(chara->m_command628);
        if (chara->m_follow608 != nullptr && !(chara->m_state_id720 >= 0xa && chara->m_state_id720 <= 0x11)) {
            chara->m_follow608->sub_140494900();
        }
    }
    m_move_time = 0.0f;
    m_near_time = 0.0f;
}

AiConst::BehaviorResultType AIBehaviorMove::Brake(float elapsed, const AiOrderParam& order, ILobbyChara* chara, Command* command) {
    m_step_time += elapsed;
    if (order.m_no_brake == 1 || m_step_time > 0.2f) {
        Stop(chara);
        m_last_state = -1;
        return AiConst::BEHAVIOR_FINISHED;
    }
    chara->m_follow608->sub_140494950(1);
    return AiConst::BEHAVIOR_RUNNING;
}

AiConst::BehaviorResultType AIBehaviorMove::Move(float elapsed, const AiOrderParam& order, ILobbyChara* chara, Command* command) {
    m_move_time += elapsed;
    const Eva::EmVector target = order.m_position;
    const Eva::EmVector position = chara->m_position7f0;
    const Eva::EmVector way = Subtract(target, position);
    int state = order.m_state;
    const int action = order.m_action;
    const int keep_height = order.m_keep_height;
    int wide = 0;
    int flat = 0;
    switch (chara->m_state_id720) {
    case 0x0:
    case 0xa:
    case 0x11:
        ReleaseInput(chara->m_command628);
        if (chara->m_follow608 != nullptr && !(chara->m_state_id720 >= 0xa && chara->m_state_id720 <= 0x11)) {
            chara->m_follow608->sub_140494900();
        }
        m_move_time = 0.0f;
        m_near_time = 0.0f;
        m_last_state = -1;
        chara->sub_14048c0f0(order.m_yaw, 0);
        return AiConst::BEHAVIOR_FINISHED;
    }
    const int walk_only = chara->m_flags3c8 & 0x20000;
    if (state == 7 || state == 0xd) {
        wide = 1;
    }
    if (state >= 0xb && state <= 0x10) {
        flat = 1;
    }
    int near_test = 1;
    int arrived = 0;
    if (m_jump.m_state == 4 || state == 4) {
        if (chara->IsJumpAction(action)) {
            near_test = 0;
            if (!chara->IsJumping() && !(m_jump.m_state == -1 && state == 4) && !(chara->m_flags3b4 & 0xc)) {
                arrived = 1;
            }
        }
    } else if (m_jump.m_state == 8 || state == 8) {
        if (chara->IsLandAction(action)) {
            near_test = 0;
            if (!chara->IsLanding() && !(m_jump.m_state == -1 && state == 8) && !(chara->m_flags3b4 & 0xc)) {
                arrived = 1;
            }
        }
    }
    if (near_test) {
        arrived = IsArrived(target, position, wide, flat);
    }
    if (arrived) {
        if (chara->m_follow608 != nullptr && order.m_no_brake != 1 && !flat) {
            m_step = std::bind(&AIBehaviorMove::Brake, this, _1, _2, _3, _4);
            m_step_time = 0.0f;
            return AiConst::BEHAVIOR_RUNNING;
        }
        Stop(chara);
        m_last_state = -1;
        return AiConst::BEHAVIOR_FINISHED;
    }
    if (m_jump.m_started == 0 && m_jump.m_state == state) {
        m_jump.m_started = 1;
    }
    float limit = 5.0f;
    if (chara->IsTalking()) {
        limit = 10.0f;
    }
    if (m_move_time > limit) {
        ReleaseInput(command);
        m_move_time = 0.0f;
        m_step = std::bind(&AIBehaviorMove::StartTeleport, this, _1, _2, _3, _4);
        m_last_state = -2;
        m_teleporting = 1;
        m_unk20 = 0.0f;
        return AiConst::BEHAVIOR_RUNNING;
    }

    if (state <= 0) {
        int no_height = 0;
        if ((chara->m_flags3b4 & 0x8000) || chara->m_state_id720 == 8) {
            no_height = 1;
        }
        if (!IsArrived(target, position, 0, no_height)) {
            state = 3;
        }
    }
    if (!(chara->m_flags3b4 & 0x8000) && walk_only == 0) {
        switch (state) {
        case 4:
        case 8:
            if ((chara->m_flags3b4 & 0xc) && chara->m_state_id720 == 1) {
                state = target.y > position.y ? 5 : 6;
            }
            break;
        default: {
            Eva::EmVector direction = way;
            const float length = Length(direction);
            if (length != 0.0f) {
                direction.v = _mm_mul_ps(direction.v, _mm_set1_ps(1.0f / length));
            }
            if (direction.y > 0.85f) {
                state = 5;
            } else if (direction.y < -0.85f && (chara->m_flags3b4 & 0xc)) {
                state = 6;
            } else if (state == 2 || state == 3) {
                if (way.y > 2.0f) {
                    state = 5;
                } else if (way.y < -2.0f && (chara->m_flags3b4 & 0xc)) {
                    state = 6;
                }
            }
            break;
        }
        }
    }
    if (state == 0xe || state == 0xf) {
        if (chara->m_ride610 != nullptr) {
            if (Length(chara->m_velocity810) <= chara->m_ride610->GetFastSpeed() && !IsArrived(target, position, 0, 1)) {
                state = 0xc;
            }
        } else if (!IsArrived(target, position, 0, 0)) {
            state = 3;
        }
    }
    if ((((m_last_state == 6 && state == 5) || (m_last_state == 5 && state == 6)) && Abs(target.y - position.y) > 2.0f) ||
        (!(chara->m_flags3b4 & 0x8000) && !(chara->m_flags3c8 & 0x20000) && m_last_state == 6 && state == 6 &&
         !(chara->m_flags3b4 & 0xc))) {
        Stop(chara);
        m_last_state = -1;
        return AiConst::BEHAVIOR_FINISHED;
    }

    unsigned int buttons = 0;
    int push = 1;
    switch (state) {
    case 0xd:
        buttons = LOBBY_BTN_BOOST;
        break;
    case 0x7:
        if (way.y > 1.0f) {
            buttons = LOBBY_BTN_BOOST | LOBBY_BTN_JUMP;
        } else if (way.y < -1.0f) {
            buttons = LOBBY_BTN_BOOST | LOBBY_BTN_FALL;
        } else {
            buttons = LOBBY_BTN_BOOST;
        }
        break;
    case 0x6:
        buttons = LOBBY_BTN_FALL | LOBBY_BTN_FOLLOW_FALL;
        push = 0;
        break;
    case 0x5:
        buttons = LOBBY_BTN_JUMP | LOBBY_BTN_FOLLOW_RISE;
        push = 0;
        break;
    case 0x4:
        if (m_jump.m_started == 0) {
            buttons = LOBBY_BTN_JUMP;
            m_jump.m_state = state;
        }
        push = 0;
        if (!IsArrived(target, position, 0, 1)) {
            push = 1;
        }
        break;
    case 0x8:
        if (m_jump.m_started == 0) {
            m_jump.m_state = state;
        }
        push = 0;
        if (!IsArrived(target, position, 0, 1)) {
            push = 1;
        }
        break;
    case 0xe:
        push = 0;
        break;
    case 0x12:
        buttons = LOBBY_BTN_TELEPORT;
        push = 0;
        if (chara->m_state_id720 == 0x40) {
            buttons = 0;
        }
        break;
    case 0x2:
    case 0x3:
        if (keep_height == 0) {
            if (way.y > 1.0f) {
                buttons = LOBBY_BTN_JUMP;
            } else if (way.y < -1.0f) {
                buttons = LOBBY_BTN_FALL;
            }
        }
        break;
    case 0xf:
        buttons = LOBBY_BTN_JUMP;
        break;
    }
    command->InjectButtons(buttons);

    Eva::EmVector direction = way;
    direction.y = 0.0f;
    const float length = Length(direction);
    if (length != 0.0f) {
        direction.v = _mm_mul_ps(direction.v, _mm_set1_ps(1.0f / length));
    }
    if (push) {
        command->InjectStick(way.x, way.z);
        if (state == 2) {
            command->SetStickTilt(0.2f);
        } else {
            command->SetStickTilt(1.0f);
        }
        if (order.m_slow_near != 0 && Length(way) < order.m_near_distance && chara->m_follow608 != nullptr) {
            chara->m_follow608->sub_140494960(m_near_time * order.m_near_speed_rate + order.m_near_speed);
            m_near_time += elapsed;
        }
    } else {
        command->InjectStick(0.0f, 0.0f);
        command->SetStickTilt(0.0f);
        if (!flat) {
            direction = Eva::EmMathConst::vW;
        }
    }
    if (chara->m_follow608 != nullptr) {
        chara->m_follow608->sub_140494910(direction);
    }
    m_last_state = state;
    return AiConst::BEHAVIOR_RUNNING;
}

AiConst::BehaviorResultType AIBehaviorMove::StartTeleport(float elapsed, const AiOrderParam& order, ILobbyChara* chara, Command* command) {
    int late = 0;
    m_step_time += elapsed;
    if (m_step_time > 3.0f) {
        late = 1;
    }
    Stop(chara);
    int ready = 0;
    switch (chara->m_state_id720) {
    case 0x0:
    case 0x1:
    case 0xb:
    case 0xe:
        ready = 1;
        break;
    }
    if (ready || chara->IsTalking() || late) {
        // As in AIBehaviorAction: SetDirection takes a place and a direction here.
        const Eva::EmVector position = order.m_position;
        const Eva::EmVector from = chara->m_position7f0;
        const Eva::EmVector way = Subtract(position, from);
        chara->SetDirection(&position, &way);
        if (late) {
            chara->sub_140487330(0x12);
        } else {
            command->InjectButtons(LOBBY_BTN_TELEPORT);
        }
        m_step = std::bind(&AIBehaviorMove::WaitTeleport, this, _1, _2, _3, _4);
        m_last_state = 0x12;
    }
    return AiConst::BEHAVIOR_RUNNING;
}

AiConst::BehaviorResultType AIBehaviorMove::WaitTeleport(float elapsed, const AiOrderParam& order, ILobbyChara* chara, Command* command) {
    Stop(chara);
    if (chara->m_state_id720 != 0x12) {
        m_last_state = -1;
        chara->sub_14048c0f0(order.m_yaw, 0);
        m_teleporting = 0;
        return AiConst::BEHAVIOR_FINISHED;
    }
    return AiConst::BEHAVIOR_RUNNING;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
