#pragma once
#include "XG/Api.h"
#include "Eva/EmHandlePool.h"

namespace XG {
namespace Afx {
class EvaCoreEvent;
}
namespace Eva {

class EmDrawContext;
class EmMaterialContainer;
class ModelMeshGroup;

struct EmMaterialContainerData {
    EmMaterialContainer* container;  // 0x00
    unsigned int handle;             // 0x08
};

struct EmMaterialListEntry {
    EmMaterialListEntry* prev;     // 0x00
    EmMaterialContainerData data;  // 0x08
    EmMaterialListEntry* next;     // 0x18
};

template <>
struct EmHandleMagic<EmMaterialListEntry> {
    enum { value = 0xfe };
};

// Handle pool whose live entries are also linked in insertion order.
struct EmMaterialHandleTable {
    typedef EmMaterialListEntry Entry;

    unsigned int Add();
    void Remove(unsigned int handle);

    explicit EmMaterialHandleTable(unsigned int capacity) : m_pool(capacity) {}

    Entry* m_head;                 // 0x00
    Entry* m_tail;                 // 0x08
    Entry* m_iterator;             // 0x10
    EmHandlePool<Entry> m_pool;    // 0x18
    unsigned int m_magic;          // 0x80  checked by Remove before the list is searched
};

static_assert(sizeof(EmMaterialHandleTable) == 0x88, "EmMaterialHandleTable size");

class XGCORE_API EmMaterialContainerList {
public:
    class Internal {
    public:
        Internal() : m_count(0), m_pending(0) {}
        // The list's destructor folds the pending count in before freeing.
        ~Internal() {
            m_count += m_pending;
            m_pending = 0;
        }
        int m_count;    // 0x00  GUESS: containers in the list
        int m_pending;  // 0x04  GUESS
    };

    EmMaterialContainerList(unsigned int capacity);
    virtual ~EmMaterialContainerList();

    static EmMaterialContainerList* GetInstance();
    static void Initialize(unsigned int capacity);
    static void Finalize();

    unsigned int AddMaterialContainer(EmMaterialContainer* container);
    void Remove(unsigned int handle);
    EmMaterialContainerData* GetMaterial(unsigned int handle);
    EmMaterialContainerData* GetFirst();
    EmMaterialContainerData* GetNext();
    unsigned int GetNum();
    Internal* GetInternal() const;

    EmMaterialHandleTable m_table;  // 0x08
    Internal* m_internal;           // 0x90

private:
    friend class EmMeshGroup;
    friend class EmMaterialContainer;
    friend class EmDraw;
    friend class Afx::EvaCoreEvent;  // LTCG inlined GetInstance
    friend void sub_1800abff0(EmDrawContext* context, ModelMeshGroup* group);
    static EmMaterialContainerList* m_pInstance;
};

}  // namespace Eva
}  // namespace XG
