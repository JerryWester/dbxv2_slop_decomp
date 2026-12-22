#pragma once

#include "Eva/EmMath.h"
#include "XG/NonCopyable.h"

namespace XG {
namespace Eva {

struct EMD_GEOMETRY {
    EmVector vectors[3];
    unsigned int name_offset;
    unsigned short unk34;
    unsigned short mesh_group_count;
    unsigned int mesh_group_table_offset;
};

struct EMD_MESH_GROUP;
class ModelGeometry;
class ModelGeometryGroupCore;
class ModelMeshGroupCore;
class Skeleton;

class XGCORE_API ModelGeometryCore : public NonCopyable<ModelGeometryCore> {
    ModelGeometryCore& operator=(const ModelGeometryCore&) = delete;  // not exported

public:
    // Buffer-release exceptions propagate in the target (no termination handler).
    ~ModelGeometryCore() noexcept(false);
    const ModelMeshGroupCore* GetMeshGroup(unsigned int index) const;

private:
    friend class ModelGeometry;
    friend class ModelGeometryGroupCore;
    friend class Skeleton;
    friend unsigned long long sub_1800a9d90(const ModelGeometryCore* core);
    ModelGeometryCore(const EMD_GEOMETRY* geometry, const void* base);

    EmVector m_vectors[3];
    unsigned int m_mesh_group_count;
    char* m_name;
    ModelMeshGroupCore** m_mesh_groups;
};

static_assert(sizeof(ModelGeometryCore) == 0x50, "Geometry core size");

// Size of the geometry header, its name, and its aligned mesh groups.
unsigned long long sub_1800ab1b0(const EMD_GEOMETRY* geometry, const void* base);

}  // namespace Eva
}  // namespace XG
