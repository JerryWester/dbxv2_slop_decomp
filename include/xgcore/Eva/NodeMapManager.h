#pragma once

#include "XG/Api.h"

namespace XG {
namespace Eva {

struct Transform;
class NodeNameMap;

class NodeHead {
public:
    virtual unsigned int GetNodeNum() const = 0;
    virtual const char* GetNodeName(unsigned int index) const = 0;
    virtual int FindNodeIndex(const char* name) const;
    virtual int GetBaseNodeIndex() const = 0;
    virtual void SetBaseNodeIndex(int index) = 0;
    virtual const Transform* GetBindTransforms() const = 0;
    virtual unsigned int GetCRC32() const = 0;
    virtual unsigned int GetAdler32() const = 0;
    virtual unsigned long long GetAlignment() const = 0;
    virtual unsigned long long GetSize() const = 0;
    virtual NodeHead* Clone(void* storage) const = 0;
    virtual void Release() { this->~NodeHead(); }
    virtual ~NodeHead() = default;
};

class INodeMap {
public:
    virtual ~INodeMap();
    virtual int Map(int index) const = 0;
    virtual float GetScale(int index) const = 0;
    virtual int IsThrough() const = 0;
};

class XGCORE_API NodeMapManager {
public:
    enum { SlotCount = 16 };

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

}  // namespace Eva
}  // namespace XG
