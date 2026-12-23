#include "XG/Heap.h"
#include "Game/Lobby/CharaShareStates.h"
#include "Game/Lobby/CharaStateUtil.h"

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

void CharaShareStateSuiteHeight::vf02() {
    if (m_chara->m_unk5c0 != nullptr) {
        m_chara->m_unk5c0->sub_1404a1d70(0, CUE_FALL_LOOP, 500);
    }
}

void CharaShareStateSuiteHeight::vf01() {
    CharaStateShareBase::vf01();
    m_chara->sub_14048c4a0();
    m_chara->sub_14048f820(0.0f);
    m_chara->PlayAction(ACTION_FALL, 0, 0);
    if (m_chara->m_unk5c0 != nullptr) {
        m_chara->m_unk5c0->sub_1404a1870(0, CUE_FALL_LOOP, 2);
    }
    m_chara->m_action630.m_speed90 = 1.5f;
    MarkRideMoving(m_chara);
}

int CharaShareStateSuiteHeight::vf03(float) {
    MarkRideMoving(m_chara);
    int next = checkInterrupt();
    if (next != 0) {
        return next;
    }
    if (m_chara->sub_140489080() != 0 || m_chara->m_follow608 != nullptr) {
        if (IsActionDone(GetAction(), ACTION_FALL_END)) {
            return LOBBY_STATE_FW;
        }
        if (IsStickTiltedRun() != 0) {
            return LOBBY_STATE_RUN;
        }
        if (IsStickTiltedWalk() != 0) {
            return LOBBY_STATE_WALK;
        }
    }
    if (GetAction()->m_id == ACTION_FALL && m_chara->sub_140489560() != 0) {
        AlignToGround();
        return LOBBY_STATE_TELEPORT;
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
