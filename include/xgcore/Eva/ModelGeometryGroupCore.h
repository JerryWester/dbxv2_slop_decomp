#pragma once

#include "XG/Api.h"

namespace XG {
namespace Eva {

struct EMD_GEOMETRY_GROUP {
    unsigned short unk00;
    unsigned short geometry_count;
    unsigned int geometry_table_offset;
};

class ModelCore;
class ModelGeometryCore;

class XGCORE_API ModelGeometryGroupCore {
public:
    // The target permits child cleanup to unwind without a termination handler.
    ~ModelGeometryGroupCore() noexcept(false);
    const ModelGeometryCore* GetGeometry(unsigned int index) const;

    unsigned int geometry_count;
    ModelGeometryCore** geometries;

private:
    friend class ModelCore;
    ModelGeometryGroupCore(const EMD_GEOMETRY_GROUP* group, const void* base);
};

static_assert(sizeof(ModelGeometryGroupCore) == 0x10, "Geometry group core size");

// Size of the group header, pointer table, and its aligned child geometry.
unsigned long long sub_1800aaec0(const EMD_GEOMETRY_GROUP* group, const void* base);

}  // namespace Eva
}  // namespace XG
