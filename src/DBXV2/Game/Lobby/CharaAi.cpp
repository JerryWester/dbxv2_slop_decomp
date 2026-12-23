#include "XG/HeapManager.h"
#include "XG/Heap.h"
#include "Game/Lobby/AIBehaviorMoveMath.h"
#include "Game/Lobby/CharaAi.h"
#include "Game/Lobby/CharaStateShareBase.h"
#include "Game/Lobby/IAiBehavior.h"
#include "Game/Lobby/ILobbyChara.h"

namespace XG {
namespace Game {
namespace Lobby {

// GUESS: the character of the player.
extern ILobbyChara* g_1415851d8;

namespace {

inline int IsOtherAction(int action, const ILobbyChara* chara) {
    if (action != chara->m_action630.m_id) {
        return 1;
    }
    return 0;
}

// range: the square of the distance
inline int IsFar(const Eva::EmVector& a, const Eva::EmVector& b, float range) {
    if (LengthSquared(Subtract(a, b)) >= range) {
        return 1;
    }
    return 0;
}

inline int IsEqual(Eva::EmVector b, Eva::EmVector a) {
    return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
}

const Eva::EmVector FORWARD_AXIS(0.0f, 0.0f, -1.0f, 1.0f);

// The two states of a character that jumps or lands.
inline int IsJumpState(int state) { return state == 4 || state == 8; }

}  // namespace

// Whether an action, not a movement, brings the character into this state.
static int IsReachedByAction(int state, ILobbyChara* chara) {
    if (state == 0x13 || state == 0x14) {
        return 1;
    }
    if (chara != nullptr) {
        const int current = chara->m_state_id720;
        if (current != 1 && state == 1) {
            return 1;
        }
        if (current != 0x12) {
            if (state == 0xa) {
                return 1;
            }
            if (state == 0x10 || state == 0x11) {
                return 1;
            }
        }
    }
    if (state == 0x15 || state == 0) {
        return 1;
    }
    return 0;
}

CharaAi::CharaAi(ILobbyChara* chara)
    : m_mode(-1),
      m_chara(chara),
      m_unk10(Eva::EmMathConst::vZero),
      m_unk30(-1),
      m_unk34(-1),
      m_unk38(0),
      m_speed_factor(1.0f),
      m_result(-1),
      m_control(nullptr),
      m_unkc8(-1),
      m_near_speed(1.0f),
      m_brake(0) {
    m_direction.Set(0.0f, 0.0f, -1.0f, 0.0f);
}

CharaAi::~CharaAi() {
    ClearRoute();
    m_update = nullptr;
    if (m_control != nullptr) {
        delete m_control;
        m_control = nullptr;
    }
}

void CharaAi::Reset(int mode) {
    m_order.Clear();
    ClearRoute();
    SetMode(mode);
}

float CharaAi::sub_140494860() { return m_speed_factor; }

void CharaAi::Start(int mode) {
    SetMode(mode);
    m_control = XG_NEW AiBehaviorControl;
}

void CharaAi::sub_140494900() {
    m_direction = FORWARD_AXIS;
}

void CharaAi::sub_140494910(Eva::EmVector direction) { m_direction = direction; }

void CharaAi::SetSpeedFactor(float factor) {
    if (factor < 0.0f) {
        factor = 0.01f;
    }
    if (factor > 3.0f) {
        factor = 3.0f;
    }
    m_speed_factor = factor;
}

void CharaAi::sub_140494950(int arg) { m_brake = arg; }

void CharaAi::sub_140494960(float speed) { m_near_speed = speed; }

void CharaAi::ClearRoute() {
    const auto end = m_route.end();
    for (auto it = m_route.begin(); it != end; ++it) {
        if (*it != nullptr) {
            delete *it;
            *it = nullptr;
        }
    }
    m_route.clear();
}

void CharaAi::PopRoute() {
    auto it = m_route.begin();
    if (*it != nullptr) {
        delete *it;
        *it = nullptr;
    }
    m_route.erase(it);
    m_route.shrink_to_fit();
}

int CharaAi::IsRoutePointOrdered() {
    const AiRoutePoint* point = m_route.front();
    return IsEqual(point->m_position, m_order.m_position) && point->m_action == m_order.m_action &&
           point->m_state == m_order.m_state;
}

void CharaAi::SetMode(int mode) {
    m_mode = mode;
    switch (mode) {
    case MODE_STOP:
        if (m_update) {
            ChangeBehavior(AiBehaviorControl::KIND_FW);
            m_update = nullptr;
        }
        break;
    case MODE_ROUTE:
        m_update = std::bind(&CharaAi::UpdateRoute, this, std::placeholders::_1);
        break;
    case MODE_RUN_TO_PLAYER:
        m_update = std::bind(&CharaAi::UpdateRunToPlayer, this, std::placeholders::_1);
        break;
    case MODE_MOVE_TO_PLAYER:
        m_update = std::bind(&CharaAi::UpdateMoveToPlayer, this, std::placeholders::_1);
        break;
    case MODE_NPC:
        m_update = std::bind(&CharaAi::UpdateNpc, this, std::placeholders::_1);
        break;
    }
}

void CharaAi::UpdateMoveToPlayer(float elapsed) {
    if (m_chara == nullptr) {
        return;
    }
    OrderToPlayer();
    if (IsFar(m_order.m_position, m_chara->m_position7f0, 4.0f)) {
        ChangeBehavior(AiBehaviorControl::KIND_MOVE);
    } else {
        ChangeBehavior(AiBehaviorControl::KIND_FW);
    }
}

void CharaAi::UpdateRunToPlayer(float elapsed) {
    if (m_chara == nullptr) {
        return;
    }
    m_chara->m_flags3c8 |= 0x1000;
    m_chara->m_flags3c8 |= 0x8000;
    m_chara->m_flags3c8 |= 0x4000;
    OrderToPlayer();
    if (IsFar(m_order.m_position, m_chara->m_position7f0, 4.0f)) {
        ChangeBehavior(AiBehaviorControl::KIND_RUN);
    } else {
        ChangeBehavior(AiBehaviorControl::KIND_FW);
    }
    if (m_control != nullptr) {
        m_result = m_control->Update(elapsed, m_order, m_chara);
    }
}

void CharaAi::UpdateRoute(float elapsed) {
    if (m_result == AiConst::BEHAVIOR_RUNNING) {
        if (m_order.m_type != 0 && IsJumpState(m_order.m_state)) {
            OrderNextJump();
        }
        m_order.m_no_brake = m_route.size() >= 2;
        return;
    }
    OrderNextPoint();
    ILobbyChara* chara = m_chara;
    const int action = m_order.m_action;
    const int state = m_order.m_state;
    if (m_order.m_type == 0) {
        ChangeBehavior(AiBehaviorControl::KIND_FW);
    } else if (state != chara->m_state_id720) {
        if (IsReachedByAction(state, chara)) {
            ChangeBehavior(AiBehaviorControl::KIND_ACTION);
        } else {
            ChangeBehavior(AiBehaviorControl::KIND_MOVE);
        }
    } else if (IsOtherAction(action, chara) && IsReachedByAction(state, chara)) {
        ChangeBehavior(AiBehaviorControl::KIND_ACTION);
    } else if (IsFar(m_order.m_position, chara->m_position7f0, 1.0f)) {
        ChangeBehavior(AiBehaviorControl::KIND_MOVE);
    } else if (IsOtherAction(action, chara)) {
        ChangeBehavior(AiBehaviorControl::KIND_ACTION);
    } else {
        ChangeBehavior(AiBehaviorControl::KIND_FW);
    }
    if (m_control != nullptr) {
        m_result = m_control->Update(elapsed, m_order, m_chara);
    }
}

void CharaAi::UpdateNpc(float elapsed) {
    if (m_chara == nullptr || m_result == AiConst::BEHAVIOR_RUNNING) {
        return;
    }
    sub_1404952b0();
    const int action = m_order.m_action;
    const int state = m_order.m_state;
    if (m_order.m_type == 0) {
        ChangeBehavior(AiBehaviorControl::KIND_FW);
    } else if (state != m_chara->m_state_id720) {
        if (IsReachedByAction(state, m_chara)) {
            ChangeBehavior(AiBehaviorControl::KIND_ACTION);
        } else {
            ChangeBehavior(AiBehaviorControl::KIND_NPC_MOVE);
        }
    } else if (IsOtherAction(action, m_chara)) {
        ChangeBehavior(AiBehaviorControl::KIND_ACTION);
    } else {
        ChangeBehavior(AiBehaviorControl::KIND_FW);
    }
    if (m_control != nullptr) {
        m_result = m_control->Update(elapsed, m_order, m_chara);
    }
}

void CharaAi::OrderToPlayer() {
    if (g_1415851d8 == nullptr) {
        m_order.Clear();
        return;
    }
    m_order.Set(g_1415851d8->m_position7f0, g_1415851d8->m_yaw910, -1, 3);
}

void CharaAi::OrderNextPoint() {
    const Eva::EmVector position = m_order.m_position;
    const float yaw = m_order.m_yaw;
    const Eva::EmVector current = m_chara->m_position7f0;
    int jump = 0;
    if (m_order.m_state == 4 || m_order.m_state == 8) {
        jump = 1;
    }
    if (!m_route.empty() && IsRoutePointOrdered()) {
        PopRoute();
    }
    if (m_route.empty()) {
        if (m_order.m_type != 0) {
            if (LengthSquared(Subtract(position, current)) < 1.0f) {
                m_order.Clear();
            } else {
                m_order.Set(position, yaw, -1, -1);
                m_order.SetSlowNear(5.0f, 3.0f, 1.0f);
            }
        }
        return;
    }
    const AiRoutePoint* point = m_route.front();
    const int state = point->m_state;
    m_order.Set(point->m_position, point->m_yaw, point->m_action, state, point->m_unk24);
    if (point->m_slow_near != 0) {
        m_order.SetSlowNear(point->m_near_distance, point->m_near_speed, point->m_near_speed_rate);
    }
    if (state == 4) {
        if (jump != 0) {
            m_order.m_keep_height = 1;
        }
    } else if (state == 8) {
        if (jump != 0) {
            m_order.m_keep_height = 1;
        }
    }
}

void CharaAi::OrderNextJump() {
    int jump = 0;
    if (m_order.m_state == 4 || m_order.m_state == 8) {
        jump = 1;
    }
    if (!m_route.empty() && IsRoutePointOrdered()) {
        PopRoute();
    }
    if (m_route.empty()) {
        return;
    }
    const AiRoutePoint* point = m_route.front();
    const int state = point->m_state;
    int action = point->m_action;
    int landed = 0;
    if (jump != 0 && m_route.size() > 1) {
        const AiRoutePoint* next = m_route[1];
        if (m_chara->IsJumpAction(next->m_action) == 0) {
            action = next->m_action;
            jump = 0;
            landed = 1;
        } else if (m_chara->IsLandAction(next->m_action) == 0) {
            action = next->m_action;
            jump = 0;
            landed = 1;
        }
    }
    if (landed != 0 || IsJumpState(state)) {
        m_order.Set(point->m_position, point->m_yaw, action, state, point->m_unk24);
        if (point->m_slow_near != 0) {
            m_order.SetSlowNear(point->m_near_distance, point->m_near_speed, point->m_near_speed_rate);
        }
        if (state == 4) {
            if (jump != 0) {
                m_order.m_keep_height = 1;
            }
        } else if (state == 8) {
            if (jump != 0) {
                m_order.m_keep_height = 1;
            }
        }
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
