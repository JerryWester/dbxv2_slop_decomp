#pragma once

#include "XG/Api.h"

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

static_assert(sizeof(EmNodeNameMap) == 0x28, "Node name map size");

}  // namespace Eva
}  // namespace XG
