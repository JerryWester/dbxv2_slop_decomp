#include "Eva/EmNodeMapManager.h"
#include "Eva/EmMotion.h"
#include "XG/Heap.h"

#include <cstdint>
#include <new>

namespace XG {
namespace Eva {

EmNodeThruMap EmNodeMapManager::s_ThruMap;

EmNodeThruMap::EmNodeThruMap() {}
inline EmNodeThruMap::~EmNodeThruMap() {}
int EmNodeThruMap::Map(int index) const { return index; }

EmNodeMapManager::EmNodeMapManager(const EMO_NODE_HEAD* head, int use_heap)
    : m_head(head), m_oldest(0), m_next(0), m_use_heap(use_heap) {
    const auto address = reinterpret_cast<std::uintptr_t>(this + 1);
    auto* slot = reinterpret_cast<char*>((address + 15) & ~std::uintptr_t(15));
    const auto slot_size = EmNodeNameMap::CalcHeapSize(head);
    for (auto& map : m_maps) {
        map = ::new (slot) EmNodeNameMap(head);
        slot += slot_size;
    }
}

inline EmNodeMapManager::~EmNodeMapManager() {
    for (int i = 0; i < SlotCount; ++i) {
        auto& map = m_maps[i];
        if (map) {
            delete static_cast<IEmNodeMap*>(map);
            map = nullptr;
        }
    }
}

void EmNodeMapManager::Uninstantiate() {
    if (m_use_heap)
        delete this;
}

void* EmNodeMapManager::operator new(std::size_t, const char* file, int line, const char* name,
                                    const EMO_NODE_HEAD* head) noexcept {
    return g_heap.Alloc(CalcHeapSize(head), 16, file, line, name);
}

void EmNodeMapManager::operator delete(void* p, const char*, int, const char*, const EMO_NODE_HEAD*) {
    xgHeapFree(p);
}

void EmNodeMapManager::operator delete(void* p) { xgHeapFree(p); }

unsigned long long EmNodeMapManager::CalcHeapSize(const EMO_NODE_HEAD* head) {
    const auto slot_size = (sizeof(EmNodeNameMap) + sizeof(int) * head->node_count + 15) & ~15ULL;
    return (slot_size + sizeof(EmNodeMapManager) / SlotCount) * SlotCount;
}

EmNodeMapManager* EmNodeMapManager::Instantiate(const char* file, int line, const char* name,
                                               const EMO_NODE_HEAD* head, void* heap) {
    if (heap)
        return ::new (heap) EmNodeMapManager(head, 0);
    return new (file, line, name, head) EmNodeMapManager(head, 1);
}

const IEmNodeMap* EmNodeMapManager::GetNodeMap(const EMO_NODE_HEAD* head) {
    if (m_head->crc32 == head->crc32 && m_head->crc32_2 == head->crc32_2)
        return &s_ThruMap;

    int slot = m_oldest;
    while (slot != m_next && !m_maps[slot]->IsFit(head))
        slot = (slot + 1) & (SlotCount - 1);

    auto* map = m_maps[slot];
    if (slot == m_next)
        map->Release();
    if (map->IsRelease()) {
        map->Create(m_head, head);
        m_next = (m_next + 1) & (SlotCount - 1);
        // Keep one slot open so equal indices always represent an empty cache.
        if (m_oldest == m_next)
            m_oldest = (m_oldest + 1) & (SlotCount - 1);
    }
    return map;
}

int EmNodeMapManager::IsUseHeap() const { return m_use_heap; }

}  // namespace Eva
}  // namespace XG
