#pragma once
// The matrix product the render code inlines. GUESS: name and place; the order
// of the element reads and sums is the one that gives the retail instructions
// (the reflection task and the sky).
#include "Eva/EmMath.h"

namespace XG {
namespace Game {
namespace Common {

static __forceinline __m128 MultiplyRow(const __m128& row, __m128 x, __m128 y, __m128 z, __m128 w) {
    __m128 a = _mm_mul_ps(_mm_set1_ps(row.m128_f32[0]), x);
    __m128 b = _mm_mul_ps(_mm_set1_ps(row.m128_f32[1]), y);
    __m128 c = _mm_mul_ps(_mm_set1_ps(row.m128_f32[2]), z);
    __m128 d = _mm_mul_ps(_mm_set1_ps(row.m128_f32[3]), w);
    return _mm_add_ps(_mm_add_ps(d, c), _mm_add_ps(b, a));
}

static __forceinline Eva::EmMatrix MatrixProduct(const Eva::EmMatrix& a, const Eva::EmMatrix& b) {
    __m128 r0 = a.r[0], r1 = a.r[1], r2 = a.r[2], r3 = a.r[3];
    __m128 x = b.r[0], y = b.r[1], z = b.r[2], w = b.r[3];
    Eva::EmMatrix r;
    r.r[0] = MultiplyRow(r0, x, y, z, w);
    r.r[1] = MultiplyRow(r1, x, y, z, w);
    r.r[2] = MultiplyRow(r2, x, y, z, w);
    r.r[3] = MultiplyRow(r3, x, y, z, w);
    return r;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
