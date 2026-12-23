#pragma once

#include "XG/Api.h"

namespace XG {
namespace Eva {

class ModelGeometry;
class ModelGeometryGroup;
class EmMaterial;
class EmMaterialContainer;
class ModelMeshCore;
class ModelMeshGroupCore;
class ModelMeshGroup;
class EmDrawContext;

class XGCORE_API ModelSamplerArray {
    // The DLL exports no copy members.
    ModelSamplerArray(const ModelSamplerArray&) = delete;
    ModelSamplerArray& operator=(const ModelSamplerArray&) = delete;

public:
    // MSVC v140 treats this specification as a no-throw declaration without an EH frame.
    ~ModelSamplerArray() throw();
    unsigned int GetMaterialSampler(unsigned int index) const;
    unsigned int GetMeshSampler(unsigned int index) const;
#ifndef XGCORE_EXPORTS
    unsigned int GetSamplerNum() const;  // DBXV2 imports it
#endif
    static const unsigned int c_invalid_sampler_handle = ~0u;

private:
    friend class ModelMeshGroup;
    friend void sub_1800abff0(EmDrawContext* context, ModelMeshGroup* group);
    template <class Traits> friend class ModelRenderer;
    explicit ModelSamplerArray(const ModelMeshGroupCore* core);

    unsigned int m_count;
    unsigned int* m_material_samplers;
    unsigned int* m_mesh_samplers;
    const EmMaterial* m_material;
    unsigned int m_revision;
};

class XGCORE_API ModelMesh {
    // The DLL exports no copy members.
    ModelMesh(const ModelMesh&) = delete;
    ModelMesh& operator=(const ModelMesh&) = delete;

public:
    int GetNodeIndex(unsigned int index) const;
    void SetNodeIndex(unsigned int index, int node_index);
    unsigned int GetNodeNum() const;
#ifndef XGCORE_EXPORTS
    const ModelMeshCore* GetCore() const;  // DBXV2 imports these two
    const int* GetNodeIndices() const;
#endif

    ModelMeshCore* core;
    unsigned int node_count;
    int* node_indices;

private:
    friend class ModelMeshGroup;
    explicit ModelMesh(ModelMeshCore* mesh);
};

// The DLL also exports NonCopyable<ModelMeshGroup>, but with that base our
// destructor gets an unwind frame that the original does not have.
class XGCORE_API ModelMeshGroup {
    // The DLL exports no copy members.
    ModelMeshGroup(const ModelMeshGroup&) = delete;
    ModelMeshGroup& operator=(const ModelMeshGroup&) = delete;

public:
    ~ModelMeshGroup() noexcept(false);
    unsigned int GetMeshNum() const;
    const ModelMesh* GetMesh(unsigned int index) const;
    const ModelMeshGroupCore* GetCore() const;
#ifndef XGCORE_EXPORTS
    int GetMaterialIndex() const;  // DBXV2 imports these two
    const ModelSamplerArray* GetSamplers() const;
#endif

    ModelMeshGroupCore* core;
    int material_index;
    unsigned int mesh_count;
    ModelMesh** meshes;
    ModelSamplerArray* samplers;

private:
    friend class ModelGeometry;
    friend void sub_1800abff0(EmDrawContext* context, ModelMeshGroup* group);
    friend int sub_1800aa520(ModelGeometryGroup* group, EmMaterialContainer** container);
    ModelMeshGroup(ModelMeshGroupCore* core);
    void RefreshSamplers(const EmMaterial* material);
};

static_assert(sizeof(ModelMesh) == 0x18, "Runtime mesh size");
static_assert(sizeof(ModelSamplerArray) == 0x28, "Runtime sampler array size");
static_assert(sizeof(ModelMeshGroup) == 0x20, "Runtime mesh group size");

unsigned long long sub_1800aa0b0(const ModelMeshGroupCore* core);

}  // namespace Eva
}  // namespace XG
