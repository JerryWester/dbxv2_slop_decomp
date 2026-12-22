#pragma once

#include "XG/Api.h"

namespace XG {
namespace Eva {

class EmMaterialContainer;
class Model;
class ModelGeometry;
class ModelGeometryGroupCore;
class Skeleton;

class XGCORE_API ModelGeometryGroup {
public:
    ~ModelGeometryGroup();
    unsigned int GetGeometryNum() const;
    const ModelGeometry* GetGeometry(unsigned int index) const;

private:
    friend class Model;
    friend class Skeleton;
    friend int sub_1800aa520(ModelGeometryGroup* group, EmMaterialContainer** container);
    ModelGeometryGroup(ModelGeometryGroupCore* core, int index);

    ModelGeometryGroupCore* m_core;
    int m_index;
    unsigned int m_geometry_count;
    ModelGeometry** m_geometries;

public:
    unsigned int unk18;
};

static_assert(sizeof(ModelGeometryGroup) == 0x20, "Runtime geometry group size");

unsigned long long sub_1800a9ba0(const ModelGeometryGroupCore* core);

}  // namespace Eva
}  // namespace XG
