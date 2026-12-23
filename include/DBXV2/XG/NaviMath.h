#pragma once
#include <cmath>

#include "XG/NaviPath.h"

// Vector helpers of the navigation mesh and the path over it.
namespace XG {

using Eva::EmVector;

inline EmVector ToVector(const NaviVertex& v) { return EmVector(v.x, v.y, v.z, 0.0f); }

inline float LengthSquared(const EmVector& v) { return v.y * v.y + v.x * v.x + v.z * v.z; }
inline float Length(const EmVector& v) { return sqrtf(v.y * v.y + v.x * v.x + v.z * v.z); }

// The left operand is copied and then changed in place, like an operator-=.
inline EmVector Add(const EmVector& a, const EmVector& b) {
    EmVector r = a;
    r.v = _mm_add_ps(r.v, b.v);
    return r;
}

inline EmVector Sub(const EmVector& a, const EmVector& b) {
    EmVector r = a;
    r.v = _mm_sub_ps(r.v, b.v);
    return r;
}

inline EmVector Scale(const EmVector& v, float s) {
    EmVector r = v;
    r.v = _mm_mul_ps(r.v, _mm_set1_ps(s));
    return r;
}

inline EmVector Scale(float s, const EmVector& v) {
    EmVector r;
    r.v = _mm_mul_ps(_mm_set1_ps(s), v.v);
    return r;
}

inline EmVector Cross(const EmVector& a, const EmVector& b) {
    return EmVector(b.z * a.y - b.y * a.z, b.x * a.z - b.z * a.x, b.y * a.x - b.x * a.y, a.w);
}

}  // namespace XG
