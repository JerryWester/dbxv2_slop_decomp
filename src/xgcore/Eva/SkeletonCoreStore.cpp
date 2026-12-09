#include "Eva/SkeletonCoreStore.h"
#include "Eva/Skeleton.h"

#include <new>

struct SkeletonCoreStorage {
    std::size_t bytes;
};

inline void* operator new(std::size_t, SkeletonCoreStorage storage) noexcept {
    return xgHeapAlloc(storage.bytes, 16);
}

inline void operator delete(void* address, SkeletonCoreStorage) noexcept {
    xgHeapFree(address);
}

namespace XG {
namespace Eva {

SkeletonCoreStore* dat_1805f7f10;

__declspec(noinline) SkeletonCore* SkeletonCoreStore::Allocate(const ESK_HEADER* header, unsigned int key) {
    return new (SkeletonCoreStorage{static_cast<std::size_t>(sub_1800b1870(header))}) SkeletonCore(header, key);
}

SkeletonCore* sub_1800b0850(SkeletonCoreStore* store, const ESK_HEADER* header, unsigned int key) {
    if (key) {
        EmScopedLock lock(store->m_lock);
        const auto found = store->m_cores.find(key);
        if (found != store->m_cores.end()) {
            auto* core = found->second;
            ++core->m_ref_count;
            return core;
        }

        auto* core = SkeletonCoreStore::Allocate(header, key);
        if (core) {
            try {
                const std::map<unsigned int, SkeletonCore*>::value_type entry(key, core);
                store->m_cores.emplace(entry);
            } catch (...) {
                core->~SkeletonCore();
                xgHeapFree(core);
                throw;
            }
        }
        return core;
    }
    return SkeletonCoreStore::Allocate(header, 0);
}

void sub_1800b0970(SkeletonCoreStore* store, SkeletonCore* core) {
    {
        EmScopedLock lock(store->m_lock);
        --core->m_ref_count;
        // The target rechecks the shared count after the decrement.
        if (core->m_ref_count.load() > 0)
            return;
        if (core->m_flags) {
            const auto found = store->m_cores.find(core->m_flags);
            if (found != store->m_cores.end())
                store->m_cores.erase(found);
        }
    }
    sub_1800b1c20(core);
    xgHeapFree(core);
}

}  // namespace Eva
}  // namespace XG
