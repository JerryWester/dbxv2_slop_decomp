#pragma once
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Lobby {

namespace Utility {

// Slot table: m_items[id] holds the object for an id, m_ids[0..m_count) lists the
// live ids in insertion order. Every accessor is inlined into the owner's virtuals.
template <class T>
class CDataManager {
public:
    CDataManager() : m_capacity(0), m_count(0), m_ids(nullptr), m_items(nullptr) {}
    virtual ~CDataManager() { Release(); }

    void Release() {
        if (m_items) {
            delete[] m_items;
            m_items = nullptr;
        }
        if (m_ids) {
            delete[] m_ids;
            m_ids = nullptr;
        }
        m_capacity = 0;
        m_count = 0;
    }

    void Initialize(unsigned int capacity) {
        if (m_items) {
            delete[] m_items;
            m_items = nullptr;
        }
        if (m_ids) {
            delete[] m_ids;
            m_ids = nullptr;
        }
        m_count = 0;
        m_capacity = capacity;
        m_ids = XG_NEW unsigned int[m_capacity];
        m_items = XG_NEW T*[m_capacity];
        Clear();
    }

    void Clear() {
        for (unsigned int i = 0; i < m_capacity; ++i) {
            m_ids[i] = -1;
            m_items[i] = nullptr;
        }
        m_count = 0;
    }

    int IsValid() const { return m_capacity > 0; }
    unsigned int GetCapacity() const { return m_capacity; }
    unsigned int GetCount() const { return m_count; }

    int GetId(unsigned int index) const {
        if (index < m_count) {
            return m_ids[index];
        }
        return -1;
    }

    int IsExist(unsigned int id) const {
        if (m_items != nullptr && id < m_capacity && m_items[id] != nullptr) {
            return 1;
        }
        return 0;
    }

    T* Get(unsigned int id) const {
        if (id != -1 && IsExist(id)) {
            return m_items[id];
        }
        return nullptr;
    }

    int FindEmpty() const {
        int id = -1;
        for (unsigned int i = 0; i < m_capacity; ++i) {
            if (m_items[i] == nullptr) {
                id = i;
                break;
            }
        }
        return id;
    }

    // The id of the new object, -1 without room.
    int Add(T* item) {
        unsigned int id = FindEmpty();
        if (id < m_capacity) {
            m_items[id] = item;
            m_ids[m_count] = id;
            ++m_count;
            return id;
        }
        return -1;
    }

    void Remove(unsigned int id) {
        if (m_items != nullptr && id < m_capacity && m_items[id] != nullptr) {
            m_items[id] = nullptr;
            for (unsigned int i = 0; i < m_count; ++i) {
                if (m_ids[i] == id) {
                    for (unsigned int j = i + 1; j < m_count; ++j) {
                        m_ids[j - 1] = m_ids[j];
                    }
                    break;
                }
            }
            --m_count;
        }
    }

    unsigned int m_capacity;  // +0x08 (parent +0x10)
    unsigned int m_count;     // +0x0c (parent +0x14)
    unsigned int* m_ids;             // +0x10 (parent +0x18)
    T** m_items;              // +0x18 (parent +0x20)
};

}  // namespace Utility

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
