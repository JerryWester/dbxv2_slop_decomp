#pragma once

#include "XG/Api.h"
#include "XG/NonCopyable.h"

namespace XG {
namespace Eva {

class ModelGeometryCore;
class ModelGeometryGroup;
class ModelMeshGroup;

class XGCORE_API ModelGeometry : public NonCopyable<ModelGeometry> {
    ModelGeometry& operator=(const ModelGeometry&) = delete;  // not exported

public:
    ~ModelGeometry();
    const ModelGeometryCore* GetCore() const;
    int GetNodeIndex() const;
    unsigned int GetMeshGroupNum() const;
    const ModelMeshGroup* GetMeshGroup(unsigned int index) const;

    ModelGeometryCore* core;
    unsigned int mesh_group_count;
    int unk0c;
    ModelMeshGroup** mesh_groups;

private:
    friend class ModelGeometryGroup;
    ModelGeometry(ModelGeometryCore* core);
};

static_assert(sizeof(ModelGeometry) == 0x18, "Runtime geometry size");

unsigned long long sub_1800a9d90(const ModelGeometryCore* core);

}  // namespace Eva
}  // namespace XG
