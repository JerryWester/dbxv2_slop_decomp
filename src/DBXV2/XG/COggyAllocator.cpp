#include "XG/COggyAllocator.h"
#include "XG/COggyTexture.h"
#include "XG/Heap.h"

namespace XG {

COggyAllocator::COggyAllocator() {
    m_initialized = 0;
    m_block_count = 0;
}

inline COggyAllocator::~COggyAllocator() {
    if (!m_initialized) {
        m_initialized = 0;
        m_block_count = 0;
    }
}

void COggyAllocator::Initialize() {
    if (!m_initialized) {
        m_block_count = 0;
    }
    m_initialized = 1;
}

void COggyAllocator::GetCallbacks(OggyAllocatorCallbacks* callbacks) {
    callbacks->context = this;
    callbacks->allocate = Allocate;
    callbacks->free = Free;
}

void* COggyAllocator::Allocate(void* context, unsigned __int64 size, unsigned __int64* allocated_size) {
    *allocated_size = size;
    ++static_cast<COggyAllocator*>(context)->m_block_count;
    return HeapAlloc(nullptr, -1, nullptr, static_cast<unsigned int>(size), 16);
}

void COggyAllocator::Free(void* context, void* p) {
    --static_cast<COggyAllocator*>(context)->m_block_count;
    HeapFree(p);
}

inline void OggyTextureHeap::Clear() {
    if (m_data) {
        delete[] m_data;
        m_data = nullptr;
        m_size = 0;
    }
}

OggyTextureHeap::OggyTextureHeap() {
    m_data = nullptr;
    m_size = 0;
}

inline OggyTextureHeap::~OggyTextureHeap() { Clear(); }

void OggyTextureHeap::Allocate(unsigned int size) {
    Clear();
    if (size != 0) {
        m_data = new (nullptr, -1, nullptr) char[size];
        m_size = size;
    }
}

void OggyTextureHeap::Free() { Clear(); }

}  // namespace XG
