#pragma once
#include <math.h>
#include "Eva/EmMath.h"
#include "Game/Common/Chara.h"
#include "Game/Lobby/CharaRide.h"
#include "Game/Lobby/ILobbyChara.h"

// Small helpers that the lobby states expand inline. The names are GUESSES.

namespace XG {
namespace Game {
namespace Lobby {

void sub_140480420(float* blend, float* rate);  // 0x140480420
Eva::EmVector sub_1404a4d70(ILobbyChara* chara);  // 0x1404a4d70 the direction of the input
Eva::EmVector sub_1404a50a0(ILobbyChara* chara, float maxTurn);  // 0x1404a50a0

int sub_1404a5a80(int action);  // 0x1404a5a80 GUESS: whether the action has an end part

int sub_1404a5ba0(int action);  // 0x1404a5ba0

const int RIDE_ID_OWN_ACTIONS = 3;  // this ride has actions of its own

inline Eva::EmVector Scale(float s, const Eva::EmVector& v) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, _mm_mul_ps(_mm_set1_ps(s), v.v));
    return r;
}

inline float LengthSq(const Eva::EmVector& v) {
    float x = v.x;
    float y = v.y;
    float z = v.z;
    return x * x + y * y + z * z;
}

inline float Length(const Eva::EmVector& v) {
    float x = v.x;
    float y = v.y;
    float z = v.z;
    return sqrtf(x * x + y * y + z * z);
}

inline void SetVelocity(ILobbyChara* chara, float speed, const Eva::EmVector& direction) {
    chara->SetVelocity(Scale(speed, direction));
}

inline int IsAction(LobbyCharaAction* action, int id) {
    return id == action->m_id;
}

inline int IsActionDone(LobbyCharaAction* action, int id) {
    return id == action->m_id && action->sub_140491590() != 0;
}

// The action of a state on a ride; one of the rides has its own set.
inline int SelectRideAction(ILobbyChara* chara, int action, int ownAction) {
    CharaRide* ride = chara->GetRide();
    if (ride != nullptr && ride->GetRideId() == RIDE_ID_OWN_ACTIONS) {
        return ownAction;
    }
    return action;
}

// The teleport action for foot, walk only, ride or the ride with its own set.
inline int SelectTeleportAction(ILobbyChara* chara, int action, int walkOnly, int ride, int ride3) {
    if ((chara->m_flags3b4 & LOBBY_CHARA_ON_RIDE) != 0) {
        int id = chara->GetRide()->GetRideId();
        if (id == RIDE_ID_OWN_ACTIONS) {
            return ride3;
        }
        return ride;
    }
    if ((chara->m_flags3c8 & LOBBY_CHARA_WALK_ONLY) != 0) {
        return walkOnly;
    }
    return action;
}

inline float Clamp01(float x) {
    if (x < 0.0f) {
        return 0.0f;
    }
    return x > 1.0f ? 1.0f : x;
}

__forceinline void StartMotionBlend(Common::IChara* model) {
    Common::CharaAnimation* motion = model->vf104(-1);
    if (motion != nullptr) {
        float blend = 0.0f;
        float rate = 0.05f;
        sub_140480420(&blend, &rate);
        motion->m_blend7c = blend;
        motion->m_play.blend_rate = rate;
    }
}

inline void MarkRideMoving(ILobbyChara* chara) {
    if (chara->m_unk600 != nullptr && chara->m_unk600->m_holder08 != nullptr) {
        Common::CharaIkBody* item = chara->m_unk600->m_holder08->m_body00;
        if (item != nullptr) {
            item->m_restart254 = 1;
        }
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
