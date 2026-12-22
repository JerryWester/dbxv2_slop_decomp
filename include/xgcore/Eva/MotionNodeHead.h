#pragma once

#include "Eva/NodeMapManager.h"

#include <cstddef>

namespace XG {
namespace Eva {

struct EMO_NODE_HEAD;

class MaterialMotionNodeHead : public NodeHead {
public:
    explicit MaterialMotionNodeHead(const EMO_NODE_HEAD* head) : m_head(head) {}
    virtual ~MaterialMotionNodeHead() = default;
    // The caller owns this placement storage.
    static void* operator new(std::size_t, void* storage) { return storage; }
    static void operator delete(void*, void*) {}
    static void operator delete(void*) {}
    void Release() override { delete this; }

    unsigned int GetNodeNum() const override;
    const char* GetNodeName(unsigned int index) const override;
    int GetBaseNodeIndex() const override;
    void SetBaseNodeIndex(int) override {}
    const Transform* GetBindTransforms() const override { return nullptr; }
    unsigned int GetCRC32() const override;
    unsigned int GetAdler32() const override;
    unsigned long long GetAlignment() const override { return 8; }
    unsigned long long GetSize() const override { return sizeof(MaterialMotionNodeHead); }
    NodeHead* Clone(void* storage) const override;

private:
    const EMO_NODE_HEAD* m_head;
};

}  // namespace Eva
}  // namespace XG
