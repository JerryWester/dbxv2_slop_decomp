#include "Eva/EmMaterialContainerList.h"
#include "XG/Heap.h"

namespace XG {
namespace Eva {

unsigned int EmMaterialHandleTable::Add() {
    unsigned int handle = m_pool.Add();
    if (handle != (unsigned int)-1) {
        Entry* entry = m_pool.Find(handle);
        entry->next = nullptr;
        if (!m_head) {
            entry->prev = nullptr;
            m_head = entry;
        } else {
            entry->prev = m_tail;
            m_tail->next = entry;
        }
        m_tail = entry;
    }
    return handle;
}

void EmMaterialHandleTable::Remove(unsigned int handle) {
    unsigned int magic = handle >> 24;
    if (magic != m_magic || m_pool.m_count == 0) return;
    Entry* target = m_pool.Find(handle);
    for (Entry* entry = m_head; entry; entry = entry->next) {
        if (entry == target) {
            if (entry->prev)
                entry->prev->next = entry->next;
            else
                m_head = entry->next;
            if (entry->next)
                entry->next->prev = entry->prev;
            else
                m_tail = entry->prev;
            if (m_head) m_head->prev = nullptr;
            if (m_tail) m_tail->next = nullptr;
            break;
        }
    }

    m_pool.m_cs.Enter();
    if (magic == m_pool.m_magic && m_pool.m_count) {
        unsigned int slot = handle & 0xfffff;
        unsigned int generation = (handle >> 20) & 0xf;
        if (m_pool.m_generation[slot] == generation) {
            m_pool.m_used[slot] = 0;
            m_pool.m_generation[slot] = (generation + 1) & 0xf;
            m_pool.m_free[m_pool.m_free_tail] = slot;
            m_pool.m_free_tail = (m_pool.m_free_tail + 1) & (m_pool.m_capacity - 1);
            --m_pool.m_count;
        }
    }
    m_pool.m_cs.Leave();
}

EmMaterialContainerList::EmMaterialContainerList(unsigned int capacity) : m_table(capacity) {
    m_table.m_magic = 0xfe;
    m_table.m_head = nullptr;
    m_table.m_tail = nullptr;
    m_table.m_iterator = nullptr;
    m_internal = XG_NEW Internal();
}

EmMaterialContainerList::~EmMaterialContainerList() {
    if (m_internal) {
        delete m_internal;
    }
}

void EmMaterialContainerList::Initialize(unsigned int capacity) {
    if (!m_pInstance) {
        m_pInstance = XG_NEW EmMaterialContainerList(capacity);
    }
}

EmMaterialContainerList::Internal* EmMaterialContainerList::GetInternal() const { return m_internal; }

unsigned int EmMaterialContainerList::GetNum() { return m_table.m_pool.m_count; }

EmMaterialContainerList* EmMaterialContainerList::GetInstance() { return m_pInstance; }

void EmMaterialContainerList::Finalize() {
    if (m_pInstance) {
        delete m_pInstance;
        m_pInstance = nullptr;
    }
}

static inline EmMaterialHandleTable::Entry* findMaterialEntry(const EmMaterialContainerList* list,
                                                              unsigned int handle) {
    if ((handle >> 24) != list->m_table.m_pool.m_magic) return nullptr;
    unsigned int slot = handle & 0xfffff;
    unsigned int generation = (handle >> 20) & 0xf;
    if (list->m_table.m_pool.m_generation[slot] != generation) return nullptr;
    return &list->m_table.m_pool.m_entries[slot];
}

unsigned int EmMaterialContainerList::AddMaterialContainer(EmMaterialContainer* container) {
    unsigned int handle = m_table.Add();
    EmMaterialContainerData* data = GetMaterial(handle);
    data->container = container;
    data->handle = handle;
    return handle;
}

void EmMaterialContainerList::Remove(unsigned int handle) { m_table.Remove(handle); }

EmMaterialContainerData* EmMaterialContainerList::GetMaterial(unsigned int handle) {
    return &findMaterialEntry(this, handle)->data;
}

EmMaterialContainerData* EmMaterialContainerList::GetFirst() {
    if (m_table.m_pool.m_count == 0) {
        m_table.m_iterator = nullptr;
        return nullptr;
    }
    m_table.m_iterator = m_table.m_head;
    return &m_table.m_head->data;
}

EmMaterialContainerData* EmMaterialContainerList::GetNext() {
    if (!m_table.m_iterator) return nullptr;
    m_table.m_iterator = m_table.m_iterator->next;
    if (!m_table.m_iterator) return nullptr;
    return &m_table.m_iterator->data;
}

}  // namespace Eva
}  // namespace XG
