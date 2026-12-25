#include "XG/Heap.h"
#include "Game/Common/Chara.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Lobby/CharaShareStates.h"
#include "Game/Lobby/CharaStateUtil.h"
#include "Game/System/UserLog.h"

// The game has a copy of its own at 0x1404b90b0, which vf01 calls at 0x1404b92d4.
extern template std::function<void(float)>& std::function<void(float)>::operator=(
    decltype(std::bind(static_cast<void (XG::Game::Lobby::CharaShareStateRideFw::*)(float)>(nullptr),
                       static_cast<XG::Game::Lobby::CharaShareStateRideFw*>(nullptr), std::placeholders::_1))&&);

namespace XG {
namespace Game {
namespace Lobby {

namespace {

enum RideFwAction {
    ACTION_IDLE = 0x21,
    ACTION_IDLE_RIDE3 = 0x2a
};

}  // namespace

void CharaShareStateRideFw::vf01() {
    CharaStateShareBase::vf01();
    m_unknown38 = 0;
    m_action3c = -1;
    m_chara->PlayAction(SelectRideAction(m_chara, ACTION_IDLE, ACTION_IDLE_RIDE3), 0, 0);
    m_chara->sub_14048c4a0();

    if (m_chara->m_unk724 == LOBBY_STATE_RIDE_START) {
        if (m_chara->m_ride610 != nullptr) {
            m_chara->GetRide()->Start();
            m_chara->GetRide()->sub_14049fd60(0);
            if (m_chara->m_unk39c == 0) {
                System::UserLog::Send(0xb, 0xb, 0, 1);
                System::UserLog::Send(0xd, 0x10, 0, 0);
            }
        }
    } else if (m_chara->m_ride610 != nullptr) {
        m_chara->GetRide()->Start();
    }
    m_unknown28->vf02(0.0f);
    m_unknown28->vf05(1.0f / Common::GetRenderFrameRate());
    m_time40 = 0.0f;
    m_update = std::bind(&CharaShareStateRideFw::UpdateNone, this, std::placeholders::_1);
    MarkRideMoving(m_chara);
}

void CharaShareStateRideFw::vf04(float elapsed) { MoveRide(elapsed); }

int CharaShareStateRideFw::vf03(float elapsed) {
    m_chara->GetRide()->ClearUnk38();
    MarkRideMoving(m_chara);
    if (IsRideCrashed() != 0) {
        AlignToGround();
        return LOBBY_STATE_TELEPORT;
    }
    int next = CheckRideTransition(0, 0);
    if (next != 0) {
        return next;
    }
    if (m_update) {
        m_update(elapsed);
    }
    return 0;
}

void CharaShareStateRideFw::UpdateNone(float) {}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
