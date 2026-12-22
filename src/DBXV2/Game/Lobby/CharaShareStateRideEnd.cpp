#include "XG/Heap.h"
#include "Game/Common/Chara.h"
#include "Game/Lobby/CharaPet.h"
#include "Game/Lobby/CharaShareStates.h"
#include "Game/Lobby/CharaStateUtil.h"
#include "Game/Lobby/Command.h"

namespace XG {
namespace Game {
namespace Lobby {

namespace {

enum RideEndAction {
    ACTION_RIDE_END = 0x1f,
    ACTION_RIDE_END_START = 0x20,
    ACTION_PET_END = 0xfa
};

}  // namespace

void CharaShareStateRideEnd::vf01() {
    CharaStateShareBase::vf01();
    m_chara->sub_14048f820(0.0f);
    if (m_chara->GetRide() != nullptr && m_chara->GetRide()->IsStarting() != 0) {
        if (m_chara->GetRide()->GetPet()->sub_14049af40() != 0) {
            m_chara->m_flags3c8 |= LOBBY_CHARA_PET_CHANGE;
        }
        m_chara->PlayAction(ACTION_PET_END, 0, 0);
        m_chara->GetRide()->EndPet(0);
    } else {
        m_chara->PlayAction(ACTION_RIDE_END_START, 0, 0);
    }
    m_chara->m_flags3b4 &= ~LOBBY_CHARA_ON_RIDE;
    m_chara->SetVelocity(Eva::EmMathConst::vZero);
    m_chara->SetAccel(Eva::EmMathConst::vZero);
    if (m_chara->m_command628 != nullptr) {
        m_chara->m_command628->sub_14001f580();
    }
    if (m_chara->GetRide() != nullptr) {
        m_chara->GetRide()->sub_14049fd60(RIDE_STEP_STOP);
    }
}

int CharaShareStateRideEnd::vf03(float elapsed) {
    int action = m_chara->GetRide() != nullptr && m_chara->GetRide()->IsStarting() != 0 ? ACTION_PET_END : ACTION_RIDE_END;
    if (IsAction(GetAction(), action) && IsActionDone(GetAction(), action)) {
        if (action == ACTION_PET_END) {
            m_chara->m_flags3c8 &= ~LOBBY_CHARA_PET_CHANGE;
            m_chara->GetRide()->sub_1404a0080(0);
        }
        m_chara->sub_1404871e0(0);
        return LOBBY_STATE_FW;
    }
    if (IsAction(GetAction(), ACTION_RIDE_END_START) && IsActionDone(GetAction(), ACTION_RIDE_END_START)) {
        m_chara->PlayAction(ACTION_RIDE_END, 0, 0);
        m_chara->sub_1404899e0();
        if (m_chara->GetRide() != nullptr) {
            m_chara->GetRide()->sub_1404a0080(0);
        }
    }
    return LOBBY_STATE_NONE;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
