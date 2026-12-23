#include "XG/Heap.h"
#include "Game/Lobby/CharaShareStates.h"
#include "Game/Lobby/CharaStateUtil.h"
#include "Game/Lobby/Command.h"

namespace XG {
namespace Game {
namespace Lobby {

extern const float dat_14109d9b4;  // 0.2 seconds
extern float dat_1414b95bc;        // 0.8660254, cosine of 30 degrees

namespace {

// Added to the offset of the action group.
enum JumpAction {
    ACTION_JUMP_START = 0xf,
    ACTION_JUMP_UP = 0x10,
    ACTION_JUMP_DOWN = 0x11,
    ACTION_JUMP_LAND = 0x12
};

const float LAND_HEIGHT = 0.5f;

}  // namespace

void CharaShareStateJump::vf01() {
    CharaStateShareBase::vf01();
    m_fromAir3c = 0;
    m_unknown40 = 0;
    int action = ACTION_JUMP_START;
    if (GetAction()->sub_140491630(action) == 0) {
        m_chara->sub_14048c4a0();
        action = ACTION_JUMP_UP;
    }
    m_chara->PlayAction(action, 0, 0);
    if (m_chara->m_unk39c == 0) {
        Eva::EmVector direction;
        direction = sub_1404a50a0(m_chara, dat_1414b95bc);
        m_chara->sub_14048bf70(direction, 0);
    } else if (m_chara->m_follow608 != nullptr) {
        m_chara->sub_14048bf70(m_chara->m_follow608->sub_1401a69a0(), 0);
    }

    Eva::EmVector velocity;
    velocity.x = 0.0f;
    velocity.y = GetAction()->m_params->m_jumpSpeed;
    velocity.z = 0.0f;
    velocity.w = 1.0f;
    Eva::EmVector accel;
    accel.x = 0.0f;
    accel.y = GetAction()->m_params->m_jumpGravity;
    accel.z = 0.0f;
    accel.w = 1.0f;
    m_chara->SetVelocity(velocity);
    m_chara->SetAccel(accel);
    m_held38 = 1;
    m_startY44 = m_chara->GetPosition().y;
    m_heldTime48 = 0.0f;
    m_chara->sub_14048f820(0.0f);
}

void CharaShareStateJump::vf04(float elapsed) {
    if (GetAction()->m_id == ACTION_JUMP_UP || GetAction()->m_id == ACTION_JUMP_DOWN) {
        MoveJump(elapsed, m_time14, m_fromAir3c, m_startY44);
    }
}

__forceinline void CharaShareStateJump::Land(int action) {
    if (m_fromAir3c == 0) {
        m_chara->sub_1404899e0();
    } else if (m_chara->CheckGroundContact() != 0) {
        m_chara->sub_1404899e0();
        m_fromAir3c = 0;
        action = FilterAction(action);
    }
    m_chara->PlayAction(action, 0, 0);
}

int CharaShareStateJump::vf03(float elapsed) {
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
    if (CanFall() != 0) {
        return LOBBY_STATE_FALL;
    }
    if ((m_chara->m_flags3c8 & LOBBY_CHARA_NO_AIR) == 0) {
        float holdTime = m_chara->m_action630.m_riseHoldTime94;
        if (!(holdTime > 0.0f)) {
            holdTime = dat_14109d9b4;
        }
        if (holdTime < m_heldTime48) {
            return LOBBY_STATE_RISE;
        }
    }

    if (IsActionDone(GetAction(), group + ACTION_JUMP_LAND)) {
        return CheckMovementOrIdle(0, 0);
    }
    if (IsActionDone(GetAction(), group + ACTION_JUMP_START)) {
        m_chara->sub_14048c4a0();
        m_chara->PlayAction(group + ACTION_JUMP_UP, 0, 0);
        return 0;
    }
    if (IsActionDone(GetAction(), group + ACTION_JUMP_LAND)) {
        Land(group + ACTION_JUMP_LAND);
        return 0;
    }
    if (IsAction(GetAction(), group + ACTION_JUMP_LAND)) {
        next = CheckMovementTransition(0, 0);
        if (next != 0) {
            return next;
        }
        if ((m_chara->m_flags3c8 & LOBBY_CHARA_NO_AIR) != 0 && m_chara->sub_140488f80(LAND_HEIGHT) != 0) {
            m_chara->sub_14048c4a0();
            m_chara->PlayAction(group + ACTION_JUMP_DOWN, 0, 0);
        }
    } else if (IsAction(GetAction(), group + ACTION_JUMP_DOWN)) {
        if (CheckJumpLanding(m_fromAir3c, m_startY44) != 0) {
            Land(group + ACTION_JUMP_LAND);
        }
    } else if (m_chara->IsAirborne()) {
        if (IsActionDone(GetAction(), group + ACTION_JUMP_UP) || m_chara->GetVelocity().y < 0.0f) {
            m_chara->PlayAction(group + ACTION_JUMP_DOWN, 0, 0);
        }
    }
    return 0;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
