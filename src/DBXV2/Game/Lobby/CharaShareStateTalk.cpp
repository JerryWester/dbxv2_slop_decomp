#include "XG/Heap.h"
#include "Game/Common/Chara.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Lobby/CharaShareStates.h"
#include "Game/Lobby/CharaStateUtil.h"

namespace XG {
namespace Game {
namespace Lobby {

float WrapAngleRad(float angle);  // 0x140278b00

extern const float dat_1414b967c;  // 30 degrees, in radians
extern const float dat_14158b9a0;  // heights above the ground
extern const float dat_14158b9a4;

namespace {

enum TalkAction {
    ACTION_STAND_AIR = 0,
    ACTION_STAND = 1,
    ACTION_TILT = 0x12
};

const float GROUND_HEIGHT = 0.5f;
const long long GROUND_NO_FLY = 0x10;  // in GetGroundKind

inline float Abs(float value) {
    *reinterpret_cast<unsigned int*>(&value) &= 0x7fffffff;
    return value;
}

}  // namespace

void CharaShareStateTalk::vf01() {
    CharaStateShareBase::vf01();
    m_unknown38 = 0;
    m_action3c = -1;
    if ((m_chara->m_flags3c8 & LOBBY_CHARA_NO_AIR) != 0) {
        m_chara->PlayAction(ACTION_STAND_AIR, 0, 0);
        return;
    }
    int stopped = 0;
    int action = IsAirborne();
    if (m_chara->IsAirborne()) {
        if (m_chara->sub_140488f80(dat_14158b9a0) == 0) {
            stopped = 1;
            m_chara->sub_1404899e0();
            action = ACTION_STAND_AIR;
        }
    } else if (m_chara->sub_140488f80(GROUND_HEIGHT) != 0) {
        m_chara->sub_14048c4a0();
        action = ACTION_STAND;
    }
    if (action != ACTION_STAND && (m_chara->GetGroundKind() & GROUND_NO_FLY) != 0) {
        m_chara->sub_14048c4a0();
        action = ACTION_STAND;
        stopped = 0;
    }
    if (stopped != 0) {
        if (Abs(WrapAngleRad(m_chara->m_angle918)) > dat_1414b967c) {
            action = ACTION_TILT;
            m_action3c = action;
        } else {
            action = ACTION_STAND_AIR;
        }
    } else if (action == ACTION_STAND) {
        WrapAngleRad(m_chara->m_angle91c);  // the result is not used
        action = ACTION_STAND;
    }
    m_chara->PlayAction(action, 0, 0);
    m_unknown28->vf02(0.0f);
    m_unknown28->vf05(1.0f / Common::GetRenderFrameRate());
}

int CharaShareStateTalk::vf03(float elapsed) {
    int next = CheckMovementTransition(0, 0);
    if (next != 0) {
        return next;
    }
    int action = m_action3c;
    if (action >= 0 && IsActionDone(GetAction(), action)) {
        m_chara->PlayAction(IsAirborne(), 0, 0);
        m_action3c = -1;
    }
    if ((m_chara->m_flags3c8 & LOBBY_CHARA_NO_AIR) != 0) {
        if (m_chara->IsAirborne()) {
            m_chara->sub_1404899e0();
            m_chara->PlayAction(ACTION_STAND_AIR, 0, 0);
        }
    } else if ((m_chara->GetGroundKind() & GROUND_NO_FLY) != 0) {
        if (!m_chara->IsAirborne()) {
            m_chara->sub_14048c4a0();
            m_chara->PlayAction(ACTION_STAND, 0, 0);
        }
    } else if (m_chara->IsAirborne()) {
        if (m_chara->sub_140488f80(dat_14158b9a4) == 0) {
            m_chara->sub_1404899e0();
            if (Abs(WrapAngleRad(m_chara->m_angle918)) > dat_1414b967c) {
                m_chara->PlayAction(ACTION_TILT, 0, 0);
            } else {
                m_chara->PlayAction(ACTION_STAND_AIR, 0, 0);
            }
        }
    } else if (m_chara->sub_140488f80(GROUND_HEIGHT) != 0) {
        m_chara->sub_14048c4a0();
        m_chara->PlayAction(ACTION_STAND, 0, 0);
    }
    return LOBBY_STATE_NONE;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
