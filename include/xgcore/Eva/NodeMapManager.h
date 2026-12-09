#pragma once

#include "XG/Api.h"

namespace XG {
namespace Eva {

struct Transform;
class NodeNameMap;

class NodeHead {
public:
    virtual unsigned int GetNodeNum() const { return 0; }
    virtual const char* GetNodeName(unsigned int) const { return nullptr; }
    virtual int FindNodeIndex(const char* name) const;
    virtual int GetBaseNodeIndex() const { return -1; }
    virtual void SetBaseNodeIndex(int) {}
    virtual const Transform* GetBindTransforms() const { return nullptr; }
    virtual unsigned int GetCRC32() const { return 0; }
    virtual unsigned int GetAdler32() const { return 0; }
    virtual unsigned long long GetAlignment() const = 0;
    virtual unsigned long long GetSize() const = 0;
    virtual NodeHead* Clone(void* storage) const = 0;
    virtual void Release() = 0;
    ~NodeHead() {}
};

class INodeMap {
public:
    virtual ~INodeMap();
    virtual int Map(int index) const = 0;
    virtual float GetScale(int index) const = 0;
    virtual int IsThrough() const = 0;
};

class NodeMapManager {
public:
    enum { SlotCount = 16 };
    explicit NodeMapManager(const NodeHead& head);

    NodeHead* m_head;
    NodeNameMap* m_maps[SlotCount];
    unsigned int m_oldest;
    unsigned int m_next;
};

static_assert(sizeof(NodeMapManager) == 0x90, "Node map manager size");

NodeMapManager* sub_1800ada50(void* storage, const NodeHead& head);
const INodeMap* sub_1800adbb0(NodeMapManager* manager, const NodeHead& head);
unsigned long long sub_1800add10(const NodeHead& head);
NodeMapManager* sub_1800a0510(void* manager) noexcept;

#ifdef XGCORE_EXPORTS
namespace NodeMapDetail {
// Private NodeNameMap layout, checked against its definition in the owning TU.
constexpr unsigned long long SlotHeaderSize = 0x28;
constexpr unsigned long long SlotAlignment = 8;

inline unsigned long long Align(unsigned long long address, unsigned long long alignment) {
    return (address + alignment - 1) & ~(alignment - 1);
}

inline unsigned long long NodeMapSize(const NodeHead& head) {
    auto size = SlotHeaderSize;
    size = Align(size, alignof(int)) + sizeof(int) * head.GetNodeNum();
    size = Align(size, alignof(float));
    size += sizeof(float) * head.GetNodeNum();
    return Align(size, 16);
}

// Original internal callers embed the sizing queries in their construction cursor.
__forceinline unsigned long long ManagerSize(const NodeHead& head) {
    const auto alignment = head.GetAlignment();
    const auto head_size = head.GetSize();
    auto size = Align(sizeof(NodeMapManager), alignment) + head_size;
    const auto slot_size = NodeMapSize(head);
    for (unsigned int i = 0; i < NodeMapManager::SlotCount; ++i)
        size = Align(size, SlotAlignment) + slot_size;
    return Align(size, 16);
}

}  // namespace NodeMapDetail
#endif

}  // namespace Eva
}  // namespace XG
