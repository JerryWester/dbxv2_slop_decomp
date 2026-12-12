#pragma once
#include "Eva/Skeleton.h"

// Quaternion and transform helpers with internal linkage, for the same reason as
// Eva/EmMatrixMath.h: retail callers keep pointers in volatile registers
// (rcx, r8-r11) across the calls. The external definitions are in
// Eva/TransformMath; identical copies fold when linking.

namespace XG {
namespace Eva {

// lhs = lhs * rhs (sub_180010840).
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

// parent = parent * local (sub_1800115e0).
static __declspec(noinline) Transform* ComposeTransform(Transform* parent, const Transform* local) {
    const EmVector& zero = EmMathConst::vZero;
    const EmVector& translate = local->translate;
    if (zero.x != translate.x || zero.y != translate.y || zero.z != translate.z || zero.w != translate.w) {
        EmVector scaled = translate * parent->scale;
        EmQuat position{_mm_setr_ps(scaled.x, scaled.y, scaled.z, 0.0f)};
        const EmVector& rotation = parent->rotate;
        EmQuat orientation{rotation.v};
        EmQuat conjugate{_mm_setr_ps(-rotation.x, -rotation.y, -rotation.z, rotation.w)};
        position = *QuatMultiply(&orientation, &position);
        parent->translate.v = _mm_add_ps(parent->translate.v, QuatMultiply(&position, &conjugate)->v);
    }

    const EmQuat& identity = EmMathConst::qIdentity;
    const EmVector& rotation = local->rotate;
    if (identity.x != rotation.x || identity.y != rotation.y ||
        identity.z != rotation.z || identity.w != rotation.w) {
        QuatMultiply(reinterpret_cast<EmQuat*>(&parent->rotate), reinterpret_cast<const EmQuat*>(&rotation));
    }
    parent->scale = parent->scale * local->scale;
    return parent;
}

inline Transform operator*(const Transform& parent, const Transform& local) {
    Transform r = parent;
    return *ComposeTransform(&r, &local);
}

}  // namespace Eva
}  // namespace XG
