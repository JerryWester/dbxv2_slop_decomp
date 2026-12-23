#pragma once
// Vector and matrix helpers of the inverse kinematics, expanded in IkBone and
// IkCharacter. GUESS: names and place.
#include <math.h>

#include "XG/VectorTransform.h"

namespace XG {
namespace Game { namespace Battle {
Eva::EmMatrix* PostMultiplyMatrix(Eva::EmMatrix* matrix, const Eva::EmMatrix* by);  // 0x1400c07d0
void InvertMatrix(Eva::EmMatrix* out, const Eva::EmMatrix* matrix);                 // 0x140096320
void MatrixFromQuat(Eva::EmMatrix* out, const Eva::EmQuat* quat);                   // 0x140096e50
}}

static inline float LengthSquared(const Eva::EmVector& v) { return v.x * v.x + v.y * v.y + v.z * v.z; }

static inline void Normalize(Eva::EmVector& v) {
    const float length = sqrtf(LengthSquared(v));
    if (length != 0.0f) v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / length));
}

static inline Eva::EmVector Cross(const Eva::EmVector& a, const Eva::EmVector& b) {
    return Eva::EmVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w);
}

static inline Eva::EmVector Scale(const Eva::EmVector& v, float scale) {
    Eva::EmVector r;
    r.v = _mm_mul_ps(_mm_set1_ps(scale), v.v);
    return r;
}

static inline Eva::EmVector TransformNormal(const Eva::EmVector& v, const Eva::EmMatrix& m) {
    Eva::EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.y), m.r[1]), _mm_mul_ps(_mm_set1_ps(v.x), m.r[0])),
                     _mm_mul_ps(_mm_set1_ps(v.z), m.r[2]));
    return r;
}

static inline __m128 MultiplyRow(const Packed& row, const Eva::EmMatrix& m) {
    return _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(PartW(row)), m.r[3]), _mm_mul_ps(_mm_set1_ps(PartZ(row)), m.r[2])),
                      _mm_add_ps(_mm_mul_ps(_mm_set1_ps(PartY(row)), m.r[1]), _mm_mul_ps(_mm_set1_ps(PartX(row)), m.r[0])));
}

static inline Eva::EmMatrix Multiply(const Eva::EmMatrix& a, const Eva::EmMatrix& b) {
    Eva::EmMatrix out;
    out.r[0] = MultiplyRow(Packed(a.Row(0)), b);
    out.r[1] = MultiplyRow(Packed(a.Row(1)), b);
    out.r[2] = MultiplyRow(Packed(a.Row(2)), b);
    out.r[3] = MultiplyRow(Packed(a.Row(3)), b);
    return out;
}

static inline void ScaleAxes(Eva::EmMatrix& m, float x, float y, float z) {
    m.r[0] = _mm_mul_ps(m.r[0], _mm_set1_ps(x));
    m.r[1] = _mm_mul_ps(m.r[1], _mm_set1_ps(y));
    m.r[2] = _mm_mul_ps(m.r[2], _mm_set1_ps(z));
}

static inline Eva::EmMatrix PostMultiplied(Eva::EmMatrix a, const Eva::EmMatrix& b) {
    return *Game::Battle::PostMultiplyMatrix(&a, &b);
}

static inline Eva::EmMatrix Inverse(const Eva::EmMatrix& m) {
    Eva::EmMatrix out;
    Game::Battle::InvertMatrix(&out, &m);
    return out;
}

static inline void Normalize(Eva::EmQuat& q) {
    const float length_squared = q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w;
    if (length_squared == 0.0f) {
        q = Eva::EmMathConst::qIdentity;
    } else {
        q.v = _mm_div_ps(q.v, _mm_set1_ps(sqrtf(length_squared)));
    }
}

// The rotation that turns `from` to `to`; `half` is the normalized middle between the two.
static inline Eva::EmQuat HalfWayRotation(const Eva::EmVector& from, const Eva::EmVector& half) {
    Eva::EmQuat q;
    q.v = _mm_setr_ps(from.y * half.z - half.y * from.z, half.x * from.z - from.x * half.z,
                      from.x * half.y - from.y * half.x, from.x * half.x + from.y * half.y + from.z * half.z);
    Normalize(q);
    return q;
}

}  // namespace XG
