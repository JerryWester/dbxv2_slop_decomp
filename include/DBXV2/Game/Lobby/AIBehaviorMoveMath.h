#pragma once
#include <math.h>
#include "Eva/EmMath.h"

namespace XG {
namespace Game {
namespace Lobby {

// Shared by AIBehaviorMove and AIBehaviorRun. All names are GUESSES.
static inline Eva::EmVector Subtract(Eva::EmVector a, const Eva::EmVector& b) {
    a.v = _mm_sub_ps(a.v, b.v);
    return a;
}

static inline float LengthSquared(const Eva::EmVector& v) {
    const float x = v.x;
    const float y = v.y;
    const float z = v.z;
    return y * y + x * x + z * z;
}

static inline float Length(const Eva::EmVector& v) {
    const float x = v.x;
    const float y = v.y;
    const float z = v.z;
    return sqrtf(y * y + x * x + z * z);
}

// 0x1404813e0
inline int IsArrived(const Eva::EmVector& target, const Eva::EmVector& position, int wide, int flat) {
    float range = 0.5f;
    float distance = Length(Subtract(target, position));
    const Eva::EmVector way = Subtract(target, position);
    if (flat) {
        Eva::EmVector a = target;
        Eva::EmVector b = position;
        a.y = 0.0f;
        b.y = 0.0f;
        distance = Length(Subtract(a, b));
    }
    if (wide) {
        range = 2.0f;
    }
    if (distance >= range && LengthSquared(way) >= 1.0f) {
        return 0;
    }
    return 1;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
