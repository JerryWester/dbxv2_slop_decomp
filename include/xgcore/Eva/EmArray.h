#pragma once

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

}  // namespace Eva
}  // namespace XG
