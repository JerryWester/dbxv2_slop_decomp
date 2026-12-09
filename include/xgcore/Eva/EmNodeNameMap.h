#pragma once

#include "XG/Api.h"
#include <cstddef>
#ifdef XGCORE_EXPORTS
#include "Eva/EmMotion.h"
#endif

namespace XG {
namespace Eva {

struct EMO_NODE_HEAD;

// Maps object nodes to motion nodes. A missing node maps to -1.
class IEmNodeMap {
public:
    virtual ~IEmNodeMap() {}
    virtual int Map(int index) const = 0;
    virtual int IsThrough() const = 0;
};

class XGCORE_API EmNodeNameMap : public IEmNodeMap {
public:
    // Construct in a block of CalcHeapSize() bytes for the trailing indices.
    explicit EmNodeNameMap(const EMO_NODE_HEAD* object);
    ~EmNodeNameMap() override;

    static void* operator new(std::size_t, void* heap) { return heap; }

    // The owner of the block releases its storage.
    static void operator delete(void*) {}

    static unsigned long long CalcHeapSize(const EMO_NODE_HEAD* object);
    void Create(const EMO_NODE_HEAD* object, const EMO_NODE_HEAD* motion);
    void Release();
    int IsRelease() const;
    int IsFit(const EMO_NODE_HEAD* motion) const;

    int Map(int index) const override;
    int IsThrough() const override { return m_through; }

private:
    int* m_indices;
    int m_node_count;
    unsigned int m_motion_crc32;
    unsigned int m_motion_crc32_2;
    int m_released;
    int m_through;
};

#ifdef XGCORE_EXPORTS
// Internal callers inline these operations; clients retain exported entry points.
inline EmNodeNameMap::EmNodeNameMap(const EMO_NODE_HEAD* object) {
    m_node_count = object->node_count;
    m_indices = reinterpret_cast<int*>(this + 1);
    m_motion_crc32 = 0;
    m_motion_crc32_2 = 0;
    m_released = 1;
    m_through = 0;
}

inline unsigned long long EmNodeNameMap::CalcHeapSize(const EMO_NODE_HEAD* object) {
    return (sizeof(EmNodeNameMap) + sizeof(int) * object->node_count + 15) & ~15ULL;
}

inline void EmNodeNameMap::Release() {
    m_released = 1;
    m_through = 0;
}

inline int EmNodeNameMap::IsRelease() const { return m_released; }

inline int EmNodeNameMap::IsFit(const EMO_NODE_HEAD* motion) const {
    if (m_motion_crc32 != motion->crc32)
        return 0;
    return m_motion_crc32_2 == motion->crc32_2;
}
#endif

static_assert(sizeof(EmNodeNameMap) == 0x28, "Node name map size");

}  // namespace Eva
}  // namespace XG
