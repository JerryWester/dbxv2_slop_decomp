#include "XG/Heap.h"
#include "Game/Common/Chara.h"
#include "Game/Lobby/CharaShareStates.h"
#include "Game/Lobby/CharaStateUtil.h"
#include "Game/Lobby/Command.h"

namespace XG {
namespace Game {
namespace Lobby {

extern const float dat_14109dbbc;  // 0.2
extern const float dat_14109f2a0;  // 0.55, stick tilt that keeps the character running

namespace {

enum RunAction {
    ACTION_RUN_AIR_TURN = 7,
    ACTION_RUN_AIR = 8
};

const int CUE_RUN_LOOP = 0x59;
const int CUE_RUN_START = 0x5a;
const int CUE_RUN_END = 0x5b;
const float GROUND_MARGIN = 0.01f;
const float MIN_ACTION_TIME = 4.0f / 30.0f;
const float LEAVE_GROUND_TIME = 0.5f;
const float LAND_HEIGHT = 0.7f;
const long long GROUND_NO_LANDING = 0x10;  // in GetGroundKind; the character takes off again there
const unsigned int FLAG_KEEP_RUNNING = 0x1000000;  // in m_flags3c8

inline int IsAirAction(int action) {
    return action >= ACTION_RUN_AIR_TURN && action <= ACTION_RUN_AIR;
}

}  // namespace

inline void CharaShareStateRun::StopLoopSound() {
    if (m_chara->m_unk5c0 != nullptr) {
        m_chara->m_unk5c0->sub_1404a1d70(0, CUE_RUN_LOOP, 0);
    }
}

void CharaShareStateRun::vf02() {
    if (m_toWalk68 != 0) {
        m_toWalk68 = 0;
    } else {
        StopLoopSound();
        if (m_chara->m_unk5c0 != nullptr) {
            m_chara->m_unk5c0->sub_1404a1870(0, CUE_RUN_END, 0);
        }
        m_toWalk68 = 0;
    }
}

float CharaShareStateRun::vf05() {
    if (m_chara->IsAirborne()) {
        return 0.125f;
    }
    return 0.25f;
}

float CharaShareStateRun::vf06() {
    if (m_chara->IsAirborne()) {
        return 0.17453292f;
    }
    return 0.436332315f;
}

void CharaShareStateRun::vf01() {
    CharaStateShareBase::vf01();
    m_moving38 = 0;
    m_rising3c = 0;
    m_falling40 = 0;
    m_unknown44 = 0;
    m_unknown48 = 0;
    m_unknown4c = 0;
    m_unknown50 = 0;
    m_time54 = 0.0f;
    m_previousAction58 = m_chara->m_action630.m_id;
    m_unknown60 = nullptr;

    if (m_chara->IsAirborne() && m_chara->GetPosition().y <= dat_14109dbbc + GROUND_MARGIN) {
        m_chara->sub_1404899e0();
    }
    int previous = m_chara->m_unk724;
    if (previous == LOBBY_STATE_RISE) {
        m_rising3c = 1;
    } else if (previous == LOBBY_STATE_FALL) {
        m_falling40 = 1;
    }
    UpdateVerticalInput();
    UpdateAction(1);
    if (m_rising3c != 0 || m_falling40 != 0) {
        StartMotionBlend(m_unknown28);
    }
    UpdateVerticalMove();
    m_time54 = 0.0f;
    if (m_chara->IsAirborne()) {
        MarkRideMoving(m_chara);
    }
    m_toWalk68 = 0;
}

void CharaShareStateRun::StopSound() { StopLoopSound(); }

inline void CharaShareStateRun::PlayLoopSound() {
    if (m_chara->m_unk5c0 != nullptr) {
        m_chara->m_unk5c0->sub_1404a1870(0, CUE_RUN_LOOP, 2);
    }
}

inline int CharaShareStateRun::IsLoopSoundPlaying() {
    if (m_chara->m_unk5c0 != nullptr && m_chara->m_unk5c0->sub_1404a1810(0, CUE_RUN_LOOP) != 0) {
        return 1;
    }
    return 0;
}

inline void CharaShareStateRun::UpdateSound(int action) {
    LobbyCharaSound* sound = m_chara->m_unk5c0;
    if (sound == nullptr) {
        return;
    }
    if (action != m_previousAction58) {
        if (!IsAirAction(m_previousAction58) && IsAirAction(action)) {
            if (sound->sub_1404a1810(0, CUE_RUN_LOOP) == 0) {
                PlayLoopSound();
                sound->sub_1404a1870(0, CUE_RUN_START, 0);
            }
        }
        if (IsAirAction(m_previousAction58) && !IsAirAction(action)) {
            StopLoopSound();
            sound->sub_1404a1870(0, CUE_RUN_END, 0);
        }
    } else if (IsAirAction(action)) {
        if (sound->sub_1404a1810(0, CUE_RUN_LOOP) == 0) {
            PlayLoopSound();
        }
    }
    m_previousAction58 = action;
}

int CharaShareStateRun::vf03(float elapsed) {
    Command* command = m_chara->m_command628;
    if (command == nullptr) {
        return 0;
    }
    float tilt = command->GetStickTilt();
    m_chara->sub_140489100();
    m_time14 += elapsed;
    m_time54 += elapsed;
    UpdateSound(m_chara->m_action630.m_id);
    UpdateVerticalInput();
    if ((m_chara->m_flags3c8 & (LOBBY_CHARA_NO_AIR | LOBBY_CHARA_WALK_ONLY)) != 0 && m_chara->IsAirborne()) {
        return LOBBY_STATE_FREE_FALL;
    }
    if (m_chara->IsAirborne()) {
        MarkRideMoving(m_chara);
    }
    int next = CheckMovementTransition(0, 0);
    if (next != 0) {
        switch (next) {
        case LOBBY_STATE_RISE:
            if (tilt > 0.0f) {
                m_rising3c = 1;
                next = 0;
            }
            break;
        case LOBBY_STATE_FALL:
            if (tilt > 0.0f) {
                m_falling40 = 1;
                next = 0;
            }
            break;
        default:
            if (next == LOBBY_STATE_WALK) {
                m_toWalk68 = 1;
            }
            break;
        }
        if (next != 0) {
            return next;
        }
    } else if (m_chara->sub_140489080() != 0 || m_chara->m_follow608 != nullptr) {
        if (IsStickTilted(dat_14109f2a0) == 0) {
            if (m_rising3c != 0) {
                return LOBBY_STATE_RISE;
            }
            if (m_falling40 != 0) {
                return LOBBY_STATE_FALL;
            }
            if ((m_chara->m_flags3c8 & FLAG_KEEP_RUNNING) == 0) {
                return LOBBY_STATE_FW;
            }
        }
    }
    if (m_falling40 != 0) {
        m_rising3c = 0;
    }
    if (m_chara->CheckGroundContact() != 0) {
        m_falling40 = 0;
    }
    m_unknown28->vf83(tilt);
    if (UpdateAction(0) != 0) {
        StartMotionBlend(m_unknown28);
    }
    UpdateVerticalMove();
    return 0;
}

// The bit of the ground kind stays in a 64-bit value.
inline long long CharaShareStateRun::IsFlightWanted() {
    if (m_rising3c != 0 || m_falling40 != 0) {
        return 1;
    }
    return m_chara->GetGroundKind() & GROUND_NO_LANDING;
}

// Not exact: rax and rcx are exchanged around the last call, and retail loads
// m_chara before it tests the ground kind.
int CharaShareStateRun::UpdateAction(int entering) {
    if (entering == 0 && m_time14 < MIN_ACTION_TIME) {
        return 0;
    }
    if (m_chara->IsNearGround(-1.0f) != 0) {
        m_chara->sub_1404899e0();
    }
    if (m_chara->IsAirborne()) {
        if (m_time54 >= LEAVE_GROUND_TIME) {
            m_moving38 = 1;
            m_time54 = 0.0f;
        }
    } else {
        m_moving38 = 1;
        m_time54 = 0.0f;
    }
    if (m_moving38 == 0) {
        m_chara->sub_140489100();
        if (m_chara->m_follow608 != nullptr) {
            m_chara->m_follow608->sub_1401a69a0();  // the result is not used
        } else if (m_chara->m_unk39c == 0) {
            sub_1404a4d70(m_chara);
        }
        int action = ACTION_RUN_AIR;
        m_chara->sub_14048c4a0();
        if (GetAction()->m_id == action) {
            return 0;
        }
        int previous = m_chara->m_action630.m_id;
        if (previous == ACTION_RUN_AIR_TURN && GetAction()->sub_140491590() == 0) {
            return 0;
        }
        if (CanTurnVf10() != 0) {
            action = ACTION_RUN_AIR_TURN;
        }
        m_time14 = 0.0f;
        m_chara->PlayAction(action, 0, IsLoopSoundPlaying());
        if (entering == 0 && previous == ACTION_RUN_AIR) {
            GetAction()->sub_1404914e0();
            Common::CharaAnimation* motion = m_unknown28->vf104(-1);
            if (motion != nullptr) {
                motion->m_blend7c = Clamp01(motion->m_play.blend - motion->m_play.blend_rate);
            }
            m_unknown28->vf02(0.0f);
        } else {
            int arg = m_chara->m_unk3d4;
            GetAction()->sub_1404916b0(arg);
        }
    } else {
        if (((m_chara->m_flags3c8 & LOBBY_CHARA_NO_AIR) == 0 && IsFlightWanted() != 0) ||
            (!m_chara->IsAirborne() && m_chara->sub_140488f80(LAND_HEIGHT) != 0)) {
            m_chara->sub_14048c4a0();
        }
        int action = GetActionVf09();
        if (action == GetAction()->m_id) {
            return 0;
        }
        m_time14 = 0.0f;
        if (m_chara->sub_140489080() == 0 && m_chara->m_follow608 == nullptr) {
            return 0;
        }
        if (action == ACTION_RUN_AIR) {
            if (m_chara->m_action630.m_id == ACTION_RUN_AIR_TURN && GetAction()->sub_140491590() == 0) {
                return 0;
            }
            if (CanTurnVf10() != 0) {
                action = ACTION_RUN_AIR_TURN;
            }
        }
        m_chara->PlayAction(action, 0, IsLoopSoundPlaying());
        if (m_chara->m_unk39c == 0) {
            Eva::EmVector direction;
            direction = sub_1404a4d70(m_chara);
            m_chara->sub_14048bf70(direction, 0);
        } else {
            m_chara->sub_14048bf70(m_chara->m_follow608->sub_1401a69a0(), 0);
        }
        int arg = m_chara->m_unk3d4;
        GetAction()->sub_1404916b0(arg);
    }
    return 1;
}

void CharaShareStateRun::UpdateVerticalInput() {
    Command* command = m_chara->m_command628;
    if (command == nullptr) {
        return;
    }
    if (m_chara->sub_140489080() != 0 || m_chara->m_follow608 != nullptr) {
        if (command->IsRiseHeld() == 0) {
            m_rising3c = 0;
            if (command->IsFallHeld() == 0) {
                m_falling40 = 0;
            }
        }
    }
    if (m_falling40 != 0 && m_chara->IsNearGround(-1.0f) != 0) {
        m_falling40 = 0;
    }
}

void CharaShareStateRun::UpdateVerticalMove() {
    if (m_rising3c == 0 && m_falling40 == 0) {
        m_chara->m_flags3b4 &= ~LOBBY_CHARA_OWN_VELOCITY;
        m_chara->SetVelocity(Eva::EmMathConst::vZero);
    } else {
        m_chara->m_flags3b4 |= LOBBY_CHARA_OWN_VELOCITY;
        m_chara->SetVelocity(m_rising3c != 0 ? Eva::EmVector(0.0f, 0.125f, 0.0f, 0.0f)
                                             : Eva::EmVector(-0.0f, -0.125f, -0.0f, -0.0f));
    }
    m_chara->SetAccel(Eva::EmMathConst::vZero);
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
