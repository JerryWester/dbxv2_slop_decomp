#pragma once
#include <cfloat>
#include <cmath>
#include "Eva/EmMath.h"

// Quaternion helpers with internal linkage, for the same reason as
// Eva/EmMatrixMath.h: retail callers keep pointers in volatile registers
// (rcx, r8-r11) across the calls. The external definitions are in
// Eva/TransformMath; identical copies fold when linking.

namespace XG {
namespace Eva {

// Euler angles in radians (sub_180038120).
static __declspec(noinline) void QuatFromEuler(EmQuat* out, float x, float y, float z) {
    x *= 0.5f;
    const float sx = std::sin(x);
    const float cx = std::cos(x);
    y *= 0.5f;
    const float sy = std::sin(y);
    const float cy = std::cos(y);
    z *= 0.5f;
    const float sz = std::sin(z);
    const float cz = std::cos(z);

    const float sxsy = sy * sx;
    const float cxsy = sy * cx;
    const float cxcy = cy * cx;
    const float sxcy = cy * sx;
    const float qx = sxcy * cz - cxsy * sz;
    const float qy = cxsy * cz + sxcy * sz;
    const float qw = sxsy * sz + cxcy * cz;
    const float qz = cxcy * sz - sxsy * cz;
    out->v = _mm_setr_ps(qx, qy, qz, qw);
}

// lhs = lhs * rhs (sub_1800115e0).
static __declspec(noinline) EmQuat* QuatMultiply(EmQuat* lhs, const EmQuat* rhs) {
    const EmQuat& a = *lhs;
    const EmQuat& b = *rhs;

    const float x = (b.x * a.w + b.w * a.x + a.y * b.z) - a.z * b.y;
    const float y = (a.y * b.w + a.w * b.y + a.z * b.x) - a.x * b.z;
    const float z = (a.z * b.w + a.w * b.z + a.x * b.y) - a.y * b.x;
    const float w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
    lhs->v = _mm_setr_ps(x, y, z, w);
    return lhs;
}

// Rotation matrix of a quaternion, for row vectors (sub_1800117c0).
static __declspec(noinline) void QuatToMatrix(EmMatrix* out, const EmQuat* rotation) {
    const EmQuat& q = *rotation;

    const float x2 = q.x + q.x;
    const float y2 = q.y + q.y;
    const float z2 = q.z + q.z;
    const float xx = q.x * x2;
    const float yy = q.y * y2;
    const float zz = q.z * z2;
    const float xy = q.x * y2;
    const float xz = q.x * z2;
    const float yz = q.y * z2;
    const float wx = q.w * x2;
    const float wy = q.w * y2;
    const float wz = q.w * z2;

    out->m[0][3] = 0.0f;
    out->m[1][3] = 0.0f;
    out->m[2][3] = 0.0f;
    out->m[3][0] = 0.0f;
    out->m[3][1] = 0.0f;
    out->m[3][2] = 0.0f;
    out->m[3][3] = 1.0f;
    out->m[0][0] = 1.0f - (zz + yy);
    out->m[0][1] = xy + wz;
    out->m[1][0] = xy - wz;
    out->m[0][2] = xz - wy;
    out->m[2][0] = xz + wy;
    out->m[2][1] = yz - wx;
    out->m[1][1] = 1.0f - (zz + xx);
    out->m[1][2] = yz + wx;
    out->m[2][2] = 1.0f - (yy + xx);
}

// Rotation of a matrix (sub_18003bf70), by the largest of the trace and the
// diagonal elements.
static inline float MaxOf(float a, float b) { return a < b ? b : a; }

static __declspec(noinline) void MatrixToQuat(EmQuat* out, const EmMatrix* matrix) {
    const EmMatrix& m = *matrix;
    const float trace = m.m[0][0] + m.m[1][1] + m.m[2][2];
    if (trace >= 0.0f) {
        const float root = std::sqrt(trace + 1.0f);
        out->w = root * 0.5f;
        const float scale = 0.5f / root;
        out->x = (m.m[1][2] - m.m[2][1]) * scale;
        out->y = (m.m[2][0] - m.m[0][2]) * scale;
        out->z = (m.m[0][1] - m.m[1][0]) * scale;
        return;
    }
    const float largest = MaxOf(MaxOf(m.m[0][0], m.m[1][1]), m.m[2][2]);
    if (largest == m.m[0][0]) {
        const float root = std::sqrt(m.m[0][0] - (m.m[1][1] + m.m[2][2]) + 1.0f);
        out->x = root * 0.5f;
        const float scale = 0.5f / root;
        out->y = (m.m[1][0] + m.m[0][1]) * scale;
        out->z = (m.m[2][0] + m.m[0][2]) * scale;
        out->w = (m.m[1][2] - m.m[2][1]) * scale;
    } else if (largest == m.m[1][1]) {
        const float root = std::sqrt(m.m[1][1] - (m.m[2][2] + m.m[0][0]) + 1.0f);
        out->y = root * 0.5f;
        const float scale = 0.5f / root;
        out->z = (m.m[2][1] + m.m[1][2]) * scale;
        out->x = (m.m[1][0] + m.m[0][1]) * scale;
        out->w = (m.m[2][0] - m.m[0][2]) * scale;
    } else {
        const float root = std::sqrt(m.m[2][2] - (m.m[0][0] + m.m[1][1]) + 1.0f);
        out->z = root * 0.5f;
        const float scale = 0.5f / root;
        out->x = (m.m[2][0] + m.m[0][2]) * scale;
        out->y = (m.m[2][1] + m.m[1][2]) * scale;
        out->w = (m.m[0][1] - m.m[1][0]) * scale;
    }
}

// Spherical interpolation along the shorter arc (sub_180037e80, the external
// definition is QuatSlerp in Eva/TransformMath). The sign of a negative cosine
// is flipped through an integer xor on a float copy.
static __declspec(noinline) void QuatSlerp(EmVector* out, const EmVector* a, const EmVector* b, float t) {
    if (t <= 0.0f) {
        *out = *a;
        return;
    }
    if (t >= 1.0f) {
        *out = *b;
        return;
    }
    if (a->x == b->x && a->y == b->y && a->z == b->z && a->w == b->w) {
        *out = *a;
        return;
    }
    float cosine = a->x * b->x + a->y * b->y + a->z * b->z + a->w * b->w;
    float sign;
    if (cosine < 0.0f) {
        float negated = cosine;
        *reinterpret_cast<unsigned int*>(&negated) ^= 0x80000000;
        cosine = negated;
        sign = -1.0f;
    } else {
        sign = 1.0f;
    }
    float wa, wb;
    if (cosine < 1.0f - FLT_EPSILON) {
        const float angle = std::acos(cosine);
        const float inv = 1.0f / std::sqrt(1.0f - cosine * cosine);
        wb = std::sin(angle * t) * inv;
        wa = std::sin((1.0f - t) * angle) * inv;
    } else {
        wb = t;
        wa = 1.0f - t;
    }
    wb *= sign;
    out->v = _mm_setr_ps(b->x * wb + a->x * wa, b->y * wb + a->y * wa, b->z * wb + a->z * wa, b->w * wb + a->w * wa);
}

}  // namespace Eva
}  // namespace XG
