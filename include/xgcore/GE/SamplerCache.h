#pragma once
// The samplers that CreateSampler shares, by their description. GUESS: all names.
#include <map>
#include <windows.h>
#include "GE/Resource.h"

namespace XG {
namespace GE {

bool operator<(const SamplerCreationDesc& a, const SamplerCreationDesc& b);  // sub_1800ebb00

// Nodes of a map from a pool of blocks.
template <class T>
struct PoolAllocator {
    typedef T value_type;

    PoolAllocator(void* pool) : m_pool(pool) {}
    template <class U>
    PoolAllocator(const PoolAllocator<U>& other) : m_pool(other.m_pool) {}
    T* allocate(size_t count);
    void deallocate(T* p, size_t count);

    void* m_pool;
};

typedef std::map<SamplerCreationDesc, Sampler*, std::less<SamplerCreationDesc>,
                 PoolAllocator<std::pair<const SamplerCreationDesc, Sampler*>>> SamplerMap;

struct PlatformResourcePool {
    PlatformResourcePool();  // sub_1800eaad0
    // The sampler with one more reference, or null. One that nobody holds any
    // more is dropped here instead of being given out again.
    Sampler* Find(const SamplerCreationDesc& desc);
    void Collect();
    int Add(const SamplerCreationDesc& desc, Sampler* sampler) {
        if (!sampler) return 0;
        return m_samplers.emplace(desc, sampler).second ? 1 : 0;
    }

    void* m_allocator;      // +0x00
    SamplerMap m_samplers;  // +0x08
};
static_assert(sizeof(PlatformResourcePool) == 0x20, "PlatformResourcePool size");

class ScopedCS {
public:
    explicit ScopedCS(CRITICAL_SECTION& cs) : m_cs(&cs) {
        EnterCriticalSection(m_cs);
    }
    ~ScopedCS() {
        LeaveCriticalSection(m_cs);
    }

private:
    CRITICAL_SECTION* m_cs;
};

struct PlatformResourceManager {
    PlatformResourceManager() : m_pool(nullptr) {
        InitializeCriticalSectionAndSpinCount(&m_cs, 0);
    }
    ~PlatformResourceManager() {
        DeleteCriticalSection(&m_cs);
    }

    void Finalize();  // sub_1800ead30
    // Nonzero if the pool did not have such a sampler yet.
    int Add(const SamplerCreationDesc& desc, Sampler* sampler);

    void Collect() {
        EnterCriticalSection(&m_cs);
        if (m_pool) {
            m_pool->Collect();
        }
        LeaveCriticalSection(&m_cs);
    }

    void LostDevice() {
        ScopedCS lock(m_cs);
    }

    void ResetDevice() {
        ScopedCS lock(m_cs);
    }

    CRITICAL_SECTION m_cs;       // 0x00
    PlatformResourcePool* m_pool;  // 0x28
};

}  // namespace GE
}  // namespace XG
