#include <math.h>
#include "XG/Heap.h"
#include "Game/Lobby/CharaStateShareBase.h"
#include "Game/Lobby/CharaRide.h"
#include "Game/Lobby/CharaShareStateBoostDash.h"
#include "Game/Lobby/CharaShareStates.h"
#include "Game/Lobby/Command.h"

namespace XG {
namespace Game {

int sub_140856af0();

namespace Lobby {

void sub_1404a5600(const Eva::EmVector* pos, Eva::EmVector* forward, Eva::EmVector* up);

namespace {

inline Eva::EmVector Scale(float s, const Eva::EmVector& v) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, _mm_mul_ps(_mm_set1_ps(s), v.v));
    return r;
}

inline float Length(const Eva::EmVector& v) {
    float x = v.x;
    float y = v.y;
    float z = v.z;
    return sqrtf(x * x + y * y + z * z);
}

inline void SetVelocity(ILobbyChara* chara, const Eva::EmVector& velocity) {
    chara->m_velocity810 = velocity;
    chara->m_velocity810.w = 1.0f;
}

inline float LengthSq(const Eva::EmVector& v) {
    float x = v.x;
    float y = v.y;
    float z = v.z;
    return x * x + y * y + z * z;
}

inline void SetPosition(ILobbyChara* chara, const Eva::EmVector& pos) {
    chara->m_position7f0 = pos;
    chara->m_position7f0.w = 1.0f;
}

inline Eva::EmVector GetJumpAccel(ILobbyChara* chara) {
    Eva::EmVector accel = chara->m_accel820;
    if (accel.y == 0.0f) {
        accel.y = chara->m_action630.m_params->m_gravity;
    }
    return accel;
}

inline Eva::EmVector GetJumpVelocity(ILobbyChara* chara, float time) {
    Eva::EmVector velocity = chara->m_velocity810;
    Eva::EmVector accel = GetJumpAccel(chara);
    velocity = velocity + Scale(time * 60.0f, accel);
    if (velocity.y < -0.407f) {
        velocity.y = -0.407f;
    }
    return velocity;
}

inline void AddStep(Eva::EmVector* pos, const Eva::EmVector& v, const Eva::EmVector& a, float t) {
    __m128 tt = _mm_set1_ps(t);
    pos->v = _mm_add_ps(pos->v, _mm_add_ps(_mm_mul_ps(v.v, tt),
                                           _mm_mul_ps(_mm_mul_ps(_mm_mul_ps(_mm_set1_ps(0.5f), a.v), tt), tt)));
}

inline int IsInAir(const ILobbyChara* chara) {
    if ((chara->m_flags3c8 & LOBBY_CHARA_NO_AIR) != 0) {
        return 0;
    }
    return chara->IsAirborne();
}

}  // namespace

CharaStateShareBase::CharaStateShareBase(ILobbyChara* chara, int stateId, int action)
    : ICharaState(chara, stateId), m_action(action), m_unknown28(chara->m_unk5a8), m_unknown30(0) {}

int CharaStateShareBase::CanTurnVf10() {
    int action = m_chara->m_action630.m_id;
    switch (action) {
    case 3:
    case 4:
    case 5:
    case 7:
    case 8:
    case 9:
        return 0;
    }
    return 1;
}

int CharaStateShareBase::CanRise() {
    if (m_chara->IsAirborne() && (m_chara->m_flags3c8 & LOBBY_CHARA_NO_AIR) != 0) {
        return 0;
    }
    if ((m_chara->m_flags3c8 & LOBBY_CHARA_WALK_ONLY) != 0) {
        return 0;
    }
    if ((m_chara->m_flags3c8 & LOBBY_CHARA_NO_DASH) != 0) {
        return 0;
    }
    if (m_chara->m_command628 != nullptr && m_chara->m_command628->IsRiseHeld() != 0) {
        return 1;
    }
    return 0;
}

int CharaStateShareBase::CanFall() {
    if (!m_chara->IsAirborne()) {
        return 0;
    }
    if ((m_chara->m_flags3c8 & LOBBY_CHARA_NO_AIR) != 0) {
        return 0;
    }
    if ((m_chara->m_flags3c8 & LOBBY_CHARA_WALK_ONLY) != 0) {
        return 0;
    }
    if (m_chara->m_command628 == nullptr) {
        return 0;
    }
    if (m_chara->m_follow608 != nullptr && m_chara->HasFollowTarget() != 0) {
        if (m_chara->m_command628->IsFallHeld() != 0) {
            return 1;
        }
        if (m_chara->m_command628->IsFallPressed() != 0) {
            return 1;
        }
    } else {
        if (m_chara->m_command628->IsFallPressed() != 0) {
            return 1;
        }
    }
    return 0;
}

int CharaStateShareBase::CanJumpHeld() {
    if ((m_chara->m_flags3c8 & LOBBY_CHARA_NO_JUMP) != 0) {
        return 0;
    }
    if (m_chara->IsAirborne() && m_chara->IsNearGround(-1.0f) == 0) {
        return 0;
    }
    if (m_chara->m_command628 != nullptr && m_chara->m_command628->IsRiseHeld() != 0) {
        return 1;
    }
    return 0;
}

int CharaStateShareBase::CanJumpPressed() {
    if ((m_chara->m_flags3c8 & LOBBY_CHARA_NO_JUMP) != 0) {
        return 0;
    }
    if (m_chara->IsAirborne() && m_chara->IsNearGround(-1.0f) == 0) {
        return 0;
    }
    if (m_chara->m_command628 != nullptr && m_chara->m_command628->IsJumpPressed() != 0) {
        return 1;
    }
    return 0;
}

int CharaStateShareBase::IsStickTilted(float threshold) {
    Command* command = m_chara->m_command628;
    if (command != nullptr) {
        return command->IsStickTilted(threshold);
    }
    return 0;
}

int CharaStateShareBase::IsBoostDashInput() {
    if (m_chara->m_command628 != nullptr && m_chara->m_command628->IsBoostDash() != 0) {
        return 1;
    }
    return 0;
}

int CharaStateShareBase::IsRiseInput() {
    if (m_chara->m_command628 != nullptr && m_chara->m_command628->IsRiseHeld() != 0) {
        return 1;
    }
    return 0;
}

int CharaStateShareBase::CanLeaveRide() {
    if (m_chara->m_command628 != nullptr && m_chara->m_command628->IsRide() != 0 &&
        m_chara->GetRide()->CanChange() != 0) {
        return 1;
    }
    return 0;
}

int CharaStateShareBase::IsRideCrashed() {
    return m_chara->GetRide()->IsCrashed() != 0;
}

int CharaStateShareBase::IsRideStopped() {
    return m_chara->GetRide()->GetUnk38() != 0;
}

int CharaStateShareBase::IsStickTiltedRun() {
    return IsStickTilted(0.6f);
}

int CharaStateShareBase::IsFollowRiseInput() {
    if (m_chara->m_command628 != nullptr && m_chara->m_command628->IsFollowRise() != 0) {
        return 1;
    }
    return 0;
}

int CharaStateShareBase::IsStickTiltedWalk() {
    if (IsStickTilted(0.1f) != 0 && IsStickTilted(0.6f) == 0) {
        return 1;
    }
    return 0;
}

ICharaState* CharaStateShareBase::Create(int stateId, ILobbyChara* chara) {
    switch (stateId) {
    case LOBBY_STATE_NONE:
        return XG_NEW CharaShareStateNone(chara);
    case LOBBY_STATE_FW:
        return XG_NEW CharaShareStateFw(chara);
    case LOBBY_STATE_WALK:
        return XG_NEW CharaShareStateWalk(chara);
    case LOBBY_STATE_RUN:
        return XG_NEW CharaShareStateRun(chara);
    case LOBBY_STATE_JUMP:
        return XG_NEW CharaShareStateJump(chara);
    case LOBBY_STATE_RISE:
        return XG_NEW CharaShareStateRise(chara);
    case LOBBY_STATE_FALL:
        return XG_NEW CharaShareStateFall(chara);
    case LOBBY_STATE_BOOST_DASH:
        return XG_NEW CharaShareStateBoostDash(chara);
    case LOBBY_STATE_FREE_FALL:
        return XG_NEW CharaShareStateFreeFall(chara);
    case LOBBY_STATE_SUITE_HEIGHT:
        return XG_NEW CharaShareStateSuiteHeight(chara);
    case LOBBY_STATE_TELEPORT:
        return XG_NEW CharaShareStateTeleport(chara);
    case LOBBY_STATE_TALK:
        return XG_NEW CharaShareStateTalk(chara);
    case LOBBY_STATE_EMOTION:
        return XG_NEW CharaShareStateEmotion(chara);
    case LOBBY_STATE_SCRIPT:
        return XG_NEW CharaShareStateScript(chara);
    case LOBBY_STATE_RIDE_START:
        return XG_NEW CharaShareStateRideStart(chara);
    case LOBBY_STATE_RIDE_FW:
        return XG_NEW CharaShareStateRideFw(chara);
    case LOBBY_STATE_RIDE_RUN:
        return XG_NEW CharaShareStateRideRun(chara);
    case LOBBY_STATE_RIDE_BOOST:
        return XG_NEW CharaShareStateRideBoost(chara);
    case LOBBY_STATE_RIDE_REBOOST:
        return XG_NEW CharaShareStateRideReboost(chara);
    case LOBBY_STATE_RIDE_BRAKE:
        return XG_NEW CharaShareStateRideBrake(chara);
    case LOBBY_STATE_RIDE_CRASH:
        return XG_NEW CharaShareStateRideCrash(chara);
    case LOBBY_STATE_RIDE_END:
        return XG_NEW CharaShareStateRideEnd(chara);
    case 0x16:
        return XG_NEW CharaStateNull(chara);
    }
    return XG_NEW CharaStateNull(chara);
}

LobbyCharaAction* CharaStateShareBase::GetAction() {
    return &m_chara->m_action630;
}

int CharaStateShareBase::IsAirborne() {
    return IsInAir(m_chara);
}

int CharaStateShareBase::GetActionVf09() {
    if ((m_chara->m_flags3c8 & LOBBY_CHARA_WALK_ONLY) != 0) {
        return 0x18;
    }
    if ((m_chara->m_flags3c8 & LOBBY_CHARA_NO_AIR) != 0) {
        return 6;
    }
    return m_chara->IsAirborne() ? 8 : 6;
}

int CharaStateShareBase::GetActionVf08() {
    if ((m_chara->m_flags3c8 & LOBBY_CHARA_WALK_ONLY) != 0) {
        return 0x17;
    }
    if ((m_chara->m_flags3c8 & LOBBY_CHARA_NO_AIR) != 0) {
        return 2;
    }
    return m_chara->IsAirborne() ? 4 : 2;
}

inline int CharaStateShareBase::CanEnterTeleport() {
    if (m_chara->m_command628 != nullptr && m_chara->m_command628->IsTeleport() != 0) {
        return 1;
    }
    return 0;
}

inline int CharaStateShareBase::CanEnterSuiteHeight() {
    if (!m_chara->IsAirborne()) {
        return 0;
    }
    if ((m_chara->m_flags3c8 & LOBBY_CHARA_NO_AIR) != 0) {
        return 0;
    }
    return m_chara->m_command628->IsSuiteHeight() != 0;
}

inline int CharaStateShareBase::IsFollowFallInput() {
    if (m_chara->m_command628 != nullptr && m_chara->m_command628->IsFollowFall() != 0) {
        return 1;
    }
    return 0;
}

inline int CharaStateShareBase::IsOnRide() {
    if (m_chara->m_ride610 != nullptr && m_chara->GetRide()->IsRiding() != 0 &&
        m_chara->GetRide()->IsEnding() == 0) {
        return 1;
    }
    return 0;
}

inline int CharaStateShareBase::CanEnterRideEnd() {
    if (CanLeaveRide() == 0) {
        return 0;
    }
    if ((m_chara->m_flags3c8 & LOBBY_CHARA_WALK_ONLY) != 0) {
        return 0;
    }
    return 1;
}

inline int CharaStateShareBase::CanWalk() {
    if (m_chara->IsTalking() != 0) {
        return 0;
    }
    return 1;
}

inline int CharaStateShareBase::CanEnterRise() {
    if ((m_chara->m_flags3c8 & LOBBY_CHARA_NO_AIR) != 0) {
        return 0;
    }
    if ((m_chara->m_flags3c8 & LOBBY_CHARA_WALK_ONLY) != 0) {
        return 0;
    }
    if (m_chara->CanRise() == 0 && (m_chara->m_flags3c8 & LOBBY_CHARA_NO_DASH) != 0) {
        return 0;
    }
    if (m_chara->m_command628 != nullptr && m_chara->m_command628->IsRiseHeld() != 0) {
        return 1;
    }
    return 0;
}

inline int CharaStateShareBase::CanEnterBoostDash() {
    ILobbyChara* chara = m_chara;
    if (chara->IsAirborne() && (chara->m_flags3c8 & LOBBY_CHARA_NO_AIR) != 0) {
        return 0;
    }
    if ((chara->m_flags3c8 & LOBBY_CHARA_WALK_ONLY) != 0) {
        return 0;
    }
    if ((chara->m_flags3c8 & LOBBY_CHARA_NO_DASH) != 0) {
        return 0;
    }
    if (IsBoostDashInput() == 0) {
        return 0;
    }
    if (IsStickTiltedRun() == 0) {
        return 0;
    }
    return 1;
}

inline int CharaStateShareBase::CanEnterRide() {
    if (m_chara->m_unk39c == 0 && sub_140856af0() == 0) {
        return 0;
    }
    unsigned int flags = m_chara->m_flags3c8;
    if (m_chara->m_unk39c == 0 && (flags & LOBBY_CHARA_NO_RIDE) != 0) {
        return 0;
    }
    if ((flags & LOBBY_CHARA_WALK_ONLY) != 0) {
        return 0;
    }
    if (m_chara->m_ride610 != nullptr) {
        if (m_chara->GetRide()->IsRiding() != 0) {
            return 0;
        }
        if (m_chara->GetRide()->IsStarting() != 0 && m_chara->GetRide()->IsEnding() != 0) {
            return 0;
        }
    }
    if (m_chara->m_command628 != nullptr && m_chara->m_command628->IsRide() != 0) {
        return 1;
    }
    return 0;
}

int CharaStateShareBase::CheckMovementTransition(int checkCurrent, int allowHeld) {
    if (m_chara->m_state_id720 != LOBBY_STATE_TELEPORT) {
        if (CanEnterTeleport() != 0) {
            return LOBBY_STATE_TELEPORT;
        }
    }
    if (m_chara->m_follow608 == nullptr &&
        (checkCurrent != 0 || m_chara->m_state_id720 != LOBBY_STATE_SUITE_HEIGHT)) {
        if (CanEnterSuiteHeight() != 0) {
            return LOBBY_STATE_SUITE_HEIGHT;
        }
    }
    if (checkCurrent != 0 || m_chara->m_state_id720 != LOBBY_STATE_JUMP) {
        if ((allowHeld != 0 && CanJumpHeld() != 0) || CanJumpPressed() != 0 ||
            (m_chara->m_follow608 != nullptr && IsFollowRiseInput() != 0)) {
            if (!m_chara->IsAirborne() || m_chara->CheckGroundContact() != 0) {
                if ((m_chara->m_flags3c8 & LOBBY_CHARA_NO_JUMP) != 0) {
                    return 0;
                }
                if ((m_chara->m_flags3c8 & LOBBY_CHARA_WALK_ONLY) != 0) {
                    return 0;
                }
                return LOBBY_STATE_JUMP;
            }
        }
    }
    if (checkCurrent != 0 || m_chara->m_state_id720 != LOBBY_STATE_FALL) {
        if (CanFall() != 0) {
            return LOBBY_STATE_FALL;
        }
        if (m_chara->m_follow608 != nullptr && IsFollowFallInput() != 0) {
            return LOBBY_STATE_FALL;
        }
    }
    if (checkCurrent != 0 || m_chara->m_state_id720 != LOBBY_STATE_RISE) {
        if (m_chara->IsAirborne() &&
            (CanEnterRise() != 0 || (m_chara->m_follow608 != nullptr && IsFollowRiseInput() != 0))) {
            return LOBBY_STATE_RISE;
        }
    }
    if (checkCurrent != 0 || m_chara->m_state_id720 != LOBBY_STATE_BOOST_DASH) {
        if (CanEnterBoostDash() != 0) {
            return LOBBY_STATE_BOOST_DASH;
        }
    }
    if (CanWalk() != 0) {
        if (checkCurrent != 0 || m_chara->m_state_id720 != LOBBY_STATE_RUN) {
            if (IsStickTiltedRun() != 0) {
                return LOBBY_STATE_RUN;
            }
        }
        if (checkCurrent != 0 || m_chara->m_state_id720 != LOBBY_STATE_WALK) {
            if (IsStickTiltedWalk() != 0) {
                return LOBBY_STATE_WALK;
            }
        }
    }
    if (checkCurrent != 0 || m_chara->m_state_id720 != LOBBY_STATE_RIDE_START) {
        if (CanEnterRide() != 0) {
            return LOBBY_STATE_RIDE_START;
        }
    }
    if (IsOnRide() != 0) {
        if (checkCurrent != 0 || m_chara->m_state_id720 != LOBBY_STATE_RIDE_END) {
            if (CanEnterRideEnd() != 0) {
                return LOBBY_STATE_RIDE_END;
            }
        }
    }
    return 0;
}

int CharaStateShareBase::CheckMovementOrIdle(int checkCurrent, int allowHeld) {
    int next = CheckMovementTransition(checkCurrent, allowHeld);
    return next != 0 ? next : LOBBY_STATE_FW;
}

int CharaStateShareBase::CheckRideTransition(int checkCurrent, int) {
    if (m_chara->m_state_id720 != LOBBY_STATE_TELEPORT) {
        if (CanEnterTeleport() != 0) {
            return LOBBY_STATE_TELEPORT;
        }
    }
    const float threshold = 0.2f;
    if (checkCurrent != 0 || m_chara->m_state_id720 != LOBBY_STATE_RIDE_END) {
        if (CanLeaveRide() != 0) {
            return LOBBY_STATE_RIDE_END;
        }
    }
    if (checkCurrent != 0 || m_chara->m_state_id720 != LOBBY_STATE_RIDE_BOOST) {
        int boost = 0;
        if (m_chara->m_state_id720 == LOBBY_STATE_RIDE_FW) {
            Command* command = m_chara->m_command628;
            if (command != nullptr) {
                if (command->IsRideBoostPressed() != 0) {
                    boost = IsStickTilted(threshold);
                } else if (command->IsBoostDash() != 0) {
                    if (m_chara->m_command628 != nullptr) {
                        boost = m_chara->m_command628->IsStickPushed(threshold);
                    }
                }
            }
        } else {
            Command* command = m_chara->m_command628;
            if (command != nullptr) {
                boost = command->IsBoostDash();
            }
        }
        if (boost != 0) {
            return LOBBY_STATE_RIDE_BOOST;
        }
    }
    if (checkCurrent != 0 || m_chara->m_state_id720 != LOBBY_STATE_RIDE_BRAKE) {
        if (IsRiseInput() != 0) {
            return LOBBY_STATE_RIDE_BRAKE;
        }
    }
    if (checkCurrent != 0 || m_chara->m_state_id720 != LOBBY_STATE_RIDE_RUN) {
        if (IsStickTilted(threshold) != 0) {
            return LOBBY_STATE_RIDE_RUN;
        }
    }
    if (checkCurrent != 0 || m_chara->m_state_id720 != LOBBY_STATE_RIDE_REBOOST) {
        if (LengthSq(m_chara->m_velocity810) > 0.0f && IsStickTilted(threshold) == 0) {
            return LOBBY_STATE_RIDE_REBOOST;
        }
    }
    return 0;
}

int CharaStateShareBase::CheckRideOrIdle(int checkCurrent, int allowHeld) {
    int next = CheckRideTransition(checkCurrent, allowHeld);
    return next != 0 ? next : LOBBY_STATE_RIDE_FW;
}

void CharaStateShareBase::vf01() {
    m_active = 1;
    m_time14 = 0.0f;
    m_chara->PlayAction(m_action, 0, 0);
    m_chara->m_flags3c8 &= 0xefffffff;
}

void CharaStateShareBase::AlignToGround() {
    Eva::EmVector forward = Eva::EmMathConst::vW;
    Eva::EmVector up = Eva::EmMathConst::vW;
    Eva::EmVector pos = m_chara->m_position7f0;
    sub_1404a5600(&pos, &forward, &up);
    m_chara->SetDirection(&forward, &up);
}

void CharaStateShareBase::SetRideVelocity() {
    Eva::EmVector velocity = Scale(Length(m_chara->m_velocity810), m_chara->m_forward930);
    if (m_chara->m_ride610 != nullptr) {
        velocity = Scale(m_chara->GetRide()->GetSpeedRate(), velocity);
    }
    SetVelocity(m_chara, velocity);
}

int CharaStateShareBase::CheckJumpLanding(int fromAir, float startY) {
    ILobbyChara* chara = m_chara;
    if (fromAir != 0) {
        if (startY >= chara->GetPosition().y - 0.25f) {
            return 1;
        }
        chara = m_chara;
    }
    if (chara->CheckGroundContact() != 0) {
        return 1;
    }
    return 0;
}

int CharaStateShareBase::IsJumpMoving() {
    if (!m_chara->IsAirborne()) {
        return 0;
    }
    int action = m_chara->m_action630.m_id;
    if (action == 0xf || action == 0x12) {
        return 0;
    }
    return 1;
}

void CharaStateShareBase::MoveJump(float dt, float time, int fromAir, float startY) {
    Eva::EmVector pos = m_chara->GetPosition();
    if (fromAir != 0) {
        if (m_chara->m_action630.m_id == 0x12) {
            pos.y = startY;
            SetPosition(m_chara, pos);
            return;
        }
        if (!IsJumpMoving()) {
            return;
        }
        Eva::EmVector accel = GetJumpAccel(m_chara);
        Eva::EmVector velocity = Scale(m_chara->m_scale414, GetJumpVelocity(m_chara, time));
        AddStep(&pos, velocity, accel, dt * 60.0f);
        pos.w = 1.0f;
        if (pos.y < startY) {
            pos.y = startY;
        }
    } else {
        if (!IsJumpMoving()) {
            return;
        }
        float frames = dt * 60.0f;
        Eva::EmVector velocity = m_chara->m_velocity810 + Scale(frames * 0.5f + time * 60.0f, m_chara->m_accel820);
        pos = pos + Scale(frames, velocity);
        pos.w = 1.0f;
    }
    SetPosition(m_chara, pos);
}

void CharaStateShareBase::MoveRide(float dt) {
    Eva::EmVector pos = m_chara->GetPosition();
    Eva::EmVector velocity = Eva::EmMathConst::vZero;
    Eva::EmVector accel = Eva::EmMathConst::vZero;
    CharaRide* ride = m_chara->m_ride610;
    if (ride != nullptr) {
        velocity.y = ride->GetVerticalSpeed();
        float floor = m_chara->GetGround()->GetFloorHeight();
        float height = ride->GetHeight() + floor;
        float frames = dt * 60.0f;
        pos = pos + (Scale(frames, velocity) + Scale(frames, Scale(frames, Scale(0.5f, accel))));
        pos.w = 1.0f;
        if (velocity.y < 0.0f && pos.y < height) {
            pos.y = height;
        }
        SetPosition(m_chara, pos);
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
