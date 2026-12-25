#include "XG/Heap.h"
#include "Eva/Skeleton.h"

#include <cctype>
#include <cstdint>
#include <cstring>

namespace XG {
namespace Eva {

int sub_1800b1d20(const std::string& a, const std::string& b) {
    return a.compare(b);
}

bool SkeletonNodeNameEqual::operator()(const std::string& a, const std::string& b) const {
    return sub_1800b1d20(a, b) == 0;
}

namespace {

struct ESK_SKELETON {
    unsigned short node_count;
    short base_node_index;
    unsigned int nodes_offset;
    unsigned int names_offset;
    unsigned int bind_offset;
    unsigned int matrices_offset;
    unsigned int solvers_offset;
    unsigned int mirror_offset;
    unsigned int crc32;
    unsigned int adler32;
};

struct ESK_SOLVER_HEADER {
    unsigned short kind;
    unsigned short next;
};

struct ESK_SOLVER_LIST {
    unsigned char count;
    unsigned char unk01[3];
    ESK_SOLVER_HEADER first;
};

struct ESK_MIRROR {
    unsigned int words[2];
};

template<class T, class Base>
const T* AtOffset(const Base* base, unsigned int offset) {
    return offset ? reinterpret_cast<const T*>(reinterpret_cast<const char*>(base) + offset) : nullptr;
}

template<class T>
T* Reserve(std::uintptr_t& cursor, std::size_t count) {
    cursor = (cursor + alignof(T) - 1) & ~std::uintptr_t(alignof(T) - 1);
    auto* storage = reinterpret_cast<T*>(cursor);
    cursor += count * sizeof(T);
    return storage;
}

std::string Uppercase(const char* name) {
    std::string key(name);
    for (char& c : key)
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return key;
}

const ESK_SKELETON* GetSkeleton(const ESK_HEADER* header) {
    return header ? AtOffset<ESK_SKELETON>(header, header->skeleton_offset) : nullptr;
}

const char* GetNodeName(const ESK_SKELETON* data, unsigned int index) {
    if (index >= data->node_count)
        return nullptr;
    const auto* table = AtOffset<unsigned int>(data, data->names_offset);
    return table ? AtOffset<char>(data, table[index]) : nullptr;
}

void CountSolvers(const ESK_SOLVER_LIST* list, unsigned int& ik, unsigned int& merge) {
    const auto* entry = &list->first;
    for (unsigned int i = 0; i < list->count; ++i) {
        switch (entry->kind) {
        case 0:
            ++ik;
            break;
        case 1:
            ++merge;
            break;
        }
        entry = AtOffset<ESK_SOLVER_HEADER>(entry, entry->next);
    }
}

template<class Solver>
bool RemapSolver(Solver& solver, const short* old_to_new) {
    for (short& node : solver.nodes) {
        node = old_to_new[node];
        if (node < 0)
            return false;
    }
    return true;
}

// Whether all nodes of a solver are in the part of the skeleton.
bool HasNodes(const ESK_SOLVER_IK& solver, const short* old_to_new) {
    return old_to_new[solver.nodes[0]] >= 0 && old_to_new[solver.nodes[1]] >= 0 && old_to_new[solver.nodes[2]] >= 0 &&
           old_to_new[solver.nodes[3]] >= 0 && old_to_new[solver.nodes[4]] >= 0;
}

bool HasNodes(const ESK_SOLVER_MERGE& solver, const short* old_to_new) {
    return old_to_new[solver.nodes[0]] >= 0 && old_to_new[solver.nodes[1]] >= 0 && old_to_new[solver.nodes[2]] >= 0;
}

template<class Solver>
unsigned int CountRemappedSolvers(const Solver* solvers, unsigned int count, const short* old_to_new) {
    unsigned int retained = 0;
    for (unsigned int i = 0; i < count; ++i) {
        if (HasNodes(solvers[i], old_to_new))
            ++retained;
    }
    return retained;
}

Transform IdentityBind() {
    EmVector rotation;
    rotation.v = EmMathConst::qIdentity.v;
    return Transform{EmMathConst::vW, rotation, EmMathConst::vOne};
}

template<class NameAt>
void CopyNames(const char** names, std::uintptr_t& cursor, unsigned int count,
               NameAt name_at, std::unordered_map<std::string, int, std::hash<std::string>, SkeletonNodeNameEqual>& indices) {
    for (unsigned int i = 0; i < count; ++i) {
        const auto* name = name_at(i);
        names[i] = nullptr;
        if (name) {
            const auto bytes = std::strlen(name) + 1;
            auto* destination = Reserve<char>(cursor, bytes);
            names[i] = destination;
            std::memcpy(destination, name, bytes);
            indices[Uppercase(destination)] = i;
        }
    }
}

}  // namespace

static_assert(sizeof(ESK_SOLVER_IK) == 12, "IK solver size");
static_assert(sizeof(ESK_SOLVER_MERGE) == 20, "Merge solver size");
#ifdef _MSC_VER
static_assert(sizeof(SkeletonCore) == 0xa0, "Skeleton resource size");
#endif

__declspec(noinline) unsigned long long sub_1800b1870(const ESK_HEADER* header) {
    std::uintptr_t size = sizeof(SkeletonCore);
    const auto* data = GetSkeleton(header);
    if (!data)
        return size;

    const unsigned int count = data->node_count;
    if (count) {
        if (data->nodes_offset > 0)
            Reserve<Node>(size, count);
        if (data->names_offset > 0) {
            Reserve<const char*>(size, count);
            for (unsigned int i = 0; i < count; ++i) {
                if (const char* name = GetNodeName(data, i))
                    size += std::strlen(name) + 1;
            }
        }
        if (data->bind_offset > 0)
            Reserve<Transform>(size, count + 1);
        if (data->matrices_offset > 0)
            Reserve<EmMatrix>(size, count);
        if (const auto* list = AtOffset<ESK_SOLVER_LIST>(data, data->solvers_offset)) {
            unsigned int ik = 0;
            unsigned int merge = 0;
            CountSolvers(list, ik, merge);
            if (ik)
                Reserve<ESK_SOLVER_IK>(size, ik);
            if (merge)
                Reserve<ESK_SOLVER_MERGE>(size, merge);
        }
        if (data->mirror_offset > 0)
            Reserve<ESK_MIRROR>(size, count);
    }
    return (size + 15) & ~15ULL;
}

SkeletonCore::SkeletonCore(const ESK_HEADER* header, unsigned int key)
    : m_flags(key), m_ref_count(1), m_base_node_index(-1), m_node_count(0), m_nodes(nullptr),
      m_node_names(nullptr), m_bind_transforms(nullptr), m_offset_matrices(nullptr), m_ik_count(0), m_ik(nullptr),
      m_merge_count(0), m_merges(nullptr), m_mirror(nullptr), m_crc32(0), m_adler32(0) {
    const auto* data = GetSkeleton(header);
    if (!data)
        return;

    m_base_node_index = data->base_node_index;
    m_node_count = data->node_count;
    m_crc32 = data->crc32;
    m_adler32 = data->adler32;
    if (!m_node_count)
        return;

    auto cursor = reinterpret_cast<std::uintptr_t>(this + 1);
    if (const auto* nodes = AtOffset<Node>(data, data->nodes_offset)) {
        m_nodes = Reserve<Node>(cursor, m_node_count);
        std::memcpy(m_nodes, nodes, sizeof(Node) * m_node_count);
    }
    if (const auto* table = AtOffset<unsigned int>(data, data->names_offset)) {
        m_node_names = Reserve<const char*>(cursor, m_node_count);
        CopyNames(m_node_names, cursor, m_node_count, [&](unsigned int i) { return AtOffset<char>(data, table[i]); },
                  m_name_indices);
    }
    if (const auto* transforms = AtOffset<Transform>(data, data->bind_offset)) {
        m_bind_transforms = Reserve<Transform>(cursor, m_node_count + 1) + 1;
        m_bind_transforms[-1] = IdentityBind();
        std::memcpy(m_bind_transforms, transforms, sizeof(Transform) * m_node_count);
    }
    if (const auto* matrices = AtOffset<EmMatrix>(data, data->matrices_offset)) {
        m_offset_matrices = Reserve<EmMatrix>(cursor, m_node_count);
        std::memcpy(m_offset_matrices, matrices, sizeof(EmMatrix) * m_node_count);
    }
    if (const auto* list = AtOffset<ESK_SOLVER_LIST>(data, data->solvers_offset)) {
        CountSolvers(list, m_ik_count, m_merge_count);
        if (m_ik_count)
            m_ik = Reserve<ESK_SOLVER_IK>(cursor, m_ik_count);
        if (m_merge_count)
            m_merges = Reserve<ESK_SOLVER_MERGE>(cursor, m_merge_count);
        auto* ik = m_ik;
        auto* merge = m_merges;
        const auto* entry = &list->first;
        for (unsigned int i = 0; i < list->count && entry; ++i, entry = AtOffset<ESK_SOLVER_HEADER>(entry, entry->next)) {
            if (entry->kind == 0)
                std::memcpy(ik++, entry + 1, sizeof(ESK_SOLVER_IK));
            else if (entry->kind == 1)
                std::memcpy(merge++, entry + 1, sizeof(ESK_SOLVER_MERGE));
        }
    }
    if (const auto* mirror = AtOffset<ESK_MIRROR>(data, data->mirror_offset)) {
        m_mirror = Reserve<ESK_MIRROR>(cursor, m_node_count);
        std::memcpy(m_mirror, mirror, sizeof(ESK_MIRROR) * m_node_count);
    }
}

unsigned long long sub_1800b19f0(const SkeletonCore* core, const SkeletonNodeMap& map) {
    std::uintptr_t size = sizeof(SkeletonCore);
    if (!core)
        return size;

    const unsigned int count = map.m_count;
    if (count) {
        const short* old_to_new = map.m_old_to_new;
        if (core->m_nodes)
            Reserve<Node>(size, count);
        if (core->m_node_names) {
            const short* new_to_old = map.m_new_to_old;
            Reserve<const char*>(size, count);
            for (unsigned int i = 0; i < count; ++i) {
                if (const char* name = core->m_node_names[new_to_old[i]])
                    size += std::strlen(name) + 1;
            }
        }
        if (core->m_bind_transforms)
            Reserve<Transform>(size, count + 1);
        if (core->m_offset_matrices)
            Reserve<EmMatrix>(size, count);
        if (unsigned int ik = CountRemappedSolvers(core->m_ik, core->m_ik_count, old_to_new))
            Reserve<ESK_SOLVER_IK>(size, ik);
        if (unsigned int merge = CountRemappedSolvers(core->m_merges, core->m_merge_count, old_to_new))
            Reserve<ESK_SOLVER_MERGE>(size, merge);
        if (core->m_mirror)
            Reserve<ESK_MIRROR>(size, count);
    }
    return (size + 15) & ~15ULL;
}

SkeletonCore::SkeletonCore(const SkeletonCore* core, const SkeletonNodeMap& map)
    : m_flags(0), m_ref_count(1), m_base_node_index(-1), m_node_count(0), m_nodes(nullptr),
      m_node_names(nullptr), m_bind_transforms(nullptr), m_offset_matrices(nullptr), m_ik_count(0), m_ik(nullptr),
      m_merge_count(0), m_merges(nullptr), m_mirror(nullptr), m_crc32(0), m_adler32(0) {
    if (!core || !map.m_count)
        return;

    m_node_count = map.m_count;
    const auto* old_to_new = map.m_old_to_new;
    const auto* new_to_old = map.m_new_to_old;
    m_base_node_index = old_to_new[core->m_base_node_index];
    auto cursor = reinterpret_cast<std::uintptr_t>(this + 1);
    if (core->m_nodes) {
        m_nodes = Reserve<Node>(cursor, m_node_count);
        for (unsigned int i = 0; i < m_node_count; ++i) {
            const auto& node = core->m_nodes[new_to_old[i]];
            m_nodes[i] = Node{old_to_new[node.parent], old_to_new[node.child], old_to_new[node.sibling], node.unk6};
        }
    }
    if (core->m_node_names) {
        m_node_names = Reserve<const char*>(cursor, m_node_count);
        CopyNames(m_node_names, cursor, m_node_count, [&](unsigned int i) { return core->m_node_names[new_to_old[i]]; },
                  m_name_indices);
    }
    if (core->m_bind_transforms) {
        m_bind_transforms = Reserve<Transform>(cursor, m_node_count + 1) + 1;
        m_bind_transforms[-1] = IdentityBind();
        m_bind_transforms[0] = m_bind_transforms[-1];
        for (unsigned int i = 1; i < m_node_count; ++i)
            m_bind_transforms[i] = core->m_bind_transforms[new_to_old[i]];
    }
    if (core->m_offset_matrices) {
        m_offset_matrices = Reserve<EmMatrix>(cursor, m_node_count);
        for (unsigned int i = 0; i < m_node_count; ++i)
            m_offset_matrices[i] = core->m_offset_matrices[new_to_old[i]];
    }

    // Retail writes remapped solver records without advancing the cursor or activating them.
    if (CountRemappedSolvers(core->m_ik, core->m_ik_count, old_to_new)) {
        m_ik = Reserve<ESK_SOLVER_IK>(cursor, 0);
        auto* output = reinterpret_cast<char*>(m_ik);
        for (unsigned int i = 0; i < core->m_ik_count; ++i) {
            auto solver = core->m_ik[i];
            if (RemapSolver(solver, old_to_new)) {
                solver.flags = solver.mode;
                std::memcpy(output, &solver, sizeof(solver));
                output += sizeof(solver);
            }
        }
    }
    if (CountRemappedSolvers(core->m_merges, core->m_merge_count, old_to_new)) {
        m_merges = Reserve<ESK_SOLVER_MERGE>(cursor, 0);
        auto* output = reinterpret_cast<char*>(m_merges);
        for (unsigned int i = 0; i < core->m_merge_count; ++i) {
            auto solver = core->m_merges[i];
            if (RemapSolver(solver, old_to_new)) {
                std::memcpy(output + 1, reinterpret_cast<const char*>(&solver) + 1, sizeof(solver) - 1);
                output += sizeof(solver);
            }
        }
    }
    if (core->m_mirror) {
        const auto* source = static_cast<const ESK_MIRROR*>(core->m_mirror);
        auto* target = Reserve<ESK_MIRROR>(cursor, m_node_count);
        m_mirror = target;
        for (unsigned int i = 0; i < m_node_count; ++i)
            target[i] = source[new_to_old[i]];
    }
}

__forceinline SkeletonCore::~SkeletonCore() = default;

SkeletonCore* sub_1800b1c20(SkeletonCore* core) {
    core->~SkeletonCore();
    return core;
}

int SkeletonCore::FindNodeIndex(const char* name) const {
    const auto found = m_name_indices.find(Uppercase(name));
    return found != m_name_indices.end() ? found->second : -1;
}

}  // namespace Eva
}  // namespace XG
