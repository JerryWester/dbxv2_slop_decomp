#include "XG/Heap.h"
#include "Game/Common/Chara.h"
#include "Game/Lobby/CharaPet.h"
#include "Game/Lobby/CharaShareStates.h"
#include "Game/Lobby/CharaStateUtil.h"

namespace XG {
namespace Game {
namespace Lobby {

namespace {

enum TeleportAction {
    ACTION_LEAVE = 0x13,
    ACTION_ARRIVE = 0x14,
    ACTION_LEAVE_WALK_ONLY = 0x1a,
    ACTION_ARRIVE_WALK_ONLY = 0x1b,
    ACTION_LEAVE_RIDE = 0x28,
    ACTION_ARRIVE_RIDE = 0x29,
    ACTION_LEAVE_RIDE3 = 0x31,
    ACTION_ARRIVE_RIDE3 = 0x32
};

const float MAX_ACTION_TIME = 3.0f;

}  // namespace

inline int CharaShareStateTeleport::SelectAction(int action, int walkOnly, int ride, int ride3) {
    if ((m_chara->m_flags3b4 & LOBBY_CHARA_ON_RIDE) != 0) {
        int id = m_chara->GetRide()->GetRideId();
        if (id == RIDE_ID_OWN_ACTIONS) {
            return ride3;
        }
        return ride;
    }
    if ((m_chara->m_flags3c8 & LOBBY_CHARA_WALK_ONLY) != 0) {
        return walkOnly;
    }
    return action;
}

void CharaShareStateTeleport::vf02() {
    m_chara->m_flags3c8 &= ~LOBBY_CHARA_TELEPORT;
}

void CharaShareStateTeleport::vf01() {
    CharaStateShareBase::vf01();
    m_chara->SetVelocity(Eva::EmMathConst::vZero);
    m_chara->SetAccel(Eva::EmMathConst::vZero);
    int action = SelectAction(ACTION_LEAVE, ACTION_LEAVE_WALK_ONLY, ACTION_LEAVE_RIDE, ACTION_LEAVE_RIDE3);
    m_chara->PlayAction(action, 0, 0);
    if (m_chara->m_ride610 != nullptr) {
        if ((m_chara->m_flags3b4 & LOBBY_CHARA_ON_RIDE) != 0) {
            m_chara->m_ride610->sub_14049fd60(0);
        }
        if (m_chara->GetRide()->IsRiding() != 0 && m_chara->GetRide()->GetPet()->IsReady() != 0) {
            m_petWaiting78 = 1;
            m_chara->GetRide()->sub_1404a0080(0);
        }
    }
    m_func = std::bind(&CharaShareStateTeleport::UpdateLeave, this, std::placeholders::_1);
}

int CharaShareStateTeleport::vf03(float elapsed) {
    if (m_func) {
        return m_func(elapsed);
    }
    return CheckMovementOrIdle(0, 0);
}

int CharaShareStateTeleport::UpdateArrive(float elapsed) {
    m_time14 += elapsed;
    if (m_chara->m_unk5a8 != nullptr) {
        m_chara->m_unk5a8->vf51(0, 0.0f);
    }
    if (GetAction()->sub_140491590() == 0 && m_time14 < MAX_ACTION_TIME) {
        return 0;
    }
    m_func = nullptr;
    m_time14 = 0.0f;
    m_chara->m_flags3c8 &= ~LOBBY_CHARA_TELEPORT;
    if (m_chara->m_unk39c == 0 && (m_chara->m_flags3c8 & LOBBY_CHARA_WALK_ONLY) != 0) {
        m_chara->m_flags3c8 |= 0x40000;
    }
    if ((m_chara->m_flags3b4 & LOBBY_CHARA_ON_RIDE) != 0) {
        return CheckRideOrIdle(0, 0);
    }
    if (m_petWaiting78 != 0) {
        if (m_chara->sub_1404893a0() == 0 && m_chara->m_ride610 != nullptr && m_chara->GetRide()->IsStarting() != 0) {
            m_chara->GetRide()->StartPet();
        }
        m_petWaiting78 = 0;
    }
    return CheckMovementOrIdle(0, 0);
}

int CharaShareStateTeleport::UpdateLeave(float elapsed) {
    m_time14 += elapsed;
    if (m_chara->m_unk5a8 != nullptr) {
        m_chara->m_unk5a8->vf51(0, 0.0f);
    }
    if (GetAction()->sub_140491590() != 0 || m_time14 >= MAX_ACTION_TIME) {
        {
            Eva::EmVector position = Eva::EmMathConst::vW;
            Eva::EmVector unknown = Eva::EmMathConst::vW;
            Eva::EmVector target = m_chara->sub_140488440();
            position.x = target.x;
            position.y = target.y;
            position.z = target.z;
            position.w = 1.0f;
            Eva::EmVector direction = m_chara->sub_140488430();
            m_chara->sub_14048bf70(direction, 1);
            m_chara->sub_140489ad0(8, &position, &unknown, elapsed);
        }
        int action = SelectAction(ACTION_ARRIVE, ACTION_ARRIVE_WALK_ONLY, ACTION_ARRIVE_RIDE, ACTION_ARRIVE_RIDE3);
        m_chara->PlayAction(action, 0, 0);
        m_chara->m_flags3c8 |= LOBBY_CHARA_TELEPORT;
        m_time14 = 0.0f;
        m_func = std::bind(&CharaShareStateTeleport::UpdateArrive, this, std::placeholders::_1);
    }
    return 0;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
