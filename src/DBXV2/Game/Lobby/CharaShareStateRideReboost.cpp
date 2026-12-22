#include "XG/Heap.h"
#include "Game/Lobby/CharaShareStates.h"
#include "Game/Lobby/CharaStateUtil.h"

namespace XG {
namespace Game {
namespace Lobby {

namespace {

enum RideReboostAction {
    ACTION_RUN = 0x23,
    ACTION_RUN_RIDE3 = 0x2c
};

}  // namespace

void CharaShareStateRideReboost::vf01() {
    CharaStateShareBase::vf01();
    m_unknown38 = 0;
    m_action3c = -1;
    m_chara->PlayAction(SelectRideAction(m_chara, ACTION_RUN, ACTION_RUN_RIDE3), 0, 0);
    m_chara->sub_14048c4a0();
    if (m_chara->m_ride610 != nullptr) {
        m_chara->GetRide()->sub_14049fd60(3);
        m_chara->GetRide()->Start();
    }
    m_time40 = 0.0f;
    MarkRideMoving(m_chara);
}

void CharaShareStateRideReboost::vf04(float elapsed) { MoveRide(elapsed); }

int CharaShareStateRideReboost::vf03(float) {
    MarkRideMoving(m_chara);
    if (IsRideCrashed() != 0) {
        AlignToGround();
        return LOBBY_STATE_TELEPORT;
    }
    if (IsRideStopped() != 0) {
        m_chara->GetRide()->ClearUnk38();
        SetRideVelocity();
    }
    int next = CheckRideTransition(0, 0);
    if (next != 0) {
        return next;
    }
    return LengthSq(m_chara->m_velocity810) <= 0.0f ? LOBBY_STATE_RIDE_FW : 0;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
