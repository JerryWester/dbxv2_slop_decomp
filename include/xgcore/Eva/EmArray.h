#pragma once
#ifdef XGCORE_EXPORTS
#include "XG/Heap.h"
#endif

namespace XG {
namespace Eva {

// Growable pointer array. Every instantiation's Reserve folds to sub_180030e70.
template <class T>
struct EmPtrArray {
    void Reserve(unsigned int capacity);  // sub_180030e70

    T*& operator[](unsigned int index) { return m_data[index]; }
    T* const& operator[](unsigned int index) const { return m_data[index]; }

    T** m_data;               // 0x00
    unsigned int m_capacity;  // 0x08
    unsigned int m_count;     // 0x0c
};


#ifdef XGCORE_EXPORTS
// An EmPtrArray that owns its storage (the containers' shader and declaration lists).
template <class T>
struct EmOwnedPtrArray : EmPtrArray<T> {
    EmOwnedPtrArray() {
        this->m_data = static_cast<T**>(xgHeapAlloc(sizeof(T*), 16));
        this->m_capacity = 1;
        this->m_count = 0;
    }
    ~EmOwnedPtrArray() {
        if (this->m_data) xgHeapFree(this->m_data);
    }
    void Add(T* item) {
        if (this->m_count == this->m_capacity) this->Reserve(this->m_capacity * 2);
        this->m_data[this->m_count] = item;
        ++this->m_count;
    }
    // Releases and uninstantiates every item (sub_1800b7880; folds for every T).
    __declspec(noinline) void ReleaseAll();
};
#endif

}  // namespace Eva
}  // namespace XG
