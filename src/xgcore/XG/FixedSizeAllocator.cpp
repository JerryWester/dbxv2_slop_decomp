#include "XG/FixedSizeAllocator.h"
#include "XG/Heap.h"
#include <algorithm>

// NON_MATCHING: tryAlloc, tryRelease and ~FixedSizeAllocator each retain one
// seven-byte load of g_heap into rcx. Retail LTCG omitted the unused heap
// receiver. All other instructions agree after accounting for branch offsets.
// Keep the shared heap interface rather than changing its ABI for this unit.
namespace XG {

FixedSizeAllocatorPoolBuf::FixedSizeAllocatorPoolBuf()
    : m_external(0), m_buf(nullptr), m_size(0) {}

FixedSizeAllocatorPoolBuf::FixedSizeAllocatorPoolBuf(void* buf, size_t size)
    : m_external(1), m_buf(buf), m_size(size) {}

int FixedSizeAllocatorPoolBuf::tryAlloc(const FixedSizeAllocatorDesc& desc) noexcept {
    if (!m_external) {
        size_t stride = ((desc.element_size - 1) + desc.align) & ~(desc.align - 1);
        m_size = (stride > sizeof(void*) ? stride : sizeof(void*)) * desc.count;
        m_buf = XG_NEW_ALIGNED(desc.align) unsigned char[m_size];
        if (!m_buf) {
            m_size = 0;
            return 0;
        }
    }
    return 1;
}

void FixedSizeAllocatorPoolBuf::tryRelease() {
    if (!m_external) {
        if (m_buf) {
            delete[] static_cast<unsigned char*>(m_buf);
            m_buf = nullptr;
        }
        m_size = 0;
    }
}

FixedSizeAllocator::FixedSizeAllocator(const FixedSizeAllocatorDesc& desc,
                                     const FixedSizeAllocatorPoolBuf& buf)
    : m_element_size((std::max)(size_t(8), ((desc.element_size - 1) + desc.align) & ~(desc.align - 1))),
      m_count(desc.count), m_buf(buf), m_free(nullptr), m_allocated(0), m_desc(desc) {
    m_buf.tryAlloc(desc);
    m_next = m_buf.m_buf;
}

FixedSizeAllocator::~FixedSizeAllocator() { m_buf.tryRelease(); }

void* FixedSizeAllocator::Allocate() {
    if (m_allocated == m_count)
        return nullptr;
    void* result;
    if (!m_free) {
        result = m_next;
        m_next = static_cast<unsigned char*>(m_next) + m_element_size;
    } else {
        result = m_free;
        m_free = *static_cast<void**>(m_free);
    }
    ++m_allocated;
    return result;
}

void FixedSizeAllocator::Deallocate(void* p) {
    *static_cast<void**>(p) = m_free;
    m_free = p;
    if (!--m_allocated)
        Reset();
}

void FixedSizeAllocator::Reset() {
    m_free = nullptr;
    m_next = m_buf.m_buf;
    m_allocated = 0;
}

int FixedSizeAllocator::IsFull() const { return m_allocated == m_count; }

int FixedSizeAllocator::IsAllocatorFor(const void* p) const {
    return m_buf.m_buf <= p && p < static_cast<unsigned char*>(m_buf.m_buf) + m_buf.m_size;
}

const FixedSizeAllocatorDesc& FixedSizeAllocator::GetDesc() const { return m_desc; }

}  // namespace XG
