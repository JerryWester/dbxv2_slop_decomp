#include "Eva/SkeletonMotioner.h"
#include "Eva/Animation.h"
#include "Eva/EmMotion.h"
#include "Eva/MotionNodeHead.h"

namespace XG {
namespace Eva {

void QuatFromEuler(EmQuat* out, float x, float y, float z);

struct SkeletonMotionValue {
    unsigned int flags;
    Transform transform;
};

static_assert(sizeof(SkeletonMotionValue) == 0x40, "Skeleton motion value size");

int SkeletonAnimator::Visit(Skeleton* skeleton) {
    if (!m_animation)
        return 0;

    const auto* map = sub_1800adbb0(skeleton->m_node_map_manager, *m_animation->m_node_map->m_head);
    const auto count = skeleton->m_node_count;
    auto* local = skeleton->m_local_transforms;
    const auto* bind = skeleton->m_bind_transforms;
    const auto* flags = m_animation->m_node_flags;
    const auto* values = static_cast<const Transform*>(m_animation->m_data);
    for (unsigned int i = 0; i < count; ++i) {
        const int node = map->Map(i);
        if (node >= 0) {
            const auto mask = flags[node];
            const auto* value = &values[node];
            const auto* fallback = &bind[i];
            local[i].translate = (mask & 1 ? value : fallback)->translate;
            local[i].rotate = (mask & 2 ? value : fallback)->rotate;
            local[i].scale = (mask & 4 ? value : fallback)->scale;
        }
    }
    return 0;
}

SkeletonMotioner::SkeletonMotioner(const EmMotion* motion)
    : m_motion(motion), m_values(nullptr), m_skeleton(nullptr), m_core(nullptr),
      m_nodes(nullptr), m_bind(nullptr), m_local(nullptr), m_node_map(nullptr) {}

SkeletonMotioner& SkeletonMotioner::operator=(SkeletonMotioner&& other) {
    m_motion = other.m_motion;
    m_values = other.m_values;
    m_skeleton = other.m_skeleton;
    m_core = other.m_core;
    m_nodes = other.m_nodes;
    m_bind = other.m_bind;
    m_local = other.m_local;
    m_node_map = other.m_node_map;
    return *this;
}

int SkeletonMotioner::Visit(Skeleton* skeleton) {
    const auto* motion = m_motion;
    if (!motion)
        return 0;
    m_values = reinterpret_cast<const SkeletonMotionValue*>(motion->m_values->data);
    m_skeleton = skeleton;
    if (!skeleton)
        return 0;
    const auto* core = skeleton->m_core;
    m_core = core;
    if (!core)
        return 0;
    m_nodes = core->m_nodes;
    if (!m_nodes)
        return 0;
    m_bind = core->m_bind_transforms;
    if (!m_bind)
        return 0;
    m_local = skeleton->m_local_transforms;
    if (!m_local)
        return 0;

    const MaterialMotionNodeHead head(motion->m_node_head);
    m_node_map = sub_1800adbb0(skeleton->m_node_map_manager, head);
    const auto count = m_skeleton->m_node_count;
    for (unsigned int i = 0; i < count; ++i)
        CalcNodeTransform(i);
    return 0;
}

__declspec(noinline) void SkeletonMotioner::CalcNodeTransform(int index) {
    unsigned int flags = 0;
    const SkeletonMotionValue* value = nullptr;
    if (m_values) {
        const int node = m_node_map->Map(index);
        if (node >= 0) {
            value = &m_values[node];
            if (value)
                flags = value->flags;
        }
    }

    const auto& bind = m_bind[index];
    auto& local = m_local[index];
    if (flags & 0x10001) local.translate = value->transform.translate;
    else local.translate = bind.translate;
    if (flags & 0x20002) {
        constexpr float radians_per_degree = 3.14159265358979323846f / 180.0f;
        const auto radians = _mm_mul_ps(_mm_set1_ps(radians_per_degree), value->transform.rotate.v);
        const auto x = _mm_cvtss_f32(radians);
        const auto z = _mm_cvtss_f32(_mm_shuffle_ps(radians, radians, 0xaa));
        const auto y = _mm_cvtss_f32(_mm_shuffle_ps(radians, radians, 0x55));
        QuatFromEuler(reinterpret_cast<EmQuat*>(&local.rotate), x, y, z);
    } else {
        local.rotate = bind.rotate;
    }
    if (flags & 0x40004) local.scale = value->transform.scale;
    else local.scale = bind.scale;
}

}  // namespace Eva
}  // namespace XG
