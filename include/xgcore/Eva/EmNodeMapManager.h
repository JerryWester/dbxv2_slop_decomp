#pragma once

#include "Eva/EmNodeNameMap.h"
#include <cstddef>

namespace XG {
namespace Eva {

class XGCORE_API EmNodeThruMap : public IEmNodeMap {
public:
    EmNodeThruMap();
    ~EmNodeThruMap() override;
    int Map(int index) const override;
    int IsThrough() const override { return 1; }
};

class XGCORE_API EmNodeMapManager {
public:
    EmNodeMapManager(const EMO_NODE_HEAD* head, int use_heap);
    virtual void Uninstantiate();
    virtual ~EmNodeMapManager();

    // Caller-provided storage must be 16-byte aligned and sized by CalcHeapSize().
    static EmNodeMapManager* Instantiate(const char* file, int line, const char* name,
                                         const EMO_NODE_HEAD* head, void* heap);
    static unsigned long long CalcHeapSize(const EMO_NODE_HEAD* head);
    const IEmNodeMap* GetNodeMap(const EMO_NODE_HEAD* head);
    int IsUseHeap() const;

protected:
    static void* operator new(std::size_t, void* heap) { return heap; }
    static void* operator new(std::size_t, const char* file, int line, const char* name,
                              const EMO_NODE_HEAD* head) noexcept;
    static void operator delete(void* p, const char*, int, const char*, const EMO_NODE_HEAD*);
    static void operator delete(void* p);

private:
    enum { SlotCount = 16 };
    static EmNodeThruMap s_ThruMap;

    const EMO_NODE_HEAD* m_head;
    EmNodeNameMap* m_maps[SlotCount];
    int m_oldest;
    int m_next;
    int m_use_heap;
};

static_assert(sizeof(EmNodeMapManager) == 0xa0, "Node map manager size");

}  // namespace Eva
}  // namespace XG
