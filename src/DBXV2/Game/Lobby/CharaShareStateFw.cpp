#include "XG/Heap.h"
#include "Game/Common/Chara.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Lobby/CharaShareStates.h"
#include "Game/Lobby/CharaStateUtil.h"

namespace XG {
namespace Game {
namespace Lobby {

float WrapAngleRad(float angle);  // 0x140278b00

extern int dat_1414b95a0;         // -1 at start, the idle motion that was played last
extern const float dat_1414b95a4;  // 30 degrees; a steeper character plays the landing action
extern const float dat_14158b904;
extern const float dat_14158b908;

namespace {

enum IdleAction {
    ACTION_STAND = 0,
    ACTION_STAND_AIR = 1,
    ACTION_WALK_AIR = 4,
    ACTION_WALK_AIR_STOP = 5,
    ACTION_RUN_AIR = 8,
    ACTION_RUN_AIR_STOP = 9,
    ACTION_LAND = 0x12,
    ACTION_WALK_ONLY = 0x16,
    ACTION_IDLE_FIRST = 0x3c,      // two for each idle motion
    ACTION_IDLE_AIR = 0x50
};

const int IDLE_MOTION_COUNT = 6;
const float IDLE_WAIT = 3.0f;      // seconds before an idle motion
const float GROUND_HEIGHT = 0.5f;
const long long GROUND_NO_LANDING = 0x10;  // in GetGroundKind; the character takes off again there

inline float Abs(float value) {
    *reinterpret_cast<unsigned int*>(&value) &= 0x7fffffff;
    return value;
}

inline int IsTilted(ILobbyChara* chara) {
    return Abs(WrapAngleRad(chara->m_angle918)) > dat_1414b95a4;
}

}  // namespace

void CharaShareStateFw::vf01() {
    CharaStateShareBase::vf01();
    m_unknown38 = 0;
    m_action3c = -1;
    m_chara->sub_14048f820(0.0f);
    if ((m_chara->m_flags3c8 & (LOBBY_CHARA_NO_AIR | LOBBY_CHARA_WALK_ONLY)) == 0) {
        int landed = 0;
        int action = IsAirborne();
        if (m_chara->IsAirborne()) {
            if (m_chara->sub_140488f80(dat_14158b904) == 0) {
                landed = 1;
                m_chara->sub_1404899e0();
                action = ACTION_STAND;
            }
        } else if (m_chara->sub_140488f80(GROUND_HEIGHT) != 0) {
            m_chara->sub_14048c4a0();
            action = ACTION_STAND_AIR;
        }
        if (action != ACTION_STAND_AIR && (m_chara->GetGroundKind() & GROUND_NO_LANDING) != 0) {
            m_chara->sub_14048c4a0();
            action = ACTION_STAND_AIR;
            landed = 0;
        }
        if (landed != 0) {
            if (Abs(WrapAngleRad(m_chara->m_angle918)) > dat_1414b95a4) {
                action = ACTION_LAND;
                m_action3c = action;
            } else {
                action = ACTION_STAND;
            }
        } else if (action == ACTION_STAND_AIR) {
            WrapAngleRad(m_chara->m_angle91c);  // the result is not used
            action = ACTION_STAND_AIR;
            switch (m_chara->m_action630.m_id) {
            case ACTION_WALK_AIR:
                action = ACTION_WALK_AIR_STOP;
                break;
            case ACTION_RUN_AIR:
                action = ACTION_RUN_AIR_STOP;
                break;
            }
        }
        if (action == ACTION_RUN_AIR_STOP) {
            m_chara->PlayAction(ACTION_RUN_AIR_STOP, 0, 1);
        } else {
            m_chara->PlayAction(action, 0, 0);
        }
        m_unknown28->vf02(0.0f);
        m_unknown28->vf05(1.0f / Common::GetRenderFrameRate());
        m_time40 = 0.0f;
        m_update = std::bind(&CharaShareStateFw::UpdateIdle, this, std::placeholders::_1);
    } else {
        m_chara->PlayAction((m_chara->m_flags3c8 & LOBBY_CHARA_WALK_ONLY) != 0 ? ACTION_WALK_ONLY : ACTION_STAND, 0, 0);
        m_unknown28->vf02(0.0f);
        m_unknown28->vf05(1.0f / Common::GetRenderFrameRate());
        m_time40 = 0.0f;
        m_update = std::bind(&CharaShareStateFw::UpdateIdle, this, std::placeholders::_1);
    }
}

int CharaShareStateFw::vf03(float elapsed) {
    if ((m_chara->m_flags3c8 & LOBBY_CHARA_NO_AIR) != 0 &&
        (m_chara->IsAirborne() || m_chara->sub_140488f80(GROUND_HEIGHT) != 0)) {
        return LOBBY_STATE_FREE_FALL;
    }
    if (m_chara->m_unk39c == 0 && (m_chara->m_flags3c8 & LOBBY_CHARA_WALK_ONLY) != 0) {
        if (CanJumpPressed() != 0 || CanJumpHeld() != 0) {
            m_chara->m_flags3c8 |= 0x40000;
        }
        if ((m_chara->m_flags3c8 & 0x800000) != 0) {
            m_chara->m_flags3c8 |= 0x40000;
            m_chara->m_flags3c8 &= ~0x800000;
        }
    }
    int next = CheckMovementTransition(0, 0);
    if (next != 0) {
        return next;
    }
    if (m_update) {
        m_update(elapsed);
    }
    int action = m_action3c;
    if (action >= 0 && IsActionDone(GetAction(), action)) {
        m_chara->PlayAction(IsAirborne(), 0, 0);
        m_action3c = -1;
    }
    return 0;
}

void CharaShareStateFw::PlayStandAction() {
    if ((m_chara->m_flags3c8 & LOBBY_CHARA_NO_AIR) != 0) {
        if (m_chara->IsAirborne()) {
            m_chara->sub_1404899e0();
            m_chara->PlayAction(ACTION_STAND, 0, 0);
        }
    } else if ((m_chara->GetGroundKind() & GROUND_NO_LANDING) != 0) {
        if (!m_chara->IsAirborne()) {
            m_chara->sub_14048c4a0();
            m_chara->PlayAction(ACTION_STAND_AIR, 0, 0);
        }
    } else if (m_chara->IsAirborne()) {
        if (m_chara->sub_140488f80(dat_14158b908) == 0) {
            m_chara->sub_1404899e0();
            if (Abs(WrapAngleRad(m_chara->m_angle918)) > dat_1414b95a4) {
                m_chara->PlayAction(ACTION_LAND, 0, 0);
            } else {
                m_chara->PlayAction(ACTION_STAND, 0, 0);
            }
        }
    } else if (m_chara->sub_140488f80(GROUND_HEIGHT) != 0) {
        m_chara->sub_14048c4a0();
        m_chara->PlayAction(ACTION_STAND_AIR, 0, 0);
    }
}

void CharaShareStateFw::UpdateIdle(float elapsed) {
    if ((m_chara->m_flags3c8 & LOBBY_CHARA_WALK_ONLY) != 0) {
        m_time40 = 0.0f;
        return;
    }
    int action = GetAction()->m_id;
    if ((action == ACTION_WALK_AIR_STOP || action == ACTION_RUN_AIR_STOP) && GetAction()->sub_140491590() != 0) {
        m_chara->PlayAction(ACTION_STAND_AIR, 0, 0);
    }
    if (m_chara->m_unk39c == 0) {
        m_time40 += elapsed;
        if (m_time40 >= IDLE_WAIT) {
            m_idleMotions50.clear();
            if (!m_chara->IsAirborne()) {
                for (int i = 0; i < IDLE_MOTION_COUNT; ++i) {
                    if (i != dat_1414b95a0) {
                        m_idleMotions50.push_back(i);
                    }
                }
                unsigned long long count = m_idleMotions50.size();
                int motion = m_idleMotions50[static_cast<int>(m_chara->m_random3e0.GetInt() % count)];
                dat_1414b95a0 = motion;
                m_idleAction44 = motion * 2 + ACTION_IDLE_FIRST;
                m_idleAction48 = motion * 2 + ACTION_IDLE_FIRST + 1;
            } else {
                m_idleAction44 = ACTION_IDLE_AIR;
                m_idleAction48 = ACTION_IDLE_AIR + 1;
            }
            m_chara->PlayAction(m_idleAction44, 0, 0);
            m_time40 = 0.0f;
            m_update = std::bind(&CharaShareStateFw::UpdateIdleMotion, this, std::placeholders::_1);
        }
    }
    PlayStandAction();
}

void CharaShareStateFw::UpdateIdleMotion(float) {
    if (m_chara->m_unk39c != 0) {
        m_update = std::bind(&CharaShareStateFw::UpdateIdle, this, std::placeholders::_1);
        m_time40 = 0.0f;
    }
    if (IsActionDone(GetAction(), m_idleAction48)) {
        m_chara->sub_1404871e0(0);
        m_update = std::bind(&CharaShareStateFw::UpdateIdle, this, std::placeholders::_1);
    } else if (IsActionDone(GetAction(), m_idleAction44)) {
        if (GetAction()->sub_140491630(m_idleAction48) != 0) {
            m_chara->PlayAction(m_idleAction48, 0, 0);
        } else {
            m_chara->sub_1404871e0(0);
            m_update = std::bind(&CharaShareStateFw::UpdateIdle, this, std::placeholders::_1);
        }
    }
    PlayStandAction();
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
