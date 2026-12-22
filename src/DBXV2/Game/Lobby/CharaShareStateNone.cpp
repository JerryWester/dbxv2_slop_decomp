#include "XG/Heap.h"
#include "Game/Common/Chara.h"
#include "Game/Lobby/CControlAdaptor.h"
#include "Game/Lobby/CharaShareStates.h"
#include "Game/Lobby/CharaStateUtil.h"

namespace XG {
namespace Game {
namespace Lobby {

extern int dat_1414b95c0;  // the waiting motion chosen last, by any character

namespace {

enum NoneAction {
    ACTION_BOOST_DASH_END = 0xc,
    ACTION_JUMP_DOWN = 0x11,
    ACTION_LEAVE = 0x13,
    ACTION_ARRIVE = 0x14,
    ACTION_JUMP_DOWN_WALK_ONLY = 0x19,
    ACTION_LEAVE_WALK_ONLY = 0x1a,
    ACTION_ARRIVE_WALK_ONLY = 0x1b,
    ACTION_LEAVE_RIDE = 0x28,
    ACTION_ARRIVE_RIDE = 0x29,
    ACTION_LEAVE_RIDE3 = 0x31,
    ACTION_ARRIVE_RIDE3 = 0x32,
    // Waiting: a start, two motions and an end, on the ground and in the air.
    ACTION_WAIT_START = 0x5a,
    ACTION_WAIT_MOTION = 0x5b,
    ACTION_WAIT_END = 0x5d,
    ACTION_AIR_WAIT_START = 0x5e,
    ACTION_AIR_WAIT_MOTION = 0x5f,
    ACTION_AIR_WAIT_END = 0x61
};

const float MAX_ACTION_TIME = 3.0f;
const int WAIT_MOTION_COUNT = 2;
const long long GROUND_NO_LANDING = 0x10;  // in GetGroundKind; the state teleports the character back

}  // namespace

CharaShareStateNone::CharaShareStateNone(ILobbyChara* chara)
    : CharaStateShareBase(chara, LOBBY_STATE_NONE, -1),
      m_previousAction38(-1),
      m_loopAction3c(-1),
      m_endAction40(-1),
      m_startY44(0.0f),
      m_func(std::bind(&CharaShareStateNone::UpdateStand, this, std::placeholders::_1)) {
}

void CharaShareStateNone::vf01() {
    CharaStateShareBase::vf01();
    int falling = 0;
    m_previousAction38 = m_chara->m_action630.m_id;
    m_startY44 = m_chara->GetPosition().y;
    if ((m_chara->m_flags3c8 & LOBBY_CHARA_NO_AIR) != 0 && m_chara->IsAirborne()) {
        falling = 1;
    }
    if (m_chara->m_unk39c == 0) {
        if (falling != 0) {
            m_chara->PlayAction((m_chara->m_flags3c8 & LOBBY_CHARA_WALK_ONLY) != 0 ? ACTION_JUMP_DOWN_WALK_ONLY : ACTION_JUMP_DOWN, 1, 0);
        } else if (sub_1404a5a80(m_previousAction38) != 0) {
            if (GetAction()->sub_140491630(m_previousAction38 + 1) != 0) {
                m_chara->PlayAction(m_previousAction38 + 1, 1, 0);
            } else {
                m_chara->sub_1404871e0(1);
            }
        } else if (m_previousAction38 == 0xa || m_previousAction38 == 0xb) {
            m_chara->PlayAction(ACTION_BOOST_DASH_END, 1, 0);
        } else if (CControlAdaptor::GetInstance()->sub_1403b1270() != 0) {
            if (m_chara->IsAirborne()) {
                m_chara->PlayAction(ACTION_AIR_WAIT_START, 1, 0);
            } else {
                m_chara->PlayAction(ACTION_WAIT_START, 1, 0);
            }
        } else {
            m_chara->sub_1404871e0(1);
        }
    }
    m_chara->m_flags3b4 &= ~LOBBY_CHARA_OWN_VELOCITY;
    if (falling != 0) {
        {
            Eva::EmVector velocity = m_chara->m_velocity810;
            velocity.x = 0.0f;
            velocity.z = 0.0f;
            m_chara->SetVelocity(velocity);
        }
        {
            Eva::EmVector accel;
            accel.x = 0.0f;
            accel.y = GetAction()->m_params->m_jumpGravity;
            accel.z = 0.0f;
            accel.w = 1.0f;
            m_chara->SetAccel(accel);
        }
    } else {
        Eva::EmVector velocity = Eva::EmMathConst::vZero;
        m_chara->SetVelocity(velocity);
        Eva::EmVector accel = Eva::EmMathConst::vZero;
        m_chara->SetAccel(accel);
    }
    if (falling != 0) {
        m_func = std::bind(&CharaShareStateNone::UpdateJump, this, std::placeholders::_1);
    } else {
        m_func = std::bind(&CharaShareStateNone::UpdateStand, this, std::placeholders::_1);
    }
}

void CharaShareStateNone::vf04(float elapsed) {
    if ((m_chara->m_flags3c8 & LOBBY_CHARA_NO_AIR) != 0) {
        if (GetAction()->m_id == ACTION_JUMP_DOWN || GetAction()->m_id == ACTION_JUMP_DOWN_WALK_ONLY) {
            MoveJump(elapsed, m_time14, 0, m_startY44);
        }
    }
}

int CharaShareStateNone::vf03(float elapsed) {
    if (m_chara->m_unk39c == 0 && m_func) {
        return m_func(elapsed);
    }
    return 0;
}

int CharaShareStateNone::UpdateJump(float elapsed) {
    m_time14 += elapsed;
    if ((m_chara->m_flags3c8 & LOBBY_CHARA_NO_AIR) != 0 && m_chara->IsAirborne()) {
        if (CheckJumpLanding(0, m_startY44) != 0 &&
            ((m_chara->GetGroundKind() & GROUND_NO_LANDING) == 0 || m_chara->GetGroundKind() == GROUND_NO_LANDING) &&
            (GetAction()->m_id == ACTION_JUMP_DOWN || GetAction()->m_id == ACTION_JUMP_DOWN_WALK_ONLY)) {
            m_chara->sub_1404899e0();
            m_chara->sub_1404871e0(1);
            m_chara->m_flags3b4 &= ~LOBBY_CHARA_OWN_VELOCITY;
            m_chara->SetVelocity(Eva::EmMathConst::vZero);
            m_chara->SetAccel(Eva::EmMathConst::vZero);
            if (m_chara->GetGroundKind() == GROUND_NO_LANDING) {
                m_time14 = 0.0f;
                int action = SelectTeleportAction(m_chara, ACTION_LEAVE, ACTION_LEAVE_WALK_ONLY, ACTION_LEAVE_RIDE, ACTION_LEAVE_RIDE3);
                m_chara->PlayAction(action, 1, 0);
                m_func = std::bind(&CharaShareStateNone::UpdateLeave, this, std::placeholders::_1);
            } else {
                m_func = std::bind(&CharaShareStateNone::UpdateStand, this, std::placeholders::_1);
            }
        }
    } else {
        m_func = std::bind(&CharaShareStateNone::UpdateStand, this, std::placeholders::_1);
    }
    return 0;
}

int CharaShareStateNone::UpdateArrive(float elapsed) {
    m_time14 += elapsed;
    if ((m_chara->m_flags3c8 & LOBBY_CHARA_NO_AIR) != 0 && m_chara->IsAirborne()) {
        if (m_chara->m_unk5a8 != nullptr) {
            m_chara->m_unk5a8->vf51(0, 0.0f);
        }
        if (GetAction()->sub_140491590() != 0 || m_time14 >= MAX_ACTION_TIME) {
            m_time14 = 0.0f;
            m_chara->m_flags3c8 &= ~LOBBY_CHARA_TELEPORT;
            m_func = std::bind(&CharaShareStateNone::UpdateStand, this, std::placeholders::_1);
        }
    } else {
        m_func = std::bind(&CharaShareStateNone::UpdateStand, this, std::placeholders::_1);
    }
    return 0;
}

int CharaShareStateNone::UpdateLeave(float elapsed) {
    m_time14 += elapsed;
    if ((m_chara->m_flags3c8 & LOBBY_CHARA_NO_AIR) != 0 && m_chara->IsAirborne()) {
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
            int action = SelectTeleportAction(m_chara, ACTION_ARRIVE, ACTION_ARRIVE_WALK_ONLY, ACTION_ARRIVE_RIDE, ACTION_ARRIVE_RIDE3);
            m_chara->PlayAction(action, 1, 0);
            m_chara->m_flags3c8 |= LOBBY_CHARA_TELEPORT;
            m_time14 = 0.0f;
            m_func = std::bind(&CharaShareStateNone::UpdateArrive, this, std::placeholders::_1);
        }
    } else {
        m_func = std::bind(&CharaShareStateNone::UpdateStand, this, std::placeholders::_1);
    }
    return 0;
}

int CharaShareStateNone::UpdateStand(float elapsed) {
    if (CControlAdaptor::GetInstance()->sub_1403b1270() != 0) {
        if (GetAction()->m_id == ACTION_AIR_WAIT_START || GetAction()->m_id == ACTION_WAIT_START) {
            if (GetAction()->sub_140491590() != 0) {
                std::vector<int> motions;
                for (int i = 0; i < WAIT_MOTION_COUNT; i++) {
                    if (i != dat_1414b95c0) {
                        motions.push_back(i);
                    }
                }
                int motion = 0;
                if (motions.size() > 0) {
                    int index = m_chara->m_random3e0.GetInt() % motions.size();
                    motion = motions[index];
                }
                dat_1414b95c0 = motion;
                m_loopAction3c = motion * 2 + 0x3c;
                m_endAction40 = motion * 2 + 0x3d;
                if (m_chara->IsAirborne()) {
                    m_chara->PlayAction(motion + ACTION_AIR_WAIT_MOTION, 1, 0);
                } else {
                    m_chara->PlayAction(motion + ACTION_WAIT_MOTION, 1, 0);
                }
            }
        } else if (m_chara->m_action630.m_id < ACTION_WAIT_START || m_chara->m_action630.m_id > ACTION_AIR_WAIT_END) {
            if (m_chara->IsAirborne()) {
                m_chara->PlayAction(ACTION_AIR_WAIT_START, 1, 0);
            } else {
                m_chara->PlayAction(ACTION_WAIT_START, 1, 0);
            }
        }
    } else {
        int id = m_chara->m_action630.m_id;
        if (id >= ACTION_WAIT_START && id < ACTION_WAIT_END) {
            m_chara->PlayAction(ACTION_WAIT_END, 1, 0);
        } else if (id >= ACTION_AIR_WAIT_START && id < ACTION_AIR_WAIT_END) {
            m_chara->PlayAction(ACTION_AIR_WAIT_END, 1, 0);
        } else if (id != ACTION_WAIT_END && id != ACTION_AIR_WAIT_END) {
            if (m_chara->sub_140488f70() == 0 && GetAction()->sub_140491590() != 0) {
                m_chara->sub_1404871e0(1);
            }
        } else if ((GetAction()->m_id == ACTION_AIR_WAIT_END || GetAction()->m_id == ACTION_WAIT_END) && GetAction()->sub_140491590() != 0) {
            m_chara->sub_1404871e0(1);
        }
    }
    return 0;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
