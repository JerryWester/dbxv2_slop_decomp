#pragma once

#include "XG/Api.h"

namespace XG {
namespace Eva {

class Animation;
class EmMotion;
class INodeMap;
class Skeleton;
class SkeletonCore;
struct Node;
struct SkeletonMotionValue;
struct Transform;

class XGCORE_API SkeletonAnimator {
public:
#ifdef XGCORE_EXPORTS
    explicit SkeletonAnimator(const Animation* animation) : m_animation(animation) {}
#else
    explicit SkeletonAnimator(const Animation* animation);  // DBXV2 imports it
#endif
    int Visit(Skeleton* skeleton);
#ifndef XGCORE_EXPORTS
    int Visit(void* part);  // DBXV2 imports it, for everything below the skeleton
#endif

private:
    const Animation* m_animation;
};

class XGCORE_API SkeletonMotioner {
public:
    explicit SkeletonMotioner(const EmMotion* motion);
    SkeletonMotioner& operator=(const SkeletonMotioner&) = default;
    SkeletonMotioner& operator=(SkeletonMotioner&& other);
    int Visit(Skeleton* skeleton);
#ifndef XGCORE_EXPORTS
    int Visit(void* part);  // DBXV2 imports it, for everything below the skeleton
#endif

private:
    void CalcNodeTransform(int index);

    const EmMotion* m_motion;
    const SkeletonMotionValue* m_values;
    Skeleton* m_skeleton;
    const SkeletonCore* m_core;
    const Node* m_nodes;
    const Transform* m_bind;
    Transform* m_local;
    const INodeMap* m_node_map;
};

static_assert(sizeof(SkeletonMotioner) == 0x40, "Skeleton motion visitor size");

}  // namespace Eva
}  // namespace XG
