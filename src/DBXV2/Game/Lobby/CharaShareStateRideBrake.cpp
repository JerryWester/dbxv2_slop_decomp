#include "XG/Heap.h"
#include "Game/Lobby/CharaShareStates.h"
#include "Game/Lobby/CharaStateUtil.h"

namespace XG {
namespace Game {
namespace Lobby {

namespace {

enum RideBrakeAction {
    ACTION_IDLE = 0x21,
    ACTION_BRAKE = 0x26,
    ACTION_IDLE_RIDE3 = 0x2a,
    ACTION_BRAKE_RIDE3 = 0x2f
};

}  // namespace

inline int CharaShareStateRideBrake::GetBrakeAction() {
    return SelectRideAction(m_chara, ACTION_BRAKE, ACTION_BRAKE_RIDE3);
}

void CharaShareStateRideBrake::vf01() {
    CharaStateShareBase::vf01();
    m_unknown38 = 0;
    m_action3c = -1;
    int action;
    if (LengthSq(m_chara->m_velocity810) <= 0.0f) {
        action = SelectRideAction(m_chara, ACTION_IDLE, ACTION_IDLE_RIDE3);
    } else {
        action = GetBrakeAction();
    }
    m_chara->PlayAction(action, 0, 0);
    m_chara->sub_14048c4a0();
    m_time40 = 0.0f;
    if (m_chara->m_ride610 != nullptr) {
        m_chara->GetRide()->sub_14049fd60(5);
        m_chara->GetRide()->Start();
    }
    MarkRideMoving(m_chara);
}

void CharaShareStateRideBrake::vf04(float elapsed) { MoveRide(elapsed); }

int CharaShareStateRideBrake::vf03(float) {
    MarkRideMoving(m_chara);
    int brakeAction = GetBrakeAction();
    if (m_chara->GetActionId() == brakeAction && LengthSq(m_chara->m_velocity810) <= 0.0f) {
        m_chara->PlayAction(SelectRideAction(m_chara, ACTION_IDLE, ACTION_IDLE_RIDE3), 0, 0);
    }
    int next = CheckRideTransition(0, 0);
    if (IsRideCrashed() != 0) {
        AlignToGround();
        return LOBBY_STATE_TELEPORT;
    }
    if (IsRideStopped() != 0) {
        m_chara->GetRide()->ClearUnk38();
        SetRideVelocity();
    }
    if (IsRiseInput() != 0) {
        return 0;
    }
    if (next != 0) {
        return next;
    }
    if (LengthSq(m_chara->m_velocity810) <= 0.0f) {
        return LOBBY_STATE_RIDE_FW;
    }
    return 0;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
