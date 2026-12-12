#pragma once
#include "Eva/EmQuatMath.h"
#include "Eva/Skeleton.h"

// Transform product with internal linkage; see Eva/EmMatrixMath.h for the reason.
// The external definition is in Eva/TransformMath.

namespace XG {
namespace Eva {

// parent = parent * local (sub_180010840).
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
