#include "XG/Heap.h"
#include "Game/Lobby/CharaShareStates.h"
#include "Game/Lobby/CharaStateUtil.h"
#include "Game/Lobby/Command.h"

namespace XG {
namespace Game {
namespace Lobby {

extern float dat_1414b959c;  // 0.8660254, cosine of 30 degrees

namespace {

enum FreeFallAction {
    ACTION_FALL = 0x11,  // these two are added to the offset of the action group
    ACTION_LAND = 0x12,
    ACTION_FALL_WALK_ONLY = 0x19
};

}  // namespace

void CharaShareStateFreeFall::vf01() {
    CharaStateShareBase::vf01();
    m_fromAir3c = 0;
    int action = (m_chara->m_flags3c8 & LOBBY_CHARA_WALK_ONLY) != 0 ? ACTION_FALL_WALK_ONLY : ACTION_FALL;
    m_unknown40 = 0;
    m_chara->PlayAction(action, 0, 0);
    if (m_chara->m_unk39c == 0) {
        Eva::EmVector direction;
        direction = sub_1404a50a0(m_chara, dat_1414b959c);
        m_chara->sub_14048bf70(direction, 0);
    } else if (m_chara->m_follow608 != nullptr) {
        m_chara->sub_14048bf70(m_chara->m_follow608->sub_1401a69a0(), 0);
    }

    Eva::EmVector accel;
    accel.x = 0.0f;
    accel.y = GetAction()->m_params->m_jumpGravity;
    accel.z = 0.0f;
    accel.w = 1.0f;
    m_chara->SetAccel(accel);
    m_chara->sub_14048c4a0();
    m_held38 = 1;
    m_startY44 = m_chara->GetPosition().y;
    m_heldTime48 = 0.0f;
    m_chara->sub_14048f820(0.0f);
    MarkRideMoving(m_chara);
}

void CharaShareStateFreeFall::vf04(float elapsed) {
    if (GetAction()->m_id == ACTION_FALL || GetAction()->m_id == ACTION_FALL_WALK_ONLY) {
        MoveJump(elapsed, m_time14, m_fromAir3c, m_startY44);
    }
}

__forceinline void CharaShareStateFreeFall::Land(int action) {
    if (m_fromAir3c == 0) {
        m_chara->sub_1404899e0();
    } else if (m_chara->CheckGroundContact() != 0) {
        m_chara->sub_1404899e0();
        m_fromAir3c = 0;
        action = FilterAction(action);
    }
    m_chara->PlayAction(action, 0, 0);
}

int CharaShareStateFreeFall::vf03(float elapsed) {
    int group = GetActionGroupOffset();
    Command* command = m_chara->m_command628;
    if (command != nullptr) {
        m_held38 = command->IsRiseHeld();
    } else {
        m_held38 = 0;
    }
    if (m_held38 != 0) {
        m_heldTime48 = elapsed + m_heldTime48;
    } else {
        m_heldTime48 = 0.0f;
    }
    if (IsJumpMoving() != 0) {
        m_time14 += elapsed;
    }
    MarkRideMoving(m_chara);

    int next = checkInterrupt();
    if (next != 0) {
        return next;
    }
    if (IsActionDone(GetAction(), group + ACTION_LAND)) {
        if (m_chara->m_unk39c == 0 && (m_chara->m_flags3c8 & LOBBY_CHARA_WALK_ONLY) != 0) {
            m_chara->m_flags3c8 |= 0x40000;
        }
        return CheckMovementOrIdle(0, 0);
    }
    if (IsAction(GetAction(), group + ACTION_FALL)) {
        if (CheckJumpLanding(m_fromAir3c, m_startY44) != 0) {
            Land(group + ACTION_LAND);
        }
    } else if (GetAction()->m_id == ACTION_FALL_WALK_ONLY) {
        if (m_chara->CheckGroundContact() != 0) {
            m_chara->sub_1404899e0();
            m_fromAir3c = 0;
            if ((m_chara->m_flags3c8 & LOBBY_CHARA_WALK_ONLY) != 0) {
                if (m_chara->m_unk39c == 0) {
                    m_chara->m_flags3c8 |= 0x40000;
                    return 0;
                }
                return LOBBY_STATE_FW;
            }
        }
    }
    return 0;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
