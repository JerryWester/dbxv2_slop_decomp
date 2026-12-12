#include "Eva/Skeleton.h"
#include <cmath>

namespace XG {
namespace Eva {

void EmQuat::FromEuler(float x, float y, float z) {
    x *= 0.5f;
    const float sx = std::sin(x);
    const float cx = std::cos(x);
    y *= 0.5f;
    const float sy = std::sin(y);
    const float cy = std::cos(y);
    z *= 0.5f;
    const float sz = std::sin(z);
    const float cz = std::cos(z);
    v = _mm_setr_ps(cy * sx * cz - sy * cx * sz,
                    sy * cx * cz + cy * sx * sz,
                    cy * cx * sz - sy * sx * cz,
                    cy * cx * cz + sy * sx * sz);
}

EmMatrix& EmMatrix::operator*=(const EmMatrix& rhs) {
    const __m128 x = rhs.r[0], y = rhs.r[1], z = rhs.r[2], w = rhs.r[3];
    r[0] = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(m[0][0]), x), _mm_mul_ps(_mm_set1_ps(m[0][1]), y)),
                      _mm_add_ps(_mm_mul_ps(_mm_set1_ps(m[0][2]), z), _mm_mul_ps(_mm_set1_ps(m[0][3]), w)));
    r[1] = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(m[1][0]), x), _mm_mul_ps(_mm_set1_ps(m[1][1]), y)),
                      _mm_add_ps(_mm_mul_ps(_mm_set1_ps(m[1][2]), z), _mm_mul_ps(_mm_set1_ps(m[1][3]), w)));
    r[2] = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(m[2][0]), x), _mm_mul_ps(_mm_set1_ps(m[2][1]), y)),
                      _mm_add_ps(_mm_mul_ps(_mm_set1_ps(m[2][2]), z), _mm_mul_ps(_mm_set1_ps(m[2][3]), w)));
    r[3] = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(m[3][0]), x), _mm_mul_ps(_mm_set1_ps(m[3][1]), y)),
                      _mm_add_ps(_mm_mul_ps(_mm_set1_ps(m[3][2]), z), _mm_mul_ps(_mm_set1_ps(m[3][3]), w)));
    return *this;
}

EmQuat& EmQuat::operator*=(const EmQuat& b) {
    const float x_ = x * b.w + w * b.x + y * b.z - z * b.y;
    const float y_ = y * b.w + w * b.y + z * b.x - x * b.z;
    const float z_ = z * b.w + w * b.z + x * b.y - y * b.x;
    const float w_ = w * b.w - x * b.x - y * b.y - z * b.z;
    v = _mm_setr_ps(x_, y_, z_, w_);
    return *this;
}

// The same product with internal linkage, for ComposeTransform: retail keeps
// both arguments in r8/r9 across the calls (see Eva/EmQuatMath.h).
static __declspec(noinline) EmQuat* QuatMultiply(EmQuat* lhs, const EmQuat* rhs) {
    const EmQuat& a = *lhs;
    const EmQuat& b = *rhs;
    const float x = a.x * b.w + a.w * b.x + a.y * b.z - a.z * b.y;
    const float y = a.y * b.w + a.w * b.y + a.z * b.x - a.x * b.z;
    const float z = a.z * b.w + a.w * b.z + a.x * b.y - a.y * b.x;
    const float w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
    lhs->v = _mm_setr_ps(x, y, z, w);
    return lhs;
}

void QuatToMatrix(EmMatrix* out, const EmQuat* rotation) {
    const EmQuat& q = *rotation;

    const float x2 = q.x * 2.0f;
    const float y2 = q.y * 2.0f;
    const float z2 = q.z * 2.0f;
    const float wx = q.w * x2;
    const float xx = q.x * x2;
    const float yy = q.y * y2;
    const float wy = y2 * q.w;
    const float wz = q.w * z2;
    const float xy = y2 * q.x;
    const float zz = z2 * q.z;
    const float xz = q.x * z2;
    const float yz = q.y * z2;

    // XG transforms use row vectors.
    out->m[0][3] = 0.0f;
    out->m[1][3] = 0.0f;
    out->m[2][3] = 0.0f;
    out->m[3][0] = 0.0f;
    out->m[3][1] = 0.0f;
    out->m[3][2] = 0.0f;
    out->m[3][3] = 1.0f;
    out->m[0][0] = 1.0f - (yy + zz);
    out->m[0][1] = xy + wz;
    out->m[1][0] = xy - wz;
    out->m[0][2] = xz - wy;
    out->m[1][1] = 1.0f - (zz + xx);
    out->m[1][2] = yz + wx;
    out->m[2][2] = 1.0f - (yy + xx);
    out->m[2][0] = wy + xz;
    out->m[2][1] = yz - wx;
}

static inline bool Differs(const EmVector& a, const EmVector& b) {
    return a.x != b.x || a.y != b.y || a.z != b.z || a.w != b.w;
}

static inline bool Differs(const EmQuat& a, const EmQuat& b) {
    return a.x != b.x || a.y != b.y || a.z != b.z || a.w != b.w;
}

static inline EmVector MulVector(EmVector a, EmVector b) {
    EmVector r;
    r.v = _mm_mul_ps(a.v, b.v);
    return r;
}

static inline EmVector AddVector(EmVector a, EmVector b) {
    EmVector r;
    r.v = _mm_add_ps(a.v, b.v);
    return r;
}

static inline EmVector SubVector(EmVector a, EmVector b) {
    EmVector r;
    r.v = _mm_sub_ps(a.v, b.v);
    return r;
}

static inline EmVector SplatVector(float f) {
    EmVector r;
    r.v = _mm_set1_ps(f);
    return r;
}

Transform& Transform::operator*=(const Transform& local) {
    if (Differs(local.translate, EmMathConst::vZero)) {
        const EmVector scaled = MulVector(local.translate, scale);
        EmQuat position;
        position.v = _mm_setr_ps(scaled.x, scaled.y, scaled.z, 0.0f);
        EmQuat conjugate;
        conjugate.v = _mm_setr_ps(-rotate.x, -rotate.y, -rotate.z, rotate.w);
        EmVector orientation = rotate;
        position = *QuatMultiply(reinterpret_cast<EmQuat*>(&orientation), &position);
        position = *QuatMultiply(&position, &conjugate);
        translate = AddVector(translate, reinterpret_cast<const EmVector&>(position));
    }
    const EmQuat& local_rotation = reinterpret_cast<const EmQuat&>(local.rotate);
    if (Differs(local_rotation, EmMathConst::qIdentity)) {
        QuatMultiply(reinterpret_cast<EmQuat*>(&rotate), &local_rotation);
    }
    scale = MulVector(local.scale, scale);
    return *this;
}

// Rotation of a matrix (sub_18003bf70), by the largest of the trace and the
// diagonal elements.
static inline float MaxOf(float a, float b) { return a < b ? b : a; }

void MatrixToQuat(EmQuat* out, const EmMatrix* matrix) {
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

// Rotation about a unit axis from the angle's sine and cosine (sub_18003c140).
void MatrixRotationAxis(EmMatrix* out, const EmVector* axis, float s, float c) {
    const EmVector yzx(axis->y, axis->z, axis->x, 0.0f);
    const EmVector zxy(axis->z, axis->x, axis->y, 0.0f);
    const EmVector sine = SplatVector(s), cosine = SplatVector(c), t = SplatVector(1.0f - c);
    const EmVector products = MulVector(MulVector(t, yzx), zxy);
    const EmVector unit = *axis;
    const EmVector scaled = MulVector(unit, t);
    const EmVector r0 = AddVector(MulVector(*axis, scaled), cosine);
    const EmVector r1 = AddVector(MulVector(*axis, sine), products);
    EmVector r2 = SubVector(MulVector(*axis, sine), products);
    r2 = EmVector(-r2.x, -r2.y, -r2.z, -r2.w);
    out->r[0] = _mm_setr_ps(r0.x, r1.z, r2.y, 0.0f);
    out->r[1] = _mm_setr_ps(r2.z, r0.y, r1.x, 0.0f);
    out->r[2] = _mm_setr_ps(r1.y, r2.x, r0.z, 0.0f);
    out->r[3] = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
}

}  // namespace Eva
}  // namespace XG
