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
        if ((handle >> 24) != m_magic) return nullptr;
        unsigned int slot = handle & 0xfffff;
        unsigned int generation = (handle >> 20) & 0xf;
        if (m_generation[slot] != generation) return nullptr;
        return &m_entries[slot];
    }

    Entry* m_head;                 // 0x00
    Entry* m_tail;                 // 0x08
    Entry* m_iterator;             // 0x10
    Entry* m_entries;              // 0x18
    unsigned int* m_free;          // 0x20
    unsigned char* m_generation;   // 0x28
    unsigned char* m_used;         // 0x30
    unsigned int m_capacity;       // 0x38
    unsigned int m_count;          // 0x3c
    unsigned int m_magic;          // 0x40
    unsigned char m_unk44[0x80 - 0x44];
    unsigned int m_next_magic;     // 0x80
};

class XGCORE_API EmMaterialContainerList {
public:
    class Internal {
    public:
        int m_count;  // 0x00  GUESS: containers in the list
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
