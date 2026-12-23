#pragma once
// Fixed size block pools exported by xgcore.
#include <stddef.h>
#include "XG/Api.h"
#include "XG/NonCopyable.h"

namespace XG {

// What a FixedSizeAllocator hands out: element size, element count, alignment.
struct FixedSizeAllocatorDesc {
    FixedSizeAllocatorDesc() {}
    FixedSizeAllocatorDesc(size_t element_size_, size_t count_, size_t align_)
        : element_size(element_size_), count(count_), align(align_) {}

    size_t element_size;  // 0x00
    size_t count;         // 0x08
    size_t align;         // 0x10
};

// Memory a pool lives in. The default one has the allocator get its own.
class XGCORE_API FixedSizeAllocatorPoolBuf {
public:
    FixedSizeAllocatorPoolBuf();
    FixedSizeAllocatorPoolBuf(void* buf, size_t size);

    void* GetBuf() const;
    size_t GetSize() const;

private:
    friend class FixedSizeAllocator;

    int tryAlloc(const FixedSizeAllocatorDesc& desc) noexcept;
    void tryRelease();

    int m_external;  // 0x00 set when the caller gave the buffer
    void* m_buf;     // 0x08
    size_t m_size;   // 0x10
};

class XGCORE_API FixedSizeAllocator : public NonCopyable<FixedSizeAllocator> {
    FixedSizeAllocator& operator=(const FixedSizeAllocator&) = delete;  // not exported

public:
    FixedSizeAllocator(const FixedSizeAllocatorDesc& desc, const FixedSizeAllocatorPoolBuf& buf);
    ~FixedSizeAllocator();

    void* Allocate();
    void Deallocate(void* p);
    void Reset();
    int IsFull() const;
    int IsAllocatorFor(const void* p) const;
    size_t GetAllocatedCount() const;
    size_t GetCapacity() const;
    size_t GetElementSizeAligned() const;
    const FixedSizeAllocatorDesc& GetDesc() const;

private:
    size_t m_element_size;           // 0x00 aligned
    size_t m_count;                  // 0x08
    FixedSizeAllocatorPoolBuf m_buf; // 0x10
    void* m_free;                    // 0x28
    void* m_next;                    // 0x30
    size_t m_allocated;              // 0x38
    FixedSizeAllocatorDesc m_desc;   // 0x40
};

// Fallback heap for blocks a pool does not own.
struct XGCORE_API AllocationPolicyXGNew {
    static void* AltAllocate(size_t size, size_t align);
    static void AltDeallocate(void* p);
};

// An STL allocator over a FixedSizeAllocator. GUESS: name. Frees blocks the
// pool does not own through AllocationPolicyXGNew.
template <class T>
class FixedSizeSTLAllocator {
public:
    typedef T value_type;

    explicit FixedSizeSTLAllocator(FixedSizeAllocator* allocator) : m_allocator(allocator) {}
    template <class U>
    FixedSizeSTLAllocator(const FixedSizeSTLAllocator<U>& other) : m_allocator(other.m_allocator) {}

    T* allocate(size_t) { return static_cast<T*>(m_allocator->Allocate()); }
    void deallocate(T* p, size_t) {
        if (m_allocator->IsAllocatorFor(p)) {
            m_allocator->Deallocate(p);
        } else {
            AllocationPolicyXGNew::AltDeallocate(p);
        }
    }

    template <class U>
    bool operator==(const FixedSizeSTLAllocator<U>& other) const { return m_allocator == other.m_allocator; }
    template <class U>
    bool operator!=(const FixedSizeSTLAllocator<U>& other) const { return m_allocator != other.m_allocator; }

    FixedSizeAllocator* m_allocator;
};

}  // namespace XG
