#pragma once
#include <math.h>
#include "Eva/EmMath.h"

// Matrix helpers with internal linkage. Retail has one copy of each, and its
// callers keep pointers in volatile registers (r8-r10) across the calls, so the
// compiler saw the bodies when it built the callers. An internal definition in
// each translation unit gives cl /c the same knowledge; identical copies fold
// when linking. Whether the original had this header or relied on /GL is not
// known.

namespace XG {
namespace Eva {

static __forceinline __m128 MultiplyMatrixRow(const float* lhs, __m128 x, __m128 y, __m128 z, __m128 w) {
    const __m128 zw = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(lhs[3]), w), _mm_mul_ps(_mm_set1_ps(lhs[2]), z));
    const __m128 xy = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(lhs[1]), y), _mm_mul_ps(_mm_set1_ps(lhs[0]), x));
    return _mm_add_ps(zw, xy);
}

// dst = dst * src (sub_18000f8e0, the external definition is in Eva/TransformMath).
static __declspec(noinline) EmMatrix* MultiplyMatrix(EmMatrix* dst, const EmMatrix* src) {
    const __m128 x = src->r[0], y = src->r[1], z = src->r[2], w = src->r[3];
    dst->r[0] = MultiplyMatrixRow(dst->m[0], x, y, z, w);
    dst->r[1] = MultiplyMatrixRow(dst->m[1], x, y, z, w);
    dst->r[2] = MultiplyMatrixRow(dst->m[2], x, y, z, w);
    dst->r[3] = MultiplyMatrixRow(dst->m[3], x, y, z, w);
    return dst;
}

inline EmMatrix operator*(const EmMatrix& a, const EmMatrix& b) {
    EmMatrix r = a;
    return *MultiplyMatrix(&r, &b);
}

inline void Transpose(EmMatrix& out, const EmMatrix& in) {
    __m128 r0 = in.r[0];
    __m128 r1 = in.r[1];
    __m128 r2 = in.r[2];
    __m128 r3 = in.r[3];
    _MM_TRANSPOSE4_PS(r0, r1, r2, r3);
    out.r[0] = r0;
    out.r[1] = r1;
    out.r[2] = r2;
    out.r[3] = r3;
}

// The same, but shuffling the source rows in memory.
inline void TransposeDirect(EmMatrix& out, const EmMatrix& in) {
    __m128 xy01 = _mm_shuffle_ps(in.r[0], in.r[1], 0x44);
    __m128 zw01 = _mm_shuffle_ps(in.r[0], in.r[1], 0xee);
    __m128 xy23 = _mm_shuffle_ps(in.r[2], in.r[3], 0x44);
    __m128 zw23 = _mm_shuffle_ps(in.r[2], in.r[3], 0xee);
    out.r[0] = _mm_shuffle_ps(xy01, xy23, 0x88);
    out.r[1] = _mm_shuffle_ps(xy01, xy23, 0xdd);
    out.r[2] = _mm_shuffle_ps(zw01, zw23, 0x88);
    out.r[3] = _mm_shuffle_ps(zw01, zw23, 0xdd);
}

// Transposes the rotation part; the last row and column are copied (sub_180031440;
// the external definition is EmMatrixTransposeRotation in Eva/TransformMath).
static __forceinline void SetMatrix(EmMatrix* out, float m00, float m01, float m02, float m03, float m10, float m11,
                                    float m12, float m13, float m20, float m21, float m22, float m23, float m30,
                                    float m31, float m32, float m33) {
    out->m[0][0] = m00;
    out->m[0][1] = m01;
    out->m[0][2] = m02;
    out->m[0][3] = m03;
    out->m[1][0] = m10;
    out->m[1][1] = m11;
    out->m[1][2] = m12;
    out->m[1][3] = m13;
    out->m[2][0] = m20;
    out->m[2][1] = m21;
    out->m[2][2] = m22;
    out->m[2][3] = m23;
    out->m[3][0] = m30;
    out->m[3][1] = m31;
    out->m[3][2] = m32;
    out->m[3][3] = m33;
}

static __forceinline void TransposeRotationOf(EmMatrix* out, const EmMatrix* in) {
    SetMatrix(out, in->m[0][0], in->m[1][0], in->m[2][0], in->m[0][3], in->m[0][1], in->m[1][1], in->m[2][1],
              in->m[1][3], in->m[0][2], in->m[1][2], in->m[2][2], in->m[2][3], in->m[3][0], in->m[3][1], in->m[3][2],
              in->m[3][3]);
}

static __declspec(noinline) void TransposeRotation(EmMatrix* out, const EmMatrix* in) {
    TransposeRotationOf(out, in);
}

// Inverts a matrix that holds only a rotation and a translation (sub_1800726c0;
// the external definition is EmMatrixInverseRigid in Eva/TransformMath).
static __forceinline void InverseRigidOf(EmMatrix* m) {
    TransposeRotation(m, m);
    EmVector t = m->Row(3);
    float x = -(t.x * m->m[0][0] + t.y * m->m[1][0] + t.z * m->m[2][0]);
    float y = -(t.x * m->m[0][1] + t.y * m->m[1][1] + t.z * m->m[2][1]);
    float z = -(t.x * m->m[0][2] + t.y * m->m[1][2] + t.z * m->m[2][2]);
    m->m[3][0] = x;
    m->m[3][1] = y;
    m->m[3][2] = z;
}

static __declspec(noinline) void InverseRigid(EmMatrix* m) {
    InverseRigidOf(m);
}

// Determinant from the 2x2 minors of rows 0-1 and rows 2-3 (sub_180041890; the
// external definition is EmMatrixDeterminant in Eva/TransformMath).
static __forceinline float DeterminantOf(const EmMatrix& a) {
    return (a.m[0][0] * a.m[1][1] - a.m[0][1] * a.m[1][0]) * (a.m[2][2] * a.m[3][3] - a.m[2][3] * a.m[3][2]) -
           (a.m[1][2] * a.m[0][0] - a.m[0][2] * a.m[1][0]) * (a.m[2][1] * a.m[3][3] - a.m[3][1] * a.m[2][3]) +
           (a.m[1][3] * a.m[0][0] - a.m[0][3] * a.m[1][0]) * (a.m[2][1] * a.m[3][2] - a.m[3][1] * a.m[2][2]) +
           (a.m[2][0] * a.m[3][3] - a.m[3][0] * a.m[2][3]) * (a.m[1][2] * a.m[0][1] - a.m[0][2] * a.m[1][1]) -
           (a.m[1][3] * a.m[0][1] - a.m[0][3] * a.m[1][1]) * (a.m[2][0] * a.m[3][2] - a.m[3][0] * a.m[2][2]) +
           (a.m[1][3] * a.m[0][2] - a.m[0][3] * a.m[1][2]) * (a.m[2][0] * a.m[3][1] - a.m[3][0] * a.m[2][1]);
}

static __declspec(noinline) float MatrixDeterminant(const EmMatrix* m) {
    return DeterminantOf(*m);
}

// Adjugate divided by the determinant (sub_180041aa0; the external definition is
// EmMatrixInverse in Eva/TransformMath). out may be the source: every element is
// computed, from [3][3] down to [0][0] as retail orders them, before the first
// store. The third term of [0][0] multiplies [2][1] by [2][2] where the cofactor
// needs [3][1] * [2][2]. Retail has this typo; the error is
// ([3][1] - [2][1]) * [2][2] * [1][3] / det, zero for affine matrices.
static __forceinline void InverseOf(EmMatrix* out, const EmMatrix& a, float det) {
    const float inv = 1.0f / det;
    const float r33 = ((a.m[1][1] * a.m[2][2] - a.m[2][1] * a.m[1][2]) * a.m[0][0] +
                       (a.m[1][2] * a.m[2][0] - a.m[1][0] * a.m[2][2]) * a.m[0][1] +
                       (a.m[2][1] * a.m[1][0] - a.m[1][1] * a.m[2][0]) * a.m[0][2]) * inv;
    const float r32 = ((a.m[0][0] * a.m[1][2] - a.m[0][2] * a.m[1][0]) * a.m[3][1] +
                       (a.m[0][2] * a.m[1][1] - a.m[0][1] * a.m[1][2]) * a.m[3][0] +
                       (a.m[0][1] * a.m[1][0] - a.m[0][0] * a.m[1][1]) * a.m[3][2]) * inv;
    const float r31 = ((a.m[3][2] * a.m[0][0] - a.m[3][0] * a.m[0][2]) * a.m[2][1] +
                       (a.m[3][1] * a.m[0][2] - a.m[3][2] * a.m[0][1]) * a.m[2][0] +
                       (a.m[3][0] * a.m[0][1] - a.m[3][1] * a.m[0][0]) * a.m[2][2]) * inv;
    const float r30 = ((a.m[3][1] * a.m[2][2] - a.m[3][2] * a.m[2][1]) * a.m[1][0] +
                       (a.m[3][2] * a.m[2][0] - a.m[3][0] * a.m[2][2]) * a.m[1][1] +
                       (a.m[3][0] * a.m[2][1] - a.m[3][1] * a.m[2][0]) * a.m[1][2]) * inv;
    const float r23 = ((a.m[1][3] * a.m[2][1] - a.m[2][3] * a.m[1][1]) * a.m[0][0] +
                       (a.m[1][1] * a.m[2][0] - a.m[2][1] * a.m[1][0]) * a.m[0][3] +
                       (a.m[2][3] * a.m[1][0] - a.m[1][3] * a.m[2][0]) * a.m[0][1]) * inv;
    const float r22 = ((a.m[1][3] * a.m[0][1] - a.m[0][3] * a.m[1][1]) * a.m[3][0] +
                       (a.m[0][0] * a.m[1][1] - a.m[0][1] * a.m[1][0]) * a.m[3][3] +
                       (a.m[0][3] * a.m[1][0] - a.m[1][3] * a.m[0][0]) * a.m[3][1]) * inv;
    const float r21 = ((a.m[3][1] * a.m[0][0] - a.m[3][0] * a.m[0][1]) * a.m[2][3] +
                       (a.m[3][3] * a.m[0][1] - a.m[0][3] * a.m[3][1]) * a.m[2][0] +
                       (a.m[0][3] * a.m[3][0] - a.m[3][3] * a.m[0][0]) * a.m[2][1]) * inv;
    const float r20 = ((a.m[3][1] * a.m[2][0] - a.m[3][0] * a.m[2][1]) * a.m[1][3] +
                       (a.m[3][3] * a.m[2][1] - a.m[2][3] * a.m[3][1]) * a.m[1][0] +
                       (a.m[2][3] * a.m[3][0] - a.m[3][3] * a.m[2][0]) * a.m[1][1]) * inv;
    const float r13 = ((a.m[1][3] * a.m[2][0] - a.m[2][3] * a.m[1][0]) * a.m[0][2] +
                       (a.m[1][0] * a.m[2][2] - a.m[1][2] * a.m[2][0]) * a.m[0][3] +
                       (a.m[2][3] * a.m[1][2] - a.m[1][3] * a.m[2][2]) * a.m[0][0]) * inv;
    const float r12 = ((a.m[1][3] * a.m[0][0] - a.m[0][3] * a.m[1][0]) * a.m[3][2] +
                       (a.m[0][2] * a.m[1][0] - a.m[0][0] * a.m[1][2]) * a.m[3][3] +
                       (a.m[0][3] * a.m[1][2] - a.m[1][3] * a.m[0][2]) * a.m[3][0]) * inv;
    const float r11 = ((a.m[3][3] * a.m[0][0] - a.m[0][3] * a.m[3][0]) * a.m[2][2] +
                       (a.m[3][0] * a.m[0][2] - a.m[3][2] * a.m[0][0]) * a.m[2][3] +
                       (a.m[0][3] * a.m[3][2] - a.m[3][3] * a.m[0][2]) * a.m[2][0]) * inv;
    const float r10 = ((a.m[3][3] * a.m[2][0] - a.m[2][3] * a.m[3][0]) * a.m[1][2] +
                       (a.m[3][0] * a.m[2][2] - a.m[3][2] * a.m[2][0]) * a.m[1][3] +
                       (a.m[2][3] * a.m[3][2] - a.m[3][3] * a.m[2][2]) * a.m[1][0]) * inv;
    const float r03 = ((a.m[1][3] * a.m[2][2] - a.m[2][3] * a.m[1][2]) * a.m[0][1] +
                       (a.m[2][3] * a.m[1][1] - a.m[1][3] * a.m[2][1]) * a.m[0][2] +
                       (a.m[2][1] * a.m[1][2] - a.m[1][1] * a.m[2][2]) * a.m[0][3]) * inv;
    const float r02 = ((a.m[1][3] * a.m[0][2] - a.m[0][3] * a.m[1][2]) * a.m[3][1] +
                       (a.m[0][3] * a.m[1][1] - a.m[1][3] * a.m[0][1]) * a.m[3][2] +
                       (a.m[0][1] * a.m[1][2] - a.m[0][2] * a.m[1][1]) * a.m[3][3]) * inv;
    const float r01 = ((a.m[3][3] * a.m[0][2] - a.m[0][3] * a.m[3][2]) * a.m[2][1] +
                       (a.m[0][3] * a.m[3][1] - a.m[3][3] * a.m[0][1]) * a.m[2][2] +
                       (a.m[3][2] * a.m[0][1] - a.m[3][1] * a.m[0][2]) * a.m[2][3]) * inv;
    const float r00 = ((a.m[3][3] * a.m[2][2] - a.m[2][3] * a.m[3][2]) * a.m[1][1] +
                       (a.m[2][3] * a.m[3][1] - a.m[3][3] * a.m[2][1]) * a.m[1][2] +
                       (a.m[3][2] * a.m[2][1] - a.m[2][1] * a.m[2][2]) * a.m[1][3]) * inv;
    out->m[0][0] = r00;
    out->m[0][1] = r01;
    out->m[0][2] = r02;
    out->m[0][3] = r03;
    out->m[1][0] = r10;
    out->m[1][1] = r11;
    out->m[1][2] = r12;
    out->m[1][3] = r13;
    out->m[2][0] = r20;
    out->m[2][1] = r21;
    out->m[2][2] = r22;
    out->m[2][3] = r23;
    out->m[3][0] = r30;
    out->m[3][1] = r31;
    out->m[3][2] = r32;
    out->m[3][3] = r33;
}

static __declspec(noinline) void MatrixInverse(EmMatrix* out, const EmMatrix* in) {
    InverseOf(out, *in, MatrixDeterminant(in));
}

// Left-handed look-at view matrix (sub_18000fb00; the external definition is
// EmMatrixLookAt in Eva/TransformMath).
static __forceinline void LookAtOf(EmMatrix* out, const EmVector* eye, const EmVector* at, const EmVector* up) {
    EmVector z = *at - *eye;
    float len = sqrtf((z.y * z.y + z.x * z.x) + z.z * z.z);
    if (len != 0.0f) {
        z.v = _mm_mul_ps(z.v, _mm_set1_ps(1.0f / len));
    }
    EmVector x;
    x.v = _mm_setr_ps(up->y * z.z - up->z * z.y,
                      up->z * z.x - up->x * z.z,
                      up->x * z.y - up->y * z.x,
                      up->w);
    float xlen = sqrtf((x.y * x.y + x.x * x.x) + x.z * x.z);
    if (xlen != 0.0f) {
        x.v = _mm_mul_ps(x.v, _mm_set1_ps(1.0f / xlen));
    }
    EmVector y;
    y.v = _mm_setr_ps(z.y * x.z - z.z * x.y,
                      z.z * x.x - z.x * x.z,
                      z.x * x.y - z.y * x.x,
                      z.w);
    out->r[0] = _mm_setr_ps(x.x, y.x, z.x, 0.0f);
    out->r[1] = _mm_setr_ps(x.y, y.y, z.y, 0.0f);
    out->r[2] = _mm_setr_ps(x.z, y.z, z.z, 0.0f);
    out->r[3] = _mm_setr_ps(-(x.y * eye->y + x.x * eye->x + x.z * eye->z),
                            -(y.y * eye->y + y.x * eye->x + y.z * eye->z),
                            -(z.y * eye->y + z.x * eye->x + z.z * eye->z),
                            1.0f);
}

static __declspec(noinline) void LookAtMatrix(EmMatrix* out, const EmVector* eye,
                                              const EmVector* at, const EmVector* up) {
    LookAtOf(out, eye, at, up);
}

// Left-handed perspective projection matrix (sub_18000f810; external definition
// is EmMatrixPerspective in Eva/TransformMath).
static __forceinline void PerspectiveOf(EmMatrix* out, float fov_y, float aspect,
                                        float near_clip, float far_clip) {
    *out = EmMathConst::mIdentity;
    float y_scale = 1.0f / tanf(fov_y * 0.5f);
    out->m[2][3] = 1.0f;
    out->m[3][3] = 0.0f;
    out->m[0][0] = y_scale / aspect;
    out->m[1][1] = y_scale;
    out->m[2][2] = far_clip / (far_clip - near_clip);
    out->m[3][2] = -(near_clip * far_clip) / (far_clip - near_clip);
}

static __declspec(noinline) void PerspectiveMatrix(EmMatrix* out, float fov_y, float aspect,
                                                   float near_clip, float far_clip) {
    PerspectiveOf(out, fov_y, aspect, near_clip, far_clip);
}

// Post-multiply by Z rotation from sine and cosine (sub_18000fa00; external
// definition is EmMatrixRotateZ in Eva/TransformMath).
static __forceinline void RotateZOf(EmMatrix* out, const EmMatrix* in, float s, float c) {
    EmMatrix rot = EmMathConst::mIdentity;
    rot.m[0][0] = c;
    rot.m[0][1] = s;
    rot.m[1][0] = -s;
    rot.m[1][1] = c;
    *out = *in * rot;
}

static __declspec(noinline) void RotateZMatrix(EmMatrix* out, const EmMatrix* in, float s, float c) {
    RotateZOf(out, in, s, c);
}

}  // namespace Eva
}  // namespace XG
