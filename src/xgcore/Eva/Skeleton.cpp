#include "XG/Heap.h"
#include "Eva/EmMatrixMath.h"
#include "Eva/EmTransformMath.h"
#include "Eva/Skeleton.h"
#include "Eva/SkeletonCoreStore.h"
#include "Eva/SkeletonRenderer.h"
#include "Eva/Model.h"
#include "Eva/ModelGeometry.h"
#include "Eva/ModelGeometryCore.h"
#include "Eva/ModelGeometryGroup.h"
#include "Eva/ModelMeshCore.h"
#include "Eva/ModelMeshGroup.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <memory>
#include <new>

struct SkeletonStorage {
    std::size_t size;
};

inline void* operator new(std::size_t, SkeletonStorage storage) noexcept {
    return xgHeapAlloc(storage.size, 16);
}

inline void operator delete(void* address, SkeletonStorage) noexcept {
    xgHeapFree(address);
}

namespace XG {
namespace Eva {

class SkeletonNodeHead : public NodeHead {
public:
    explicit SkeletonNodeHead(const SkeletonCore* core) : m_core(core), m_base_node_index(core->m_base_node_index) {}
    virtual ~SkeletonNodeHead() = default;
    // The caller owns this placement storage.
    static void* operator new(std::size_t, void* storage) { return storage; }
    static void operator delete(void*) {}
    static void operator delete(void*, void*) {}
    void Release() override { delete this; }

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
    return new (storage) SkeletonNodeHead(m_core);
}

SkeletonNodeMap::SkeletonNodeMap(const Node* nodes, unsigned int count, unsigned int root)
    : m_nodes(nodes), m_count(0), m_storage(nullptr), m_old_to_new(nullptr), m_new_to_old(nullptr) {
    if (root >= count)
        return;

    const auto stride = static_cast<std::size_t>(count) + 1;
    m_storage = static_cast<short*>(xgHeapAlloc(2 * stride * sizeof(short), 16));
    if (!m_storage)
        return;

    std::fill_n(m_storage, 2 * stride, static_cast<short>(-1));
    m_old_to_new = m_storage + 1;
    m_new_to_old = m_storage + stride + 1;
    AddSubtree(root);
}

SkeletonNodeMap::~SkeletonNodeMap() {
    if (m_storage) {
        xgHeapFree(m_storage);
        m_storage = nullptr;
    }
}

__declspec(noinline) void SkeletonNodeMap::AddSubtree(int index) {
    m_old_to_new[index] = static_cast<short>(m_count);
    m_new_to_old[m_count++] = static_cast<short>(index);
    for (int child = m_nodes[index].child; child >= 0; child = m_nodes[child].sibling)
        AddSubtree(child);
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
inline EmVector& operator*=(EmVector& v, float factor) {
    v.v = _mm_mul_ps(v.v, _mm_set1_ps(factor));
    return v;
}

inline void scaleAxes(EmMatrix& matrix, float x, float y, float z) {
    matrix.Row(0) *= x;
    matrix.Row(1) *= y;
    matrix.Row(2) *= z;
}

inline Transform identityTransform() {
    Transform identity;
    identity.translate = EmMathConst::vW;
    identity.rotate.v = EmMathConst::qIdentity.v;
    identity.scale = EmMathConst::vOne;
    return identity;
}

inline const Transform* getCoreBindTransforms(const SkeletonCore* core) {
    return core ? core->m_bind_transforms : 0;
}

inline std::uintptr_t alignAddress(std::uintptr_t address, std::size_t alignment) {
    return (address + alignment - 1) & ~std::uintptr_t(alignment - 1);
}

template<class T, class Base>
const T* relativeOffset(const Base* base, unsigned int offset) {
    return offset ? reinterpret_cast<const T*>(reinterpret_cast<const char*>(base) + offset) : nullptr;
}

struct ESK_SOCKET {
    Transform bind;
    unsigned int node_name_offset;
    unsigned int name_offset;
};

struct ESK_SOCKET_LIST {
    unsigned char unk00[0x10];
    unsigned int count;
    unsigned int table_offset;
};
}  // namespace

__declspec(noinline) unsigned long long sub_1800af670(const SkeletonCore* core) {
    unsigned long long size = sizeof(Skeleton);
    if (!core)
        return size;
    const auto node_count = core->m_node_count;
    if (node_count) {
        const auto transform_bytes = (node_count + 1) * sizeof(Transform);
        size = ((size + 15) & ~15ULL) + transform_bytes;
        size = ((size + 15) & ~15ULL) + transform_bytes;
        size = ((size + 15) & ~15ULL) + transform_bytes;
        size = ((size + 15) & ~15ULL) + (node_count + 1) * sizeof(EmMatrix);
        if (core->m_offset_matrices)
            size = ((size + 15) & ~15ULL) + node_count * sizeof(EmMatrix);
    }
    size = (size + 15) & ~15ULL;
    const SkeletonNodeHead head(core);
    size += sub_1800add10(head);
    return ((size + 15) & ~15ULL) + sizeof(SkeletonSocketManager);
}

__declspec(noinline) Skeleton* sub_1800af730(SkeletonCore* core) {
    return new (SkeletonStorage{static_cast<std::size_t>(sub_1800af670(core))}) Skeleton(core);
}

Skeleton* CreateSkeleton(const ESK_HEADER* header, unsigned int flags) {
    if (!header || !dat_1805f7f10)
        return nullptr;
    auto* core = sub_1800b0850(dat_1805f7f10, header, flags);
    if (!core)
        return nullptr;
    Skeleton* storage = nullptr;
    try {
        storage = sub_1800af730(core);
    } catch (...) {
        sub_1800b0970(dat_1805f7f10, core);
        throw;
    }
    if (!storage) {
        sub_1800b0970(dat_1805f7f10, core);
        return nullptr;
    }
    std::unique_ptr<Skeleton> skeleton(storage);

    if (const auto* extension = relativeOffset<EMD_HEADER>(header, header->model_offset)) {
        std::unique_ptr<Model> model(CreateModel(extension, flags));
        if (model && skeleton->RegisterModel(model.get(), 0, 1))
            model.release();
    }
    if (const auto* list = relativeOffset<ESK_SOCKET_LIST>(header, header->sockets_offset)) {
        const auto* table = relativeOffset<unsigned int>(list, list->table_offset);
        if (table) {
            for (unsigned int i = 0; i < list->count; ++i) {
                const auto* entry = relativeOffset<ESK_SOCKET>(list, table[i]);
                if (!entry)
                    continue;
                const auto* node = relativeOffset<char>(entry, entry->node_name_offset);
                const auto* name = relativeOffset<char>(entry, entry->name_offset);
                std::unique_ptr<SkeletonSocket> socket(CreateSkeletonSocket(node, name, entry->bind));
                if (socket && skeleton->m_socket_manager->AddSocket(socket.get(), 1) >= 0)
                    socket.release();
            }
        }
    }
    return skeleton.release();
}

Skeleton* DuplicateSkeleton(Skeleton* skeleton, unsigned int root) {
    if (!skeleton || !skeleton->m_core)
        return nullptr;

    auto* core = skeleton->m_core;
    std::unique_ptr<Skeleton> duplicate;
    if (root == 0) {
        duplicate.reset(sub_1800af730(core));
        if (!duplicate)
            return nullptr;
        ++core->m_ref_count;
        const auto count = duplicate->m_node_count;
        if (count) {
            const auto transform_bytes = count * sizeof(Transform);
            const auto matrix_bytes = count * sizeof(EmMatrix);
            std::memcpy(duplicate->m_bind_transforms, skeleton->m_bind_transforms, transform_bytes);
            std::memcpy(duplicate->m_local_transforms, skeleton->m_local_transforms, transform_bytes);
            std::memcpy(duplicate->m_global_transforms, skeleton->m_global_transforms, transform_bytes);
            std::memcpy(duplicate->m_global_matrices, skeleton->m_global_matrices, matrix_bytes);
            if (duplicate->m_skin_matrices)
                std::memcpy(duplicate->m_skin_matrices, skeleton->m_skin_matrices, matrix_bytes);
        }
    }

    SkeletonNodeMap map(core->m_nodes, core->m_node_count, root ? root : core->m_node_count);
    if (root != 0) {
        if (!map.m_new_to_old)
            return nullptr;
        const auto bytes = static_cast<std::size_t>(sub_1800b19f0(core, map));
        std::unique_ptr<SkeletonCore> clone(new (SkeletonStorage{bytes}) SkeletonCore(core, map));
        if (!clone)
            return nullptr;
        duplicate.reset(sub_1800af730(clone.get()));
        if (!duplicate)
            return nullptr;
        clone.release();

        duplicate->m_bind_transforms[0].translate = EmMathConst::vW;
        duplicate->m_bind_transforms[0].rotate = EmMathConst::vW;
        duplicate->m_local_transforms[0].translate = EmMathConst::vW;
        duplicate->m_local_transforms[0].rotate = EmMathConst::vW;
        for (unsigned int i = 1; i < duplicate->m_node_count; ++i) {
            const auto old = map.m_new_to_old[i];
            duplicate->m_bind_transforms[i] = skeleton->m_bind_transforms[old];
            duplicate->m_local_transforms[i] = skeleton->m_local_transforms[old];
        }
        duplicate->CalcNodeGlobalTransforms();
        duplicate->SolveNodeGlobalTransforms();
        duplicate->CalcNodeGlobalMatrices();
        duplicate->CalcNodeSkinMatrices(1);
    }

    const auto* sockets = skeleton->m_socket_manager;
    const auto count = sockets->GetSocketNum();
    for (unsigned int i = 0; i < count; ++i) {
        const auto* original = sockets->GetSocket(i);
        if (root && (!original || map.m_old_to_new[original->m_node_index] < 0))
            continue;
        std::unique_ptr<SkeletonSocket> socket(DuplicateSkeletonSocket(original));
        if (socket && duplicate->m_socket_manager->AddSocket(socket.get(), 1) >= 0)
            socket.release();
    }
    return duplicate.release();
}

Skeleton::Skeleton(SkeletonCore* core)
    : m_core(core), m_base_node_index(-1), m_node_count(0), m_bind_transforms(nullptr),
      m_local_transforms(nullptr), m_global_transforms(nullptr), m_global_matrices(nullptr),
      m_skin_matrices(nullptr), m_node_map_manager(nullptr), m_socket_manager(nullptr) {
    if (!core)
        return;

    auto address = reinterpret_cast<std::uintptr_t>(this);
    address += sizeof(Skeleton);
    m_base_node_index = core->m_base_node_index;
    m_node_count = core->m_node_count;
    if (m_node_count) {
        // Each pose array reserves index -1 for the identity transform of a root's parent.
        address = alignAddress(address, alignof(Transform));
        m_bind_transforms = reinterpret_cast<Transform*>(address) + 1;
        address += sizeof(Transform) * (m_node_count + 1);
        m_local_transforms = reinterpret_cast<Transform*>(address) + 1;
        address += sizeof(Transform) * (m_node_count + 1);
        m_global_transforms = reinterpret_cast<Transform*>(address) + 1;
        address += sizeof(Transform) * (m_node_count + 1);
        m_bind_transforms[-1] = identityTransform();
        ResetNodeBindTransforms();
        m_local_transforms[-1] = identityTransform();
        ResetNodeLocalTransforms();
        m_global_transforms[-1] = identityTransform();
        CalcNodeGlobalTransforms();
        SolveNodeGlobalTransforms();

        address = alignAddress(address, alignof(EmMatrix));
        m_global_matrices = reinterpret_cast<EmMatrix*>(address) + 1;
        address += sizeof(EmMatrix) * (m_node_count + 1);
        m_global_matrices[-1] = EmMathConst::mIdentity;
        CalcNodeGlobalMatrices();
        if (core->m_offset_matrices) {
            address = alignAddress(address, alignof(EmMatrix));
            m_skin_matrices = reinterpret_cast<EmMatrix*>(address);
            address += sizeof(EmMatrix) * m_node_count;
            UpdateEffectiveNodes();
            CalcNodeSkinMatrices(1);
        }
    }

    address = alignAddress(address, 16);
    const SkeletonNodeHead head(core);
    m_node_map_manager = ::new (reinterpret_cast<void*>(address)) NodeMapManager(head);
    address += sub_1800add10(head);
    address = alignAddress(address, 16);
    m_socket_manager = ::new (reinterpret_cast<void*>(address)) SkeletonSocketManager(this);
    address += sizeof(SkeletonSocketManager);
}

Skeleton::~Skeleton() {
    if (m_socket_manager)
        m_socket_manager->~SkeletonSocketManager();
    if (m_node_map_manager)
        sub_1800a0510(m_node_map_manager);
    for (auto it = m_models.cbegin(), end = m_models.cend(); end != it; ++it) {
        if (it->second.owned)
            delete it->second.model;
    }
    if (m_core && dat_1805f7f10)
        sub_1800b0970(dat_1805f7f10, m_core);
}

SkeletonCore* Skeleton::GetCore() { return m_core; }
const SkeletonCore* Skeleton::GetCore() const { return m_core; }
unsigned int Skeleton::GetNodeNum() const { return m_node_count; }

const Node* Skeleton::GetNodes() const { return m_core ? m_core->m_nodes : 0; }
const Node& Skeleton::GetNode(unsigned int index) const { return GetNodes()[index]; }

const char* Skeleton::GetNodeName(unsigned int index) const {
    return m_core ? m_core->GetNodeName(index) : 0;
}

int Skeleton::FindNodeIndex(const char* name) const {
    return m_core ? m_core->FindNodeIndex(name) : -1;
}

int Skeleton::GetBaseNodeIndex() const { return m_base_node_index; }

void Skeleton::SetBaseNodeIndex(int index) {
    m_base_node_index = index;
    m_node_map_manager->m_head->SetBaseNodeIndex(index);
}

Transform* Skeleton::GetNodeBindTransforms() { return m_bind_transforms; }
const Transform* Skeleton::GetNodeBindTransforms() const { return m_bind_transforms; }
Transform& Skeleton::GetNodeBindTransform(unsigned int index) { return m_bind_transforms[index]; }
const Transform& Skeleton::GetNodeBindTransform(unsigned int index) const { return m_bind_transforms[index]; }
Transform* Skeleton::GetNodeLocalTransforms() { return m_local_transforms; }
const Transform* Skeleton::GetNodeLocalTransforms() const { return m_local_transforms; }
Transform& Skeleton::GetNodeLocalTransform(unsigned int index) { return m_local_transforms[index]; }
const Transform& Skeleton::GetNodeLocalTransform(unsigned int index) const { return m_local_transforms[index]; }
Transform* Skeleton::GetNodeGlobalTransforms() { return m_global_transforms; }
const Transform* Skeleton::GetNodeGlobalTransforms() const { return m_global_transforms; }
Transform& Skeleton::GetNodeGlobalTransform(unsigned int index) { return m_global_transforms[index]; }
const Transform& Skeleton::GetNodeGlobalTransform(unsigned int index) const { return m_global_transforms[index]; }
EmMatrix* Skeleton::GetNodeGlobalMatrices() { return m_global_matrices; }
const EmMatrix* Skeleton::GetNodeGlobalMatrices() const { return m_global_matrices; }
EmMatrix& Skeleton::GetNodeGlobalMatrix(unsigned int index) { return m_global_matrices[index]; }
const EmMatrix& Skeleton::GetNodeGlobalMatrix(unsigned int index) const { return m_global_matrices[index]; }
EmMatrix* Skeleton::GetNodeSkinMatrices() { return m_skin_matrices; }
const EmMatrix* Skeleton::GetNodeSkinMatrices() const { return m_skin_matrices; }
EmMatrix& Skeleton::GetNodeSkinMatrix(unsigned int index) { return m_skin_matrices[index]; }
const EmMatrix& Skeleton::GetNodeSkinMatrix(unsigned int index) const { return m_skin_matrices[index]; }
NodeMapManager& Skeleton::GetNodeMapManager() { return *m_node_map_manager; }
const NodeMapManager& Skeleton::GetNodeMapManager() const { return *m_node_map_manager; }
SkeletonSocketManager& Skeleton::GetSocketManager() { return *m_socket_manager; }
const SkeletonSocketManager& Skeleton::GetSocketManager() const { return *m_socket_manager; }
NodeHead& Skeleton::GetNodeHead() { return *m_node_map_manager->m_head; }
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
        Transform& global = m_global_transforms[i];
        global = m_global_transforms[nodes[i].parent] * m_local_transforms[i];
    }
}

void Skeleton::CalcNodeGlobalTransformsPartial(unsigned int index) {
    for (;;) {
        const auto& node = m_core->m_nodes[index];
        Transform& global = m_global_transforms[index];
        global = m_global_transforms[node.parent] * m_local_transforms[index];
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
        EmMatrix& matrix = m_global_matrices[i];
        const Transform& global = m_global_transforms[i];
        QuatToMatrix(&matrix, reinterpret_cast<const EmQuat*>(&global.rotate));
        scaleAxes(matrix, global.scale.x, global.scale.y, global.scale.z);
        matrix.Row(3) = global.translate;
    }
}

__declspec(noinline) void Skeleton::CalcNodeSkinMatrices(int all_nodes) {
    const auto* offsets = m_core->m_offset_matrices;
    if (!offsets)
        return;

    const unsigned int count = m_node_count;
    for (unsigned int i = 0; i < count; ++i) {
        if (all_nodes || m_effective_nodes[i]) {
            Transpose(m_skin_matrices[i], offsets[i] * m_global_matrices[i]);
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
                const int* indices = mesh->node_indices;
                const unsigned int node_count = mesh->node_count;
                for (unsigned int l = 0; l < node_count; ++l) {
                    const int index = indices[l];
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
    for (auto it = m_models.cbegin(); m_models.cend() != it; ++it) {
        const auto* model = it->second.model;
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

unsigned int Skeleton::GetModelNum() const { return static_cast<unsigned int>(m_models.size()); }

int Skeleton::HasModel(unsigned int slot) const { return m_models.count(slot) != 0; }

Model* Skeleton::GetModel(unsigned int slot) {
    return const_cast<Model*>(static_cast<const Skeleton*>(this)->GetModel(slot));
}

const Model* Skeleton::GetModel(unsigned int slot) const {
    std::map<unsigned int, ModelEntry>::const_iterator it = m_models.find(slot);
    return m_models.end() != it ? it->second.model : 0;
}

__declspec(noinline) int Skeleton::BindMeshNodes(ModelMeshGroup* group, const ModelBinding& binding) {
    const std::size_t mesh_count = group->mesh_count;
    for (std::size_t i = 0; i < mesh_count; ++i) {
        auto* mesh = group->meshes[i];
        if (!mesh)
            continue;
        const auto* core = mesh->core;
        if (!core)
            continue;
        const unsigned int count = core->node_count;
        for (unsigned int k = 0; k < count; ++k) {
            const char* name = k < core->node_count ? core->node_names[k] : nullptr;
            if (name) {
                const auto index = binding.core->FindNodeIndex(name);
                if (k < mesh->node_count)
                    mesh->node_indices[k] = index;
            }
        }
    }
    return 1;
}

__declspec(noinline) int Skeleton::BindModel(Model* model, const ModelBinding& binding) {
    model->m_unk08 = binding.slot;
    const std::size_t group_count = model->m_group_count;
    for (std::size_t i = 0; i < group_count; ++i) {
        const auto* group = model->m_groups[i];
        if (!group)
            continue;
        const std::size_t geometry_count = group->m_geometry_count;
        for (std::size_t j = 0; j < geometry_count; ++j) {
            auto* geometry = group->m_geometries[j];
            if (!geometry)
                continue;
            if (geometry->core && geometry->core->m_name)
                geometry->unk0c = binding.core->FindNodeIndex(geometry->core->m_name);
            const std::size_t mesh_group_count = geometry->mesh_group_count;
            for (std::size_t k = 0; k < mesh_group_count; ++k) {
                auto* mesh_group = geometry->mesh_groups[k];
                if (mesh_group && !BindMeshNodes(mesh_group, binding))
                    return 0;
            }
        }
    }
    return 1;
}

int Skeleton::RegisterModel(Model* model, unsigned int slot, int owned) {
    if (!model)
        return 0;
    for (auto it = m_models.cbegin(); m_models.cend() != it; ++it) {
        if (it->second.model == model)
            return static_cast<unsigned int>(model->m_unk08) == slot;
    }
    UnregisterModel(slot);
    m_models.insert(std::make_pair(slot, ModelEntry{model, owned}));
    BindModel(model, ModelBinding{m_core, slot});
    UpdateEffectiveNodes();
    return 1;
}

int Skeleton::UnregisterModel(unsigned int slot) {
    const auto entry = m_models.find(slot);
    if (m_models.end() == entry)
        return 0;
    if (entry->second.owned)
        delete entry->second.model;
    m_models.erase(entry);
    UpdateEffectiveNodes();
    return 1;
}

__forceinline void Skeleton::SolveMerges() {
    if (!m_core) return;
    const ESK_SOLVER_MERGE* merges = m_core->m_merges;
    if (!merges) return;
    unsigned int count = m_core->m_merge_count;
    for (unsigned int i = 0; i < count; i++) SolveMerge(merges[i]);
}

void Skeleton::SolveNodeGlobalTransforms() { SolveMerges(); }

static __forceinline const EmVector& QuatProduct(EmVector& lhs, const EmVector& rhs) {
    return *reinterpret_cast<const EmVector*>(
        QuatMultiply(reinterpret_cast<EmQuat*>(&lhs), reinterpret_cast<const EmQuat*>(&rhs)));
}

static __forceinline __m128 BlendMergeChannel(__m128 first, __m128 second, float weight) {
    return _mm_add_ps(_mm_mul_ps(_mm_sub_ps(second, first), _mm_set1_ps(weight)), first);
}

__declspec(noinline) void Skeleton::SolveMerge(const ESK_SOLVER_MERGE& merge) {
    const auto* nodes = GetNodes();
    if (!nodes)
        return;
    const int index = merge.nodes[0];
    Transform* globals = m_global_transforms;
    if (!globals)
        return;

    const Transform* locals = m_local_transforms;
    const Transform& parent = globals[nodes[index].parent];
    const Transform& first = globals[merge.nodes[1]];
    const Transform& second = globals[merge.nodes[2]];

    if (merge.flags & 1) {
        globals[index].translate.v = BlendMergeChannel(first.translate.v, second.translate.v, merge.weights[0]);
    } else {
        const auto scaled = locals[index].translate * parent.scale;
        EmVector translation(scaled.x, scaled.y, scaled.z, 0.0f);
        EmVector rotation = parent.rotate;
        EmVector conjugate(-parent.rotate.x, -parent.rotate.y, -parent.rotate.z, parent.rotate.w);
        translation = QuatProduct(rotation, translation);
        globals[index].translate.v = _mm_add_ps(parent.translate.v, QuatProduct(translation, conjugate).v);
    }
    if (merge.flags & 2) {
        globals[index].rotate.v = BlendMergeChannel(first.rotate.v, second.rotate.v, merge.weights[1]);
    } else {
        EmVector rotation = parent.rotate;
        globals[index].rotate = QuatProduct(rotation, locals[index].rotate);
    }
    if (merge.flags & 4) {
        globals[index].scale.v = BlendMergeChannel(first.scale.v, second.scale.v, merge.weights[2]);
    } else {
        globals[index].scale = parent.scale;
    }

    if (index >= 0) {
        const short child = GetNode(index).child;
        if (child >= 0)
            CalcNodeGlobalTransformsPartial(child);
    }
}

void Skeleton::renderPost(EmDrawContext& context, const EmMatrix& matrix) {
    auto* renderer = SkeletonRenderer::PostRenderProxy::s_renderer;
    if (!renderer)
        return;
    for (auto model = m_models.cbegin(), end = m_models.cend(); end != model; ++model)
        (*renderer)(context, matrix, this, model->second.model);
}

}  // namespace Eva
}  // namespace XG
