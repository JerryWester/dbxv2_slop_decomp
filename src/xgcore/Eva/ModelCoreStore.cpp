#include "Eva/EmHandlePool.h"
#include "Eva/ModelCoreStore.h"
#include "Eva/ModelCore.h"
#include "Eva/ModelGeometryGroupCore.h"

#include <cstring>
#include <intrin.h>
#include <new>

namespace XG {
namespace Eva {

ModelCoreStore* dat_1805f7f08;

template <class T>
static const T* tableEntry(const EMD_HEADER* header, unsigned int table_offset, unsigned int index) {
    if (index >= header->group_count || !table_offset)
        return nullptr;
    const char* base = reinterpret_cast<const char*>(header);
    const auto* table = reinterpret_cast<const unsigned int*>(base + table_offset);
    if (!table)
        return nullptr;
    const unsigned int offset = table[index];
    return offset ? reinterpret_cast<const T*>(base + offset) : nullptr;
}

__declspec(noinline) unsigned long long CalcModelCoreSize(const EMD_HEADER* header) {
    unsigned long long size = sizeof(ModelCore);
    if (!header || !header->group_count)
        return size;

    const auto table_size = header->group_count * sizeof(void*);
    size += table_size;
    for (unsigned int i = 0; i < header->group_count; ++i) {
        const auto* group = tableEntry<EMD_GEOMETRY_GROUP>(header, header->group_table_offset, i);
        if (group)
            size = ((size + 15) & ~15ULL) + detail::modelGeometryGroupSize(group, header);
    }

    size = ((size + 7) & ~7ULL) + table_size;
    for (unsigned int i = 0; i < header->group_count; ++i) {
        const auto* name = tableEntry<char>(header, header->group_name_table_offset, i);
        if (name)
            size += std::strlen(name) + 1;
    }
    return (size + 15) & ~15ULL;
}

__declspec(noinline) ModelCore* ModelCoreStore::Allocate(const EMD_HEADER* header, unsigned int key) {
    void* storage = xgHeapAlloc(CalcModelCoreSize(header), 16);
    if (!storage)
        return nullptr;
    try {
        return ::new (storage) ModelCore(header, key);
    } catch (...) {
        xgHeapFree(storage);
        throw;
    }
}

ModelCore* sub_1800aa660(ModelCoreStore* store, const EMD_HEADER* header, unsigned int key) {
    if (!key)
        return ModelCoreStore::Allocate(header, 0);

    EmScopedLock lock(store->m_lock);
    const auto found = store->m_cores.find(key);
    if (found != store->m_cores.end()) {
        auto* core = found->second;
        _InterlockedIncrement(&core->ref_count);
        return core;
    }

    auto* core = ModelCoreStore::Allocate(header, key);
    if (core) {
        try {
            store->m_cores.emplace(key, core);
        } catch (...) {
            core->~ModelCore();
            xgHeapFree(core);
            throw;
        }
    }
    return core;
}

void sub_1800aa780(ModelCoreStore* store, ModelCore* core) {
    {
        EmScopedLock lock(store->m_lock);
        _InterlockedDecrement(&core->ref_count);
        if (core->ref_count > 0)
            return;
        if (core->flags) {
            const auto found = store->m_cores.find(core->flags);
            if (found != store->m_cores.end())
                store->m_cores.erase(found);
        }
    }
    core->~ModelCore();
    xgHeapFree(core);
}

}  // namespace Eva
}  // namespace XG
