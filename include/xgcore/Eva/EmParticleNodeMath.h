#pragma once
#include <math.h>
#include "Eva/EmParticleEngine.h"
#include "Eva/EmTrace.h"

// Vector helpers of the particle nodes. GUESS: every name in this file.
namespace XG {
namespace Eva {
namespace {

const float kRadians = 3.14159265f / 180.0f;

// With loads and stores of their own; the operators of EmMath.h give another order.
inline EmVector vadd(const EmVector& a, const EmVector& b) {
    EmVector r;
    _mm_store_ps(&r.x, _mm_add_ps(_mm_load_ps(&a.x), _mm_load_ps(&b.x)));
    return r;
}
inline EmVector vsub(const EmVector& a, const EmVector& b) {
    EmVector r;
    _mm_store_ps(&r.x, _mm_sub_ps(_mm_load_ps(&a.x), _mm_load_ps(&b.x)));
    return r;
}
inline EmVector vmul(const EmVector& a, const EmVector& b) {
    EmVector r;
    _mm_store_ps(&r.x, _mm_mul_ps(_mm_load_ps(&a.x), _mm_load_ps(&b.x)));
    return r;
}
inline EmVector scale(const EmVector& v, float factor) {
    return vmul(v, EmVector(factor, factor, factor, factor));
}
inline void move(EmVector* v, const EmVector& offset) {
    _mm_store_ps(&v->x, _mm_add_ps(_mm_load_ps(&v->x), _mm_load_ps(&offset.x)));
}

inline void multiply(EmVector* v, float factor) {
    EmVector factors(factor, factor, factor, factor);
    _mm_store_ps(&v->x, _mm_mul_ps(_mm_load_ps(&v->x), _mm_load_ps(&factors.x)));
}

inline EmVector splat(float f) { return EmVector(f, f, f, f); }

// By the first three rows of a matrix.
inline EmVector rotate(const EmVector& v, const EmMatrix& m) {
    __m128 sum = _mm_mul_ps(_mm_set1_ps(v.y), m.r[1]);
    sum = _mm_add_ps(sum, _mm_mul_ps(_mm_set1_ps(v.x), m.r[0]));
    sum = _mm_add_ps(sum, _mm_mul_ps(_mm_set1_ps(v.z), m.r[2]));
    EmVector r;
    r.v = sum;
    return r;
}

inline EmVector cross(const EmVector& a, const EmVector& b) {
    return EmVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w);
}

// From the sum of two rotations in degrees.
__forceinline void setRotation(EmMatrix* out, const EmVector& rotation, const EmVector& offset) {
    EmVector degrees = rotation + offset;
    EmVector radians = vmul(EmVector(kRadians, kRadians, kRadians, kRadians), degrees);
    MatrixFromEuler(out, radians.x, radians.y, radians.z);
}

}  // namespace
}  // namespace Eva
}  // namespace XG
