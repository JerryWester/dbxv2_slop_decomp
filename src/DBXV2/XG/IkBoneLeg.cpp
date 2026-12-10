#include "XG/Heap.h"
#include "XG/IkBone.h"
#include "Eva/Skeleton.h"

namespace XG {

IkBoneLeg::IkBoneLeg() {
    m_kind = 0;
    m_auxiliary_node = -1;
    m_auxiliary_offset = 0.0f;
}

float IkBoneLeg::vf01(void* context, unsigned int mode, unsigned int lower,
                      unsigned int upper, const Eva::Skeleton* skeleton,
                      const Eva::EmMatrix& matrix, unsigned int* hit, float weight) {
    if (m_auxiliary_node != -1) {
        const int node = m_auxiliary_node;
        const float offset = m_auxiliary_offset;
        const Eva::EmVector end = skeleton->GetNodeGlobalMatrix(m_end_node).Row(3);
        Eva::EmVector target;
        target.v = end.v;
        __m128 delta = _mm_sub_ps(skeleton->GetNodeGlobalMatrix(node).Row(3).v, end.v);
        BuildTarget(skeleton, matrix, target, weight);
        Eva::EmVector auxiliary;
        auxiliary.v = _mm_add_ps(delta, target.v);
        return ResolveHeight(context, mode, lower, upper, target, hit, &auxiliary, offset);
    } else {
        Eva::EmVector target;
        BuildTarget(skeleton, matrix, target, weight);
        return ResolveHeight(context, mode, lower, upper, target, hit, nullptr, 0.0f);
    }
}

void IkBoneLeg::vf02(void* context, unsigned int mode, unsigned int lower,
                     unsigned int upper, const Eva::Skeleton* skeleton,
                     const Eva::EmMatrix& matrix, Eva::EmVector& target,
                     unsigned int* hit, float weight) {
    if (m_auxiliary_node != -1) {
        const int node = m_auxiliary_node;
        const float offset = m_auxiliary_offset;
        target = skeleton->GetNodeGlobalMatrix(m_end_node).Row(3);
        Eva::EmVector auxiliary;
        auxiliary.v = _mm_sub_ps(skeleton->GetNodeGlobalMatrix(node).Row(3).v, target.v);
        BuildTarget(skeleton, matrix, target, weight);
        auxiliary.v = _mm_add_ps(auxiliary.v, target.v);
        target.y = ResolveHeight(context, mode, lower, upper, target, hit, &auxiliary, offset);
    } else {
        BuildTarget(skeleton, matrix, target, weight);
        target.y = ResolveHeight(context, mode, lower, upper, target, hit, nullptr, 0.0f);
    }
}

}  // namespace XG
