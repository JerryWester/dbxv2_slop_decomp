#include "Eva/NodeMapManager.h"
#include "Eva/Skeleton.h"
#include "XG/Heap.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>

namespace XG {
namespace Eva {

INodeMap::~INodeMap() = default;

class NodeThruMap : public INodeMap {
public:
    int Map(int index) const override { return index; }
    float GetScale(int index) const override;
    int IsThrough() const override { return 1; }
};

class NodeNameMap : public INodeMap {
public:
    NodeNameMap(const NodeHead& head);
    ~NodeNameMap() override = default;
    static void operator delete(void*) {}

    int Map(int index) const override { return m_indices[index]; }
    float GetScale(int index) const override;
    int IsThrough() const override { return m_through; }
    void Create(const NodeHead& object, const NodeHead& motion);

    int* m_indices;
    float* m_scales;
    unsigned int m_crc32;
    unsigned int m_adler32;
    int m_through;
    int m_initialized;
};

static_assert(sizeof(NodeNameMap) == 0x28, "Node name map size");

static NodeThruMap s_thru_map;

static __forceinline unsigned long long Align(unsigned long long address, unsigned long long alignment) {
    return (address + alignment - 1) & ~(alignment - 1);
}

static __forceinline unsigned long long NodeMapSize(const NodeHead& head) {
    auto size = sizeof(NodeNameMap);
    size = Align(size, alignof(int)) + sizeof(int) * head.GetNodeNum();
    size = Align(size, alignof(float));
    size += sizeof(float) * head.GetNodeNum();
    return Align(size, 16);
}

int NodeHead::FindNodeIndex(const char* name) const {
    unsigned int i = 0;
    const unsigned int count = GetNodeNum();
    while (i < count) {
        const char* candidate = GetNodeName(i);
        if (candidate && _stricmp(name, candidate) == 0)
            return i;
        ++i;
    }
    return -1;
}

float NodeThruMap::GetScale(int) const { return 1.0f; }

float NodeNameMap::GetScale(int index) const { return m_scales[index]; }

__forceinline NodeNameMap::NodeNameMap(const NodeHead& head)
    : m_scales(nullptr), m_crc32(0), m_adler32(0), m_through(0), m_initialized(0) {
    const auto end = reinterpret_cast<std::uintptr_t>(this + 1);
    const auto indices = Align(end, alignof(int));
    m_indices = reinterpret_cast<int*>(indices);
    const auto scales = Align(indices + head.GetNodeNum() * sizeof(int), alignof(float));
    m_scales = reinterpret_cast<float*>(scales);
}

static __forceinline float GetTranslationLength(const Transform& transform) {
    const auto& v = transform.translate;
    return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

void NodeNameMap::Create(const NodeHead& object, const NodeHead& motion) {
    m_crc32 = motion.GetCRC32();
    m_adler32 = motion.GetAdler32();
    m_through = 1;

    const unsigned int count = object.GetNodeNum();
    for (unsigned int i = 0; i < count; ++i) {
        const auto* name = object.GetNodeName(i);
        const unsigned int motion_count = motion.GetNodeNum();
        unsigned int j = 0;
        for (; j < motion_count; ++j) {
            if (_stricmp(motion.GetNodeName(j), name) == 0)
                break;
        }
        m_indices[i] = j < motion_count ? static_cast<int>(j) : -1;
        m_scales[i] = 1.0f;
        if (m_indices[i] != static_cast<int>(i))
            m_through = 0;
    }

    const auto* object_transforms = object.GetBindTransforms();
    if (object_transforms) {
        const auto* motion_transforms = motion.GetBindTransforms();
        if (motion_transforms) {
            const unsigned int object_count = object.GetNodeNum();
            for (unsigned int i = 0; i < object_count; ++i) {
                const float object_length = GetTranslationLength(object_transforms[i]);
                const int j = m_indices[i];
                const float motion_length = j < 0 ? 1.0f : GetTranslationLength(motion_transforms[j]);
                m_scales[i] = motion_length == 0.0f ? 1.0f : object_length / motion_length;
            }
        }
    }
    m_initialized = 1;
}

NodeMapManager* sub_1800ada50(void* storage, const NodeHead& head) {
    auto* manager = ::new (storage) NodeMapManager;
    manager->m_head = nullptr;
    manager->m_oldest = 0;
    manager->m_next = 0;

    auto address = reinterpret_cast<std::uintptr_t>(manager + 1);
    address = Align(address, head.GetAlignment());
    manager->m_head = head.Clone(reinterpret_cast<void*>(address));
    address += head.GetSize();
    const auto slot_size = NodeMapSize(head);
    for (auto& map : manager->m_maps) {
        address = Align(address, alignof(NodeNameMap));
        map = ::new (reinterpret_cast<void*>(address)) NodeNameMap(head);
        address += slot_size;
    }
    return manager;
}

const INodeMap* sub_1800adbb0(NodeMapManager* manager, const NodeHead& head) {
    if (head.GetCRC32() && head.GetAdler32()
        && manager->m_head->GetCRC32() && manager->m_head->GetAdler32()
        && manager->m_head->GetCRC32() == head.GetCRC32()
        && manager->m_head->GetAdler32() == head.GetAdler32())
        return &s_thru_map;

    constexpr unsigned int slot_mask = NodeMapManager::SlotCount - 1;
    unsigned int slot = manager->m_oldest;
    for (; slot != manager->m_next; slot = (slot + 1) & slot_mask) {
        const auto* map = manager->m_maps[slot];
        if (head.GetCRC32() == map->m_crc32 && head.GetAdler32() == map->m_adler32)
            break;
    }

    auto* map = manager->m_maps[slot];
    if (slot == manager->m_next) {
        map->m_crc32 = 0;
        map->m_adler32 = 0;
        map->m_through = 0;
        map->m_initialized = 0;
    }
    if (!map->m_initialized) {
        map->Create(*manager->m_head, head);
        // Equal cursors denote an empty cache, so leave one slot free.
        manager->m_next = (manager->m_next + 1) & slot_mask;
        if (manager->m_next == manager->m_oldest)
            manager->m_oldest = (manager->m_oldest + 1) & slot_mask;
    }
    return map;
}

unsigned long long sub_1800add10(const NodeHead& head) {
    const auto alignment = head.GetAlignment();
    const auto head_size = head.GetSize();
    auto size = Align(sizeof(NodeMapManager), alignment) + head_size;
    const auto slot_size = NodeMapSize(head);
    for (unsigned int i = 0; i < NodeMapManager::SlotCount; ++i)
        size = Align(size, alignof(NodeNameMap)) + slot_size;
    return Align(size, 16);
}

NodeMapManager* sub_1800a0510(void* storage) noexcept {
    auto* manager = static_cast<NodeMapManager*>(storage);
    auto** map = manager->m_maps;
    std::size_t remaining = NodeMapManager::SlotCount;
    do {
        delete *map;
        ++map;
    } while (--remaining);
    if (manager->m_head)
        manager->m_head->Release();
    return manager;
}

}  // namespace Eva
}  // namespace XG
