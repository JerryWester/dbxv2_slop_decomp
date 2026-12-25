#include "Eva/EmMatrixMath.h"
#include "Eva/Skeleton.h"
#include <cfloat>
#include <cmath>

namespace XG {
namespace Eva {

// Euler angles in radians of a quaternion, normalised first (sub_180037bf0):
// y from the [0][2] element of its rotation matrix, z from [0][0] and [0][1],
// x from the remaining row elements rotated back by z. Partial: the normalised
// copy is stored with movdqa in retail (movaps here), and the products are
// scheduled differently.
void QuatToEuler(const EmQuat* q, float* x, float* y, float* z) {
    EmVector n;
    const float length2 = q->x * q->x + q->y * q->y + q->z * q->z + q->w * q->w;
    if (length2 == 0.0f) {
        n.v = EmMathConst::qIdentity.v;
    } else {
        n.v = _mm_div_ps(q->v, _mm_set1_ps(std::sqrt(length2)));
    }
    const float xz = n.x * n.z, wx = n.w * n.x, xx = n.x * n.x, xy = n.x * n.y;
    const float zz = n.z * n.z, yz = n.y * n.z, wy = n.w * n.y, yy = n.y * n.y, wz = n.w * n.z;
    const float m00 = 1.0f - (2.0f * yy + 2.0f * zz);
    const float m01 = 2.0f * wz + 2.0f * xy;
    const float m02 = 2.0f * (xz - wy);
    const float c = 1.0f - m02 * m02;
    *y = std::atan2(-m02, c > 0.0f ? std::sqrt(c) : 0.0f);
    float cz = 1.0f, sz = 0.0f;
    const float length = std::sqrt(m01 * m01 + m00 * m00);
    if (length != 0.0f) {
        sz = m01 / length;
        cz = m00 / length;
    }
    const float m10 = 2.0f * (xy - wz);
    const float m11 = 1.0f - (2.0f * xx + 2.0f * zz);
    const float m20 = 2.0f * wy + 2.0f * xz;
    const float m21 = 2.0f * (yz - wx);
    *x = std::atan2(m20 * sz - m21 * cz, m11 * cz - m10 * sz);
    *z = std::atan2(sz, cz);
}

static inline float negateFloat(float value) {
    float result = value;
    *reinterpret_cast<unsigned int*>(&result) ^= 0x80000000;
    return result;
}

// Spherical interpolation from a to b along the shorter arc (sub_180037e80),
// linear when they are nearly parallel.
void QuatSlerp(EmVector* out, const EmVector* a, const EmVector* b, float t) {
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
        cosine = negateFloat(cosine);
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

// sub_18000fab0. Scales a vector to length 1; one of length 0 stays as it is.
void Normalize3(EmVector* v) {
    const float x = v->x, y = v->y, z = v->z;
    const float length = std::sqrt(x * x + y * y + z * z);
    if (length != 0.0f) v->v = _mm_mul_ps(_mm_set1_ps(1.0f / length), v->v);
}

// sub_180041890. Unexported; the inverse below calls the internal copy from
// Eva/EmMatrixMath.h, as retail keeps its pointers in rdx and r8 across the call.
float EmMatrixDeterminant(const EmMatrix* m) {
    return DeterminantOf(*m);
}

// sub_180041aa0, unexported (EmObject, EmShaderContext and the WIT shader driver).
void EmMatrixInverse(EmMatrix* out, const EmMatrix* in) {
    InverseOf(out, *in, MatrixDeterminant(in));
}

// sub_18000fb00, unexported (EmCamera, EmShaderContext).
void EmMatrixLookAt(EmMatrix* out, const EmVector* eye, const EmVector* at, const EmVector* up) {
    LookAtOf(out, eye, at, up);
}

// sub_18000f810, unexported (EmCamera, EmShaderContext).
void EmMatrixPerspective(EmMatrix* out, float fov_y, float aspect, float near_clip, float far_clip) {
    PerspectiveOf(out, fov_y, aspect, near_clip, far_clip);
}

// sub_18000fa00, unexported (EmCamera).
void EmMatrixRotateZ(EmMatrix* out, const EmMatrix* in, float s, float c) {
    RotateZOf(out, in, s, c);
}

// GUESS: a setter that takes the elements. The arguments give retail's load order,
// from [3][3] down to [0][0].
static inline void SetMatrix(EmMatrix* out, float m00, float m01, float m02, float m03, float m10, float m11,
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

// sub_180031440, unexported (EmMaterial and the shader drivers). They call the
// internal copy in Eva/EmMatrixMath.h.
void EmMatrixTransposeRotation(EmMatrix* out, const EmMatrix* in) {
    SetMatrix(out, in->m[0][0], in->m[1][0], in->m[2][0], in->m[0][3], in->m[0][1], in->m[1][1], in->m[2][1],
              in->m[1][3], in->m[0][2], in->m[1][2], in->m[2][2], in->m[2][3], in->m[3][0], in->m[3][1], in->m[3][2],
              in->m[3][3]);
}

// sub_1800726c0, unexported (the eye position drivers). They call the internal copy
// in Eva/EmMatrixMath.h.
void EmMatrixInverseRigid(EmMatrix* m) {
    TransposeRotation(m, m);
    EmVector t = m->Row(3);
    float x = -(t.x * m->m[0][0] + t.y * m->m[1][0] + t.z * m->m[2][0]);
    float y = -(t.x * m->m[0][1] + t.y * m->m[1][1] + t.z * m->m[2][1]);
    float z = -(t.x * m->m[0][2] + t.y * m->m[1][2] + t.z * m->m[2][2]);
    m->m[3][0] = x;
    m->m[3][1] = y;
    m->m[3][2] = z;
}

}  // namespace Eva
}  // namespace XG
