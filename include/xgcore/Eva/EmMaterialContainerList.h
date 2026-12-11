#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {

class EmMaterialContainer;

struct EmMaterialContainerData {
    EmMaterialContainer* container;  // 0x00
    unsigned int handle;             // 0x08
};

// Handle table: handle = magic << 24 | generation << 20 | slot. Shared template, so its
// out-of-line members are anonymous (sub_1800305b0 Add, sub_180030460 Remove).
struct EmMaterialHandleTable {
    struct Entry {
        Entry* prev;                    // 0x00
        EmMaterialContainerData data;   // 0x08
        Entry* next;                    // 0x18
    };

    unsigned int Add();              // sub_1800305b0
    void Remove(unsigned int handle);  // sub_180030460

    Entry* Find(unsigned int handle) const {
        if ((handle >> 24) != m_pool.m_magic) return nullptr;
        unsigned int slot = handle & 0xfffff;
        unsigned int generation = (handle >> 20) & 0xf;
        if (m_pool.m_generation[slot] != generation) return nullptr;
        return &m_pool.m_entries[slot];
    }

    // GUESS: name. The slot pool behind the handles: constructed and
    // destroyed out of line (sub_180030770 / sub_1800306f0).
    struct Pool {
        explicit Pool(unsigned int capacity);
        ~Pool();
        Entry* m_entries;              // 0x00 (table 0x18)
        unsigned int* m_free;          // 0x08
        unsigned char* m_generation;   // 0x10
        unsigned char* m_used;         // 0x18
        unsigned int m_capacity;       // 0x20
        unsigned int m_count;          // 0x24
        unsigned int m_magic;          // 0x28
        unsigned char m_unk2c[0x68 - 0x2c];
    };

    explicit EmMaterialHandleTable(unsigned int capacity) : m_pool(capacity) {}

    Entry* m_head;                 // 0x00
    Entry* m_tail;                 // 0x08
    Entry* m_iterator;             // 0x10
    Pool m_pool;                   // 0x18
    unsigned int m_next_magic;     // 0x80
};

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
    friend class EmDraw;
    static EmMaterialContainerList* m_pInstance;
};

}  // namespace Eva
}  // namespace XG
