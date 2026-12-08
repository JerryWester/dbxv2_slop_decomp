#include "Eva/ModelCore.h"

#include <cstdint>
#include <cstring>
#include <new>

namespace XG {
namespace Eva {

struct EMD_GEOMETRY_GROUP;

class ModelGeometryCore {
public:
    ~ModelGeometryCore();
};

class ModelGeometryGroupCore {
public:
    unsigned int geometry_count;
    ModelGeometryCore** geometries;

private:
    friend class ModelCore;
    ModelGeometryGroupCore(const EMD_GEOMETRY_GROUP* group, const void* base);
};

unsigned long long sub_1800aaec0(const EMD_GEOMETRY_GROUP* group, const void* base);

template <class T>
static __forceinline const T* groupEntry(const EMD_HEADER* header, unsigned int index,
                                         unsigned int table_offset) {
    if (index >= header->group_count || !table_offset)
        return nullptr;
    const auto* base = reinterpret_cast<const char*>(header);
    const auto* table = reinterpret_cast<const unsigned int*>(base + table_offset);
    if (!table)
        return nullptr;
    const unsigned int offset = table[index];
    return offset ? reinterpret_cast<const T*>(base + offset) : nullptr;
}

ModelCore::ModelCore(const EMD_HEADER* header, unsigned int options)
    : flags(options), ref_count(1), group_count(0), groups(nullptr), group_names(nullptr) {
    if (!header)
        return;
    group_count = header->group_count;
    if (!group_count)
        return;

    const auto address = reinterpret_cast<std::uintptr_t>(this) + sizeof(ModelCore);
    groups = reinterpret_cast<ModelGeometryGroupCore**>((address + 7) & ~std::uintptr_t(7));
    auto* storage = reinterpret_cast<char*>(groups + group_count);
    for (unsigned int i = 0; i < group_count; ++i) {
        const auto* group = groupEntry<EMD_GEOMETRY_GROUP>(header, i, header->group_table_offset);
        if (group) {
            storage = reinterpret_cast<char*>((reinterpret_cast<std::uintptr_t>(storage) + 15)
                                               & ~std::uintptr_t(15));
            groups[i] = ::new (storage) ModelGeometryGroupCore(group, header);
            storage += sub_1800aaec0(group, header);
        } else {
            groups[i] = nullptr;
        }
    }

    group_names = reinterpret_cast<char**>((reinterpret_cast<std::uintptr_t>(storage) + 7)
                                            & ~std::uintptr_t(7));
    auto* output = reinterpret_cast<char*>(group_names + group_count);
    for (unsigned int i = 0; i < group_count; ++i) {
        const char* name = groupEntry<char>(header, i, header->group_name_table_offset);
        if (name) {
            group_names[i] = output;
            output += std::strlen(name) + 1;
            std::strcpy(group_names[i], name);
        } else {
            group_names[i] = nullptr;
        }
    }
}

ModelCore::~ModelCore() {
    if (!groups)
        return;
    for (unsigned int i = 0; i < group_count; ++i) {
        auto* group = groups[i];
        if (group && group->geometries) {
            for (unsigned int j = 0; j < group->geometry_count; ++j) {
                auto* geometry = group->geometries[j];
                if (geometry)
                    geometry->~ModelGeometryCore();
            }
        }
    }
}

const char* ModelCore::GetGeometryGroupName(unsigned int index) const {
    return index < group_count ? group_names[index] : nullptr;
}

int ModelCore::FindGeometryGroupIndex(const char* name) const {
    const unsigned int count = group_count;
    for (unsigned int i = 0; i < count; ++i) {
        const char* group_name = group_names[i];
        if (group_name && _stricmp(name, group_name) == 0)
            return i;
    }
    return -1;
}

}  // namespace Eva
}  // namespace XG
