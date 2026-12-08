#include "XG/Heap.h"
#include "Eva/Skeleton.h"
#include "Eva/Model.h"
#include "Eva/ModelGeometry.h"
#include "Eva/ModelGeometryGroup.h"
#include "Eva/ModelMeshGroup.h"

#include <cstdint>
#include <cstring>
#include <new>

namespace XG {
namespace Eva {

Transform* ComposeTransform(Transform* parent, const Transform* local);
void QuatToMatrix(EmMatrix* out, const EmQuat* rotation);
EmMatrix* MultiplyMatrix(EmMatrix* dst, const EmMatrix* src);

class SkeletonNodeHead : public NodeHead {
public:
    explicit SkeletonNodeHead(const SkeletonCore* core) : m_core(core), m_base_node_index(core->m_base_node_index) {}

    unsigned int GetNodeNum() const override;
    const char* GetNodeName(unsigned int index) const override;
    int GetBaseNodeIndex() const override { return m_base_node_index; }
    void SetBaseNodeIndex(int index) override { m_base_node_index = index; }
    const Transform* GetBindTransforms() const override;
    unsigned int GetCRC32() const override;
    unsigned int GetAdler32() const override;
    unsigned long long GetAlignment() const override { return 8; }
    unsigned long long GetSize() const override { return sizeof(SkeletonNodeHead); }
    NodeHead* Clone(void* storage) const override;

private:
    const SkeletonCore* m_core;
    int m_base_node_index;
};

unsigned int SkeletonNodeHead::GetNodeNum() const { return m_core->m_node_count; }

const char* SkeletonNodeHead::GetNodeName(unsigned int index) const {
    return index < m_core->m_node_count ? m_core->m_node_names[index] : nullptr;
}

const Transform* SkeletonNodeHead::GetBindTransforms() const { return m_core->m_bind_transforms; }
unsigned int SkeletonNodeHead::GetCRC32() const { return m_core->m_crc32; }
unsigned int SkeletonNodeHead::GetAdler32() const { return m_core->m_adler32; }

NodeHead* SkeletonNodeHead::Clone(void* storage) const {
    return storage ? ::new (storage) SkeletonNodeHead(m_core) : nullptr;
}

// SkeletonSocket

const char* SkeletonSocket::GetSocketName() const { return m_name; }
int SkeletonSocket::GetSocketIndex() const { return m_index; }
void SkeletonSocket::SetSocketIndex(int index) { m_index = index; }
const Transform& SkeletonSocket::GetSocketBindTransform() const { return m_bind; }
const Transform& SkeletonSocket::GetSocketLocalTransform() const { return m_local; }
void SkeletonSocket::ResetSocketLocalTransform() { m_local = m_bind; }
const Transform& SkeletonSocket::GetSocketGlobalTransform() const { return m_global; }

// SkeletonCore

const Node& SkeletonCore::GetNode(unsigned int index) const { return m_nodes[index]; }

const char* SkeletonCore::GetNodeName(unsigned int index) const {
    return index < m_node_count ? m_node_names[index] : 0;
}

const Transform& SkeletonCore::GetNodeBindTransform(unsigned int index) const { return m_bind_transforms[index]; }
const EmMatrix& SkeletonCore::GetOffsetMatrix(unsigned int index) const { return m_offset_matrices[index]; }
unsigned int SkeletonCore::GetMirrorNum() const { return m_mirror ? m_node_count : 0; }
unsigned int SkeletonCore::GetCRC32() const { return m_crc32; }
unsigned int SkeletonCore::GetAdler32() const { return m_adler32; }

// Skeleton

namespace {
inline const Transform* getCoreBindTransforms(const SkeletonCore* core) {
    return core ? core->m_bind_transforms : 0;
}

template<class T>
T* placeArray(std::uintptr_t& address, std::size_t count) {
    address = (address + alignof(T) - 1) & ~std::uintptr_t(alignof(T) - 1);
    auto* array = ::new (reinterpret_cast<void*>(address)) T[count];
    address += count * sizeof(T);
    return array;
}
}  // namespace

Skeleton::Skeleton(SkeletonCore* core)
    : m_core(core), m_base_node_index(-1), m_node_count(0), m_bind_transforms(nullptr),
      m_local_transforms(nullptr), m_global_transforms(nullptr), m_global_matrices(nullptr),
      m_skin_matrices(nullptr), m_node_map_manager(nullptr), m_socket_manager(nullptr) {
    if (!core)
        return;

    auto address = reinterpret_cast<std::uintptr_t>(this + 1);
    m_base_node_index = core->m_base_node_index;
    m_node_count = core->m_node_count;
    if (m_node_count) {
        const auto count = static_cast<std::size_t>(m_node_count) + 1;
        // Each pose array reserves index -1 for the identity transform of a root's parent.
        m_bind_transforms = placeArray<Transform>(address, count) + 1;
        m_local_transforms = placeArray<Transform>(address, count) + 1;
        m_global_transforms = placeArray<Transform>(address, count) + 1;
        EmVector rotation;
        rotation.v = EmMathConst::qIdentity.v;
        const Transform identity{EmMathConst::vW, rotation, EmMathConst::vOne};
        m_bind_transforms[-1] = identity;
        ResetNodeBindTransforms();
        m_local_transforms[-1] = m_bind_transforms[-1];
        ResetNodeLocalTransforms();
        m_global_transforms[-1] = m_bind_transforms[-1];
        CalcNodeGlobalTransforms();
        SolveMerges();

        m_global_matrices = placeArray<EmMatrix>(address, count) + 1;
        m_global_matrices[-1] = EmMathConst::mIdentity;
        CalcNodeGlobalMatrices();
        if (core->m_offset_matrices) {
            m_skin_matrices = placeArray<EmMatrix>(address, m_node_count);
            UpdateEffectiveNodes();
            CalcNodeSkinMatrices(1);
        }
    }

    const SkeletonNodeHead head(core);
    address = (address + 15) & ~std::uintptr_t(15);
    m_node_map_manager = sub_1800ada50(reinterpret_cast<void*>(address), head);
    address += sub_1800add10(head);
    address = (address + 15) & ~std::uintptr_t(15);
    m_socket_manager = ::new (reinterpret_cast<void*>(address)) SkeletonSocketManager(this);
}

const Node* Skeleton::GetNodes() const { return m_core ? m_core->m_nodes : 0; }
const Node& Skeleton::GetNode(unsigned int index) const { return GetNodes()[index]; }

const char* Skeleton::GetNodeName(unsigned int index) const {
    return m_core ? m_core->GetNodeName(index) : 0;
}

int Skeleton::FindNodeIndex(const char* name) const {
    return m_core ? m_core->FindNodeIndex(name) : -1;
}

void Skeleton::SetBaseNodeIndex(int index) {
    m_base_node_index = index;
    m_node_map_manager->m_head->SetBaseNodeIndex(index);
}

const Transform& Skeleton::GetNodeLocalTransform(unsigned int index) const { return m_local_transforms[index]; }
const Transform& Skeleton::GetNodeGlobalTransform(unsigned int index) const { return m_global_transforms[index]; }
const EmMatrix& Skeleton::GetNodeGlobalMatrix(unsigned int index) const { return m_global_matrices[index]; }
const EmMatrix& Skeleton::GetNodeSkinMatrix(unsigned int index) const { return m_skin_matrices[index]; }
const NodeMapManager& Skeleton::GetNodeMapManager() const { return *m_node_map_manager; }
const SkeletonSocketManager& Skeleton::GetSocketManager() const { return *m_socket_manager; }
const NodeHead& Skeleton::GetNodeHead() const { return *m_node_map_manager->m_head; }

void Skeleton::ResetNodeBindTransforms() {
    const Transform* bind = getCoreBindTransforms(m_core);
    if (bind) memcpy(m_bind_transforms, bind, m_node_count * sizeof(Transform));
}

void Skeleton::ResetNodeLocalTransforms() {
    memcpy(m_local_transforms, m_bind_transforms, m_node_count * sizeof(Transform));
}

__declspec(noinline) void Skeleton::CalcNodeGlobalTransforms() {
    const auto* nodes = GetNodes();
    if (!nodes)
        return;

    const unsigned int count = m_node_count;
    for (unsigned int i = 0; i < count; ++i) {
        Transform parent = m_global_transforms[nodes[i].parent];
        m_global_transforms[i] = *ComposeTransform(&parent, &m_local_transforms[i]);
    }
}

void Skeleton::CalcNodeGlobalTransformsPartial(unsigned int index) {
    for (;;) {
        const auto& node = m_core->m_nodes[index];
        Transform parent = m_global_transforms[node.parent];
        m_global_transforms[index] = *ComposeTransform(&parent, &m_local_transforms[index]);
        if (node.child > 0)
            CalcNodeGlobalTransformsPartial(node.child);
        if (node.sibling <= 0)
            return;
        index = node.sibling;
    }
}

__declspec(noinline) void Skeleton::CalcNodeGlobalMatrices() {
    const unsigned int count = m_node_count;
    for (unsigned int i = 0; i < count; ++i) {
        const Transform& global = m_global_transforms[i];
        EmMatrix& matrix = m_global_matrices[i];
        QuatToMatrix(&matrix, reinterpret_cast<const EmQuat*>(&global.rotate));
        matrix.r[0] = _mm_mul_ps(_mm_set1_ps(global.scale.x), matrix.r[0]);
        matrix.r[1] = _mm_mul_ps(_mm_set1_ps(global.scale.y), matrix.r[1]);
        matrix.r[2] = _mm_mul_ps(_mm_set1_ps(global.scale.z), matrix.r[2]);
        matrix.r[3] = global.translate.v;
    }
}

__declspec(noinline) void Skeleton::CalcNodeSkinMatrices(int all_nodes) {
    const auto* offsets = m_core->m_offset_matrices;
    if (!offsets)
        return;

    const unsigned int count = m_node_count;
    for (unsigned int i = 0; i < count; ++i) {
        if (all_nodes || m_effective_nodes[i]) {
            EmMatrix offset = offsets[i];
            const EmMatrix* matrix = MultiplyMatrix(&offset, &m_global_matrices[i]);
            __m128 x = matrix->r[0], y = matrix->r[1], z = matrix->r[2], w = matrix->r[3];
            _MM_TRANSPOSE4_PS(x, y, z, w);
            m_skin_matrices[i].r[0] = x;
            m_skin_matrices[i].r[1] = y;
            m_skin_matrices[i].r[2] = z;
            m_skin_matrices[i].r[3] = w;
        }
    }
}

__declspec(noinline) int Skeleton::MarkEffectiveNodes(const ModelGeometryGroup* group,
                                                       std::vector<unsigned char>** nodes) {
    const std::size_t geometry_count = group->m_geometry_count;
    for (std::size_t i = 0; i < geometry_count; ++i) {
        const auto* geometry = group->m_geometries[i];
        if (!geometry)
            continue;
        const std::size_t group_count = geometry->mesh_group_count;
        for (std::size_t j = 0; j < group_count; ++j) {
            const auto* mesh_group = geometry->mesh_groups[j];
            if (!mesh_group)
                continue;
            const std::size_t mesh_count = mesh_group->mesh_count;
            for (std::size_t k = 0; k < mesh_count; ++k) {
                const auto* mesh = mesh_group->meshes[k];
                if (!mesh)
                    continue;
                for (unsigned int l = 0; l < mesh->node_count; ++l) {
                    const int index = mesh->node_indices[l];
                    if (index >= 0 && static_cast<std::size_t>(index) < (*nodes)->size())
                        (*nodes)->at(index) = 1;
                }
            }
        }
    }
    return 1;
}

__declspec(noinline) void Skeleton::UpdateEffectiveNodes() {
    m_effective_nodes.clear();
    m_effective_nodes.resize(m_node_count, 0);
    if (!m_skin_matrices)
        return;

    auto* nodes = &m_effective_nodes;
    for (const auto& entry : m_models) {
        const auto* model = entry.second.model;
        if (!model)
            continue;
        const std::size_t count = model->m_group_count;
        for (std::size_t i = 0; i < count; ++i) {
            auto* group = model->m_groups[i];
            if (group && !MarkEffectiveNodes(group, &nodes))
                break;
        }
    }
}

int Skeleton::HasModel(unsigned int slot) const { return m_models.count(slot) != 0; }

const Model* Skeleton::GetModel(unsigned int slot) const {
    std::map<unsigned int, ModelEntry>::const_iterator it = m_models.find(slot);
    return m_models.end() != it ? it->second.model : 0;
}

void Skeleton::SolveMerges() {
    if (!m_core) return;
    const ESK_SOLVER_MERGE* merges = m_core->m_merges;
    if (!merges) return;
    unsigned int count = m_core->m_merge_count;
    for (unsigned int i = 0; i < count; i++) SolveMerge(merges[i]);
}

}  // namespace Eva
}  // namespace XG
