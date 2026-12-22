#pragma once

#include "Eva/EmMath.h"
#include "XG/NonCopyable.h"

namespace XG {
namespace Eva {

struct EMD_MESH_GROUP;
class ModelGeometryCore;
class ModelMeshCore;

struct ModelTextureInfo {
    unsigned int words[3];
};

class XGCORE_API ModelMeshGroupCore : public NonCopyable<ModelMeshGroupCore> {
    ModelMeshGroupCore& operator=(const ModelMeshGroupCore&) = delete;  // not exported

public:
    ~ModelMeshGroupCore();
    unsigned int GetPrimitiveType() const;
    unsigned int GetVertexNum() const;
    unsigned int GetVertexSize() const;
    int IsEmpty() const;
    const ModelTextureInfo* GetTexture(unsigned int index) const;
    const ModelMeshCore* GetMesh(unsigned int index) const;

    EmVector vectors[3];
    unsigned int vertex_format;
    unsigned int vertex_size;
    unsigned int vertex_count;
    unsigned int primitive_type;
    unsigned int texture_count;
    unsigned int mesh_count;
    int vertex_declaration;
    unsigned int vertex_buffer;
    char* name;
    ModelTextureInfo* textures;
    ModelMeshCore** meshes;
    int empty;

private:
    friend class ModelGeometryCore;
    ModelMeshGroupCore(const EMD_MESH_GROUP* group, const void* base);
};

static_assert(sizeof(ModelMeshGroupCore) == 0x70, "Mesh group core size");

// Size of the mesh group header, name, textures and aligned child meshes.
unsigned long long sub_1800ab6e0(const EMD_MESH_GROUP* group, const void* base);

}  // namespace Eva
}  // namespace XG
