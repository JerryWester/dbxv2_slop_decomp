#include "XG/Heap.h"
#include "Game/Lobby/CharaShareStates.h"
#include "Game/Lobby/CharaStateUtil.h"
#include "Game/Lobby/Command.h"

namespace XG {
namespace Game {
namespace Lobby {

namespace {

const int ACTION_FALL = 0xe;
const int ACTION_FALL_END = 0x12;
const int CUE_FALL_LOOP = 0x58;
const int CUE_FALL_END = 0x5b;
const long long GROUND_NO_LANDING = 0x10;  // in GetGroundKind; the character takes off again there

}  // namespace

void CharaShareStateFall::vf02() {
    if (m_chara->m_unk5c0 != nullptr) {
        m_chara->m_unk5c0->sub_1404a1d70(0, CUE_FALL_LOOP, 500);
    }
}

void CharaShareStateFall::vf01() {
    CharaStateShareBase::vf01();
    m_chara->sub_14048c4a0();
    m_chara->sub_14048f820(0.0f);
    m_chara->PlayAction(ACTION_FALL, 0, 0);
    if (m_chara->m_unk5c0 != nullptr) {
        m_chara->m_unk5c0->sub_1404a1870(0, CUE_FALL_LOOP, 2);
    }
    MarkRideMoving(m_chara);
}

int CharaShareStateFall::vf03(float) {
    Command* command = m_chara->m_command628;
    MarkRideMoving(m_chara);
    int next = checkInterrupt();
    if (next != 0) {
        return next;
    }
    if ((m_chara->m_flags3c8 & LOBBY_CHARA_NO_AIR) != 0 && m_chara->IsAirborne()) {
        return LOBBY_STATE_FREE_FALL;
    }
    if (m_chara->sub_140489080() != 0 || m_chara->m_follow608 != nullptr) {
        if (command != nullptr && command->IsFallHeld() == 0) {
            return CheckMovementOrIdle(0, 0);
        }
        if (IsStickTiltedRun() != 0) {
            return LOBBY_STATE_RUN;
        }
        if (IsStickTiltedWalk() != 0) {
            return LOBBY_STATE_WALK;
        }
    }
    if (IsActionDone(GetAction(), ACTION_FALL_END)) {
        return CheckMovementOrIdle(0, 0);
    }
    if (GetAction()->m_id != ACTION_FALL_END && m_chara->CheckGroundContact() != 0) {
        if ((m_chara->GetGroundKind() & GROUND_NO_LANDING) != 0) {
            return LOBBY_STATE_FW;
        }
        m_chara->sub_1404899e0();
        m_chara->PlayAction(ACTION_FALL_END, 0, 0);
        if (m_chara->m_unk5c0 != nullptr) {
            m_chara->m_unk5c0->sub_1404a1870(0, CUE_FALL_END, 0);
        }
    }
    return 0;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
