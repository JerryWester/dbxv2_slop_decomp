#include "XG/Heap.h"
#include "Game/Common/Chara.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Lobby/CharaPet.h"
#include "Game/Lobby/CharaShareStates.h"
#include "Game/Lobby/CharaStateUtil.h"

namespace XG {
namespace Game {
namespace Lobby {

namespace {

enum RideStartAction {
    ACTION_RIDE_START = 0x1e,
    ACTION_PET_START = 0xfa
};

const float START_DELAY = 0.5f;

}  // namespace

void CharaShareStateRideStart::vf01() {
    CharaStateShareBase::vf01();
    m_chara->sub_14048f820(0.0f);
    if (m_chara->GetRide() != nullptr && m_chara->GetRide()->IsStarting() != 0) {
        if (m_chara->GetRide()->GetPet()->sub_14049afb0() != 0) {
            m_chara->m_flags3c8 |= LOBBY_CHARA_PET_CHANGE;
        }
        m_chara->PlayAction(ACTION_PET_START, 0, 0);
        m_chara->GetRide()->EndPet(1);
    } else {
        m_chara->PlayAction(ACTION_RIDE_START, 0, 0);
    }
    m_unknown28->vf02(0.0f);
    m_unknown28->vf05(1.0f / Common::GetRenderFrameRate());
    m_chara->SetVelocity(Eva::EmMathConst::vZero);
    m_chara->SetAccel(Eva::EmMathConst::vZero);
    if (m_chara->GetRide() != nullptr) {
        m_chara->GetRide()->sub_14049fd60(RIDE_STEP_STOP);
    }
    if (m_chara->m_unk39c == 0) {
        m_delay38 = START_DELAY;
    }
}

int CharaShareStateRideStart::vf03(float elapsed) {
    if (m_chara->m_unk39c == 0 && m_delay38 > 0.0f) {
        m_delay38 -= elapsed;
        if (m_delay38 < 0.0f) {
            m_delay38 = 0.0f;
        }
        return LOBBY_STATE_NONE;
    }
    if (m_chara->GetRide() != nullptr && m_chara->GetRide()->IsStarting() != 0) {
        if (IsActionDone(GetAction(), ACTION_PET_START)) {
            m_chara->m_flags3c8 &= ~LOBBY_CHARA_PET_CHANGE;
            m_chara->GetRide()->StartPet();
            return LOBBY_STATE_FW;
        }
    } else if (IsActionDone(GetAction(), ACTION_RIDE_START)) {
        return LOBBY_STATE_RIDE_FW;
    }
    return LOBBY_STATE_NONE;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
