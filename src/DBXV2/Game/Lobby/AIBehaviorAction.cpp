#include "Game/Lobby/AIBehaviorAction.h"
#include <math.h>
#include "Game/Common/Chara.h"
#include "Game/Lobby/Command.h"
#include "Game/Lobby/ILobbyChara.h"

namespace XG {
namespace Game {
namespace Lobby {

using std::placeholders::_1;
using std::placeholders::_2;
using std::placeholders::_3;

static __forceinline float Length(const Eva::EmVector& a, const Eva::EmVector& b) {
    Eva::EmVector d;
    d.v = _mm_sub_ps(a.v, b.v);
    const float x = d.x;
    const float y = d.y;
    const float z = d.z;
    return sqrtf(y * y + x * x + z * z);
}

static __forceinline Eva::EmVector Transform(const Eva::EmMatrix& m, const Eva::EmVector& v) {
    Eva::EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.x), m.r[0]), _mm_mul_ps(_mm_set1_ps(v.y), m.r[1])),
                                _mm_mul_ps(_mm_set1_ps(v.z), m.r[2])),
                     m.r[3]);
    return r;
}

AIBehaviorAction::AIBehaviorAction() : m_unk08(nullptr) {
    m_step = std::bind(&AIBehaviorAction::Start, this, _1, _2, _3);
}

AiConst::BehaviorResultType AIBehaviorAction::Update(float elapsed, const AiOrderParam& order, ILobbyChara* chara) {
    if (order.m_type != 0) {
        if (chara != nullptr) {
            Command* command = chara->m_command628;
            if (command != nullptr) {
                command->InjectButtons(0);
                command->InjectStick(0.0f, 0.0f);
                command->SetStickTilt(0.0f);
            }
        }
        if (m_step) {
            return m_step(elapsed, order, chara);
        }
    }
    return AiConst::BEHAVIOR_FINISHED;
}

AiConst::BehaviorResultType AIBehaviorAction::Start(float elapsed, const AiOrderParam& order, ILobbyChara* chara) {
    int state = order.m_state;
    int action = order.m_action;
    if (chara != nullptr) {
        if (chara->m_state_id720 == 0xa || chara->m_state_id720 == 0x11) {
            return AiConst::BEHAVIOR_RUNNING;
        }
        chara->sub_14048c0f0(order.m_yaw, 0);
        if (state != 0xb || Length(order.m_position, chara->m_position7f0) < 0.1f) {
            switch (state) {
            case 0x0:
            case 0x1:
            case 0xa:
            case 0xb:
            case 0xe:
            case 0x10:
            case 0x11:
            case 0x14:
            case 0x15:
                if (action == 0x15) {
                    m_step = std::bind(&AIBehaviorAction::Teleport, this, _1, _2, _3);
                    return AiConst::BEHAVIOR_RUNNING;
                }
                chara->PlayAction(action, 0, 0);
                if (chara->m_state_id720 != state) {
                    chara->sub_140487330(state);
                }
                switch (action) {
                case 0x1c:
                case 0x1d:
                case 0x1f:
                case 0x20:
                case 0x5d:
                case 0x61:
                    m_step = std::bind(&AIBehaviorAction::WaitAction, this, _1, _2, _3);
                    return AiConst::BEHAVIOR_RUNNING;
                }
                break;
            }
        }
    }
    m_step = nullptr;
    return AiConst::BEHAVIOR_FINISHED;
}

AiConst::BehaviorResultType AIBehaviorAction::WaitAction(float elapsed, const AiOrderParam& order, ILobbyChara* chara) {
    if (chara->m_action630.sub_140491590() != 0) {
        switch (chara->m_action630.m_id) {
        case 0x5d:
        case 0x61:
            chara->sub_140487330(1);
            break;
        }
        return AiConst::BEHAVIOR_FINISHED;
    }
    return AiConst::BEHAVIOR_RUNNING;
}

AiConst::BehaviorResultType AIBehaviorAction::Teleport(float elapsed, const AiOrderParam& order, ILobbyChara* chara) {
    Eva::EmVector forward(0.0f, 0.0f, -1.0f, 1.0f);
    const float s = sinf(order.m_yaw);
    const float c = cosf(order.m_yaw);
    Eva::EmMatrix turn;
    const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
    turn.Row(0) = identity.Row(0);
    turn.Row(1) = identity.Row(1);
    turn.Row(2) = identity.Row(2);
    turn.Row(3) = identity.Row(3);
    turn.m[0][0] = c;
    turn.m[0][2] = -s;
    turn.m[2][0] = s;
    turn.m[2][2] = c;
    forward = Transform(turn, forward);
    {
        // The parameters are called forward and up there, but this caller gives a place and a direction.
        Eva::EmVector position = order.m_position;
        chara->SetDirection(&position, &forward);
    }
    chara->sub_140487330(0x12);
    m_step = std::bind(&AIBehaviorAction::Arrive, this, _1, _2, _3);
    return AiConst::BEHAVIOR_RUNNING;
}

AiConst::BehaviorResultType AIBehaviorAction::Arrive(float elapsed, const AiOrderParam& order, ILobbyChara* chara) {
    if (chara->m_state_id720 != 0x12) {
        chara->PlayAction(0x15, 0, 0);
        m_step = std::bind(&AIBehaviorAction::WaitAction, this, _1, _2, _3);
    }
    return AiConst::BEHAVIOR_RUNNING;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
