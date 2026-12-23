#include "XG/Heap.h"
#include "Game/Lobby/CharaShareStates.h"
#include "Game/Lobby/CharaRide.h"
#include "Game/Sound/Handle.h"

namespace XG {
namespace Game {
namespace Menu {
void sub_140363bf0(void* handle);
}

namespace Lobby {

// Not identified; named by address, as in CharaShareStateBoostDash.
extern "C" void sub_140486c90(void* ctx, int a, int b, int c);
extern "C" Eva::EmVector* sub_1401a69a0(void* obj, Eva::EmVector* out);
extern "C" int sub_140489080(void* ctx);
extern "C" Eva::EmVector* sub_1404a4d70(Eva::EmVector* out, void* ctx);
extern "C" void sub_14048bf70(void* ctx, Eva::EmVector* vec, int flag);
extern "C" int sub_140491590(LobbyCharaAction* action);
extern "C" void sub_14048c4a0(void* ctx);

namespace {

const int RIDE_ID_OWN_ACTIONS = 3;  // this ride has actions of its own

enum RideBoostAction {
    ACTION_BOOST_START = 0x24,
    ACTION_BOOST_LOOP = 0x25,
    ACTION_BOOST_START_RIDE3 = 0x2d,
    ACTION_BOOST_LOOP_RIDE3 = 0x2e
};

}  // namespace

inline Eva::EmVector Scale(float s, const Eva::EmVector& v) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, _mm_mul_ps(_mm_set1_ps(s), v.v));
    return r;
}

inline int CharaShareStateRideBoost::GetStartAction() {
    CharaRide* ride = m_chara->m_ride610;
    if (ride != nullptr && ride->GetRideId() == RIDE_ID_OWN_ACTIONS) {
        return ACTION_BOOST_START_RIDE3;
    }
    return ACTION_BOOST_START;
}

inline int CharaShareStateRideBoost::GetLoopAction() {
    CharaRide* ride = m_chara->m_ride610;
    if (ride != nullptr && ride->GetRideId() == RIDE_ID_OWN_ACTIONS) {
        return ACTION_BOOST_LOOP_RIDE3;
    }
    return ACTION_BOOST_LOOP;
}

inline int IsActionDone(LobbyCharaAction* action, int id) {
    return id == action->m_id && sub_140491590(action) != 0;
}

inline void CharaShareStateRideBoost::StopEffects() {
    for (int i = 0; i < 36; ++i) {
        if (m_effects[i] != nullptr) {
            m_effects[i]->StopWithReleaseTime(500);
            Menu::sub_140363bf0(m_effects[i]);
            m_effects[i] = nullptr;
        }
    }
}

inline void CharaShareStateRideBoost::MarkBoosting() {
    if (m_chara->m_unk600 != nullptr && m_chara->m_unk600->m_holder08 != nullptr) {
        Common::CharaIkBody* item = m_chara->m_unk600->m_holder08->m_body00;
        if (item != nullptr) {
            item->m_restart254 = 1;
        }
    }
}

inline int CharaShareStateRideBoost::IsReadyToBoost() {
    CharaRide* ride = m_chara->m_ride610;
    if (ride != nullptr && ride->GetRideId() == RIDE_ID_OWN_ACTIONS) {
        return IsActionDone(GetAction(), GetStartAction());
    }
    return 1;
}

CharaShareStateRideBoost::~CharaShareStateRideBoost() { StopEffects(); }

void CharaShareStateRideBoost::vf02() { StopEffects(); }

float CharaShareStateRideBoost::vf05() {
    CharaRide* ride = m_chara->m_ride610;
    if (ride != nullptr) {
        return ride->GetParam5c();
    }
    return 0.125f;
}

float CharaShareStateRideBoost::vf06() {
    CharaRide* ride = m_chara->m_ride610;
    if (ride != nullptr) {
        return ride->GetParam58() * 0.0174532924f;
    }
    return 0.17453292f;
}

void CharaShareStateRideBoost::vf01() {
    int previous = GetAction()->m_id;
    CharaStateShareBase::vf01();
    m_unknown50 = 0;
    m_unknown54 = 0;
    m_unknown60 = 0;
    m_unknown64 = previous;
    m_unknown68 = m_chara->m_action630.m_speed90;
    m_timer190.m_value = 0;
    memset(m_effects, 0, sizeof(m_effects));

    if (m_chara->m_follow608 != nullptr) {
        Eva::EmVector direction;
        m_vec40 = *sub_1401a69a0(m_chara->m_follow608, &direction);
    } else if (sub_140489080(m_chara) != 0) {
        Eva::EmVector direction;
        m_vec40 = *sub_1404a4d70(&direction, m_chara);
    }

    int action = GetLoopAction();
    if (m_chara->m_ride610 != nullptr) {
        const Eva::EmVector& velocity = m_chara->m_velocity810;
        float x = velocity.x;
        float y = velocity.y;
        float z = velocity.z;
        if (x * x + y * y + z * z <= 0.0f) {
            action = GetStartAction();
            m_chara->SetVelocity(Eva::EmMathConst::vZero);
            sub_14048bf70(m_chara, &m_vec40, 0);
            m_unknown58 = 1;
        }
        m_chara->GetRide()->Start();
    }
    sub_140486c90(m_chara, action, 0, 0);
    sub_14048c4a0(m_chara);
    GetStartAction();  // retail asks for the ride id here and drops it
    if (m_chara->m_ride610 != nullptr) {
        m_chara->GetRide()->sub_14049fd60(2);
    }
    MarkBoosting();
}

void CharaShareStateRideBoost::vf04(float elapsed) { MoveRide(elapsed); }

int CharaShareStateRideBoost::vf03(float) {
    MarkBoosting();
    int id = GetAction()->m_id;
    if (id != ACTION_BOOST_START && id != ACTION_BOOST_START_RIDE3) {
        if (IsRideCrashed() != 0) {
            AlignToGround();
            return LOBBY_STATE_TELEPORT;
        }
        if (IsRideStopped() != 0) {
            m_chara->GetRide()->ClearUnk38();
            SetRideVelocity();
            return 0;
        }
        if (IsBoostDashInput() == 0) {
            int next = CheckRideTransition(0, 0);
            if (next != 0) {
                return next;
            }
        } else if (IsRiseInput() != 0) {
            return LOBBY_STATE_RIDE_BRAKE;
        }
        return 0;
    }

    if (m_unknown58 != 0 && GetAction()->IsFinished() != 0 && IsReadyToBoost()) {
        m_chara->GetRide()->sub_14049fd60(2);
        m_chara->GetRide()->PlayCrashEffect();
        float speed = m_chara->GetRide()->GetUnk10();
        m_chara->SetVelocity(Scale(speed, m_chara->m_forward930));
        m_unknown58 = 0;
    }
    if (IsActionDone(GetAction(), GetStartAction())) {
        sub_140486c90(m_chara, GetLoopAction(), 0, 0);
        m_unknown50 = 0;
    }
    return 0;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
