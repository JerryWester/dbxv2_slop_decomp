#pragma once
#include <math.h>
#include "Eva/EmMath.h"
#include "Game/Lobby/CharaRide.h"
#include "Game/Lobby/ILobbyChara.h"

// Small helpers that the lobby states expand inline. The names are GUESSES.

namespace XG {
namespace Game {
namespace Lobby {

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

inline void MarkRideMoving(ILobbyChara* chara) {
    if (chara->m_unk600 != nullptr && chara->m_unk600->m_unk08 != nullptr) {
        LobbyCharaUnk600::Item* item = *chara->m_unk600->m_unk08;
        if (item != nullptr) {
            item->m_unk254 = 1;
        }
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
