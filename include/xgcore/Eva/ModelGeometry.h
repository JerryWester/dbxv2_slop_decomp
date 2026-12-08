#pragma once

namespace XG {
namespace Eva {

class ModelGeometryCore;
class ModelGeometryGroup;
class ModelMeshGroup;

class ModelGeometry {
public:
    ModelGeometryCore* core;
    unsigned int mesh_group_count;
    ModelMeshGroup** mesh_groups;

private:
    friend class ModelGeometryGroup;
    ModelGeometry(ModelGeometryCore* core);
};

unsigned long long sub_1800a9d90(const ModelGeometryCore* core);

}  // namespace Eva
}  // namespace XG
