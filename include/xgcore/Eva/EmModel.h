#pragma once
#include "XG/Api.h"
#include "Eva/EmMath.h"
#include "Eva/EmPlacement.h"

namespace XG {
namespace Eva {

class EmDrawContext;
class EmMaterialContainer;
class IEmObjectTraverser;
struct EmFrustum;
struct EmObjectCompiledPair;

// EMG/EMO model data. All names are GUESSES from how the code reads them.

// Bounds of one mesh group.
struct EMO_MESH_GROUP_INFO {
    unsigned char unk00[0x10];
    float min_x, min_y, min_z;  // 0x10
    unsigned char unk1c[4];
    float max_x, max_y, max_z;  // 0x20
};

// The bounding volume handed to the culling test. Names are GUESSES.
union EMG_BOUNDING {
    struct {
        int type;       // 0x00
        int unk04;
        int unk08;
        float radius;   // 0x0c
        float min[4];   // 0x10  w: radius squared
        float max[4];   // 0x20  w: diameter
    } box;
};

XGCORE_API int emCalcViewFrustumCulling(EmVector* out, const EmMatrix* world, const EmMatrix* view,
                                        const EmFrustum* frustum, const EMG_BOUNDING* bounding);

// One texture slot of a mesh.
struct EMG_SAMPLER {
    unsigned char unk00;
    unsigned char texture_index;  // 0x01  in the draw context's texture container
    unsigned char address;        // 0x02  high nibble: u, low nibble: v
    unsigned char filter;         // 0x03  low nibble: min, high nibble: mag
    float scale_u;                // 0x04
    float scale_v;                // 0x08
};

// The texture slots one or more meshes share.
struct EMG_TEXTURE {
    unsigned short sampler_count;  // 0x00
    unsigned char unk02[2];
    EMG_SAMPLER samplers[1];       // 0x04
};

// One draw call: a list of 16-bit indices into the mesh group's vertices,
// followed by the palette entries they use.
struct EMG_MESH {
    unsigned char unk00[0x10];      // GUESS: bounding sphere, handed to EmMaterial::BeginContext
    unsigned short texture_index;   // 0x10  in EmMeshGroupShared::m_textures
    unsigned short index_count;     // 0x12
    unsigned short bone_count;      // 0x14  palette entries the indices use
    char material_name[0x20];       // 0x16
    unsigned short indices[1];      // 0x36

    const unsigned short* GetBones() const { return indices + index_count; }
};

// Shares one vertex buffer between its meshes.
struct EMG_MESH_GROUP {
    unsigned short vertex_format;  // 0x00  matched against EmVsDecl::m_format
    unsigned char unk02[2];
    unsigned short texture_count;  // 0x04
    unsigned char unk06[6];
    unsigned int texture_offset;   // 0x0c  u32 offsets of each EMG_TEXTURE
    unsigned short vertex_count;   // 0x10
    unsigned short vertex_size;    // 0x12
    unsigned int vertex_offset;    // 0x14
    unsigned short primitive_type; // 0x18  0: triangle list, 1: triangle strip
    unsigned short mesh_count;     // 0x1a
    unsigned int mesh_offset;      // 0x1c  u32 offsets of each EMG_MESH
    EMO_MESH_GROUP_INFO info;      // 0x20

    const void* GetVertices() const { return reinterpret_cast<const char*>(this) + vertex_offset; }
    // GUESS: like EMO_MODEL_GROUP_HEAD::GetName, takes the table the caller looked up.
    const EMG_MESH* GetMesh(unsigned int index, const unsigned int* table) const {
        if (!table) table = reinterpret_cast<const unsigned int*>(reinterpret_cast<const char*>(this) + mesh_offset);
        return reinterpret_cast<const EMG_MESH*>(reinterpret_cast<const char*>(this) + table[index]);
    }
    const EMG_TEXTURE* GetTexture(unsigned int index, const unsigned int* table) const {
        if (!table)
            table = reinterpret_cast<const unsigned int*>(reinterpret_cast<const char*>(this) + texture_offset);
        return reinterpret_cast<const EMG_TEXTURE*>(reinterpret_cast<const char*>(this) + table[index]);
    }
};

// One model: its mesh groups.
struct EMG_HEADER {
    unsigned char unk00[4];
    short node_index;                  // 0x04  node the model is attached to
    unsigned short mesh_group_count;   // 0x06
    unsigned int mesh_group_offset[1]; // 0x08

    const EMG_MESH_GROUP* GetMeshGroup(int index) const {
        return reinterpret_cast<const EMG_MESH_GROUP*>(reinterpret_cast<const char*>(this) + mesh_group_offset[index]);
    }
};

// One model group: its models; an offset of 0 is an empty slot.
struct EMO_MODEL_GROUP {
    short model_count;            // 0x00
    unsigned char unk02[2];
    unsigned int model_offset[1]; // 0x04

    const EMG_HEADER* GetModel(int index) const {
        return model_offset[index]
                   ? reinterpret_cast<const EMG_HEADER*>(reinterpret_cast<const char*>(this) + model_offset[index])
                   : 0;
    }
};

// GPU resources of one mesh group (0x40 bytes, followed by its lists).
class XGCORE_API EmMeshGroupShared {
public:
    static unsigned __int64 CalcHeapSize(const EMG_MESH_GROUP* header);
    // source: the original file data when header is a copy of it.
    EmMeshGroupShared(const EMG_MESH_GROUP* header, const EMG_MESH_GROUP* source);
    ~EmMeshGroupShared() throw();

    const EMG_MESH* GetMesh(int index) const { return m_meshes[index]; }
    int GetMeshCount() const { return m_mesh_count; }
    const EMG_TEXTURE** GetTextureList() const { return m_textures; }
    const EMG_TEXTURE* GetTexture(int index) const { return m_textures[index]; }
    int GetTextureCount() const { return m_texture_count; }
    const EMG_BOUNDING* GetBounding() const;

    const EMG_MESH_GROUP* m_header;         // 0x00
    const EMO_MESH_GROUP_INFO* info;        // 0x08
    const EMG_MESH** m_meshes;              // 0x10
    const EMG_TEXTURE** m_textures;         // 0x18
    unsigned int m_vertex_buffer;           // 0x20
    unsigned int* m_index_buffers;          // 0x28
    int* m_main_bones;                      // 0x30  most used palette entry of each mesh, -1 if none
    unsigned int m_vs_decl;                 // 0x38  index in EmVsDeclContainer, -3 if none
    unsigned short m_mesh_count;            // 0x3c
    unsigned short m_texture_count;         // 0x3e
};

class EmMaterial;

class XGCORE_API EmMeshGroup {
public:
    class SamplerArray;

    explicit EmMeshGroup(const EmMeshGroupShared* shared);
    ~EmMeshGroup() throw();
    const EmMeshGroupShared* GetSharedData() const;
    // The group's bounds; EMO_MESH_GROUP_INFO is read through the culling view.
    const EMG_BOUNDING* GetBounding() const;
    const EMG_MESH** GetMeshList() const;
    const EMG_MESH* GetMesh(int index) const;
    static unsigned __int64 CalcHeapSize(const EmMeshGroupShared* shared);
    void AssignMaterial(EmMaterialContainer* container);
    void Draw(EmDrawContext* context, const EmObjectCompiledPair* pair);
    void DrawMesh(EmDrawContext* context, const EmObjectCompiledPair* pair, int index);
    void SetTexture(EmDrawContext* context, int texture, EmMaterial* material, SamplerArray* samplers);

protected:
    friend class EmModel;
    void Accept(IEmObjectTraverser* traverser, const EmObjectCompiledPair* pair);
    void updateSamplers(int index, EmMaterial* material);
    void checkAndKeepSamplersUpToDate(EmDrawContext* context);

public:
    const EmMeshGroupShared* m_shared;  // 0x00
    int* m_material_indices;            // 0x08  in the assigned EmMaterialContainer, -1 if none
    SamplerArray** m_samplers;          // 0x10  one per mesh
    int m_mesh_count;                   // 0x18
    int m_texture_count;                // 0x1c
};

class XGCORE_API EmModelShared {
public:
    static unsigned __int64 CalcHeapSize(const EMG_HEADER* header);
    EmModelShared(const EMG_HEADER* header, const EMG_HEADER* source);
    ~EmModelShared() throw();

#ifdef XGCORE_EXPORTS
    int GetNodeIndex() const { return m_header->node_index; }
#else
    int GetNodeIndex() const;
#endif

    const EMG_HEADER* m_header;              // 0x00
    EmMeshGroupShared** m_mesh_groups;       // 0x08
    int m_mesh_group_count;                  // 0x10
};

class XGCORE_API EmModelGroupShared {
public:
    static unsigned __int64 CalcHeapSize(const EMO_MODEL_GROUP* header);
    EmModelGroupShared(const EMO_MODEL_GROUP* header, const EMO_MODEL_GROUP* source);
    ~EmModelGroupShared() throw();

    EmModelShared* GetModel(int index) const { return m_models[index]; }

    const EMO_MODEL_GROUP* m_header;  // 0x00
    EmModelShared** m_models;         // 0x08  empty slots are null
    int m_model_count;                // 0x10
};

#ifdef XGCORE_EXPORTS
// Inline: EmObjectShared::CalcHeapSize and its constructor inline this per group.
inline unsigned __int64 EmModelGroupShared::CalcHeapSize(const EMO_MODEL_GROUP* header) {
    const int count = header->model_count;
    EmHeapSize size(sizeof(EmModelGroupShared));
    size.Add(count * sizeof(EmModelShared*));
    for (int i = 0; i < count; ++i) {
        const EMG_HEADER* model = header->GetModel(i);
        if (model) size.Add(EmModelShared::CalcHeapSize(model));
    }
    return size.Get();
}
#endif

class XGCORE_API EmModel {
public:
    explicit EmModel(const EmModelShared* shared);
    ~EmModel() throw();
    const EmModelShared* GetSharedData() const;
    static unsigned __int64 CalcHeapSize(const EmModelShared* shared);
    void AssignMaterial(EmMaterialContainer* container);
    void Draw(EmDrawContext* context, const EmObjectCompiledPair* pair);

protected:
    friend class EmModelGroup;
    void Accept(IEmObjectTraverser* traverser, const EmObjectCompiledPair* pair);

public:
    const EmModelShared* m_shared;  // 0x00
    EmMeshGroup** m_mesh_groups;    // 0x08
    int m_mesh_group_count;         // 0x10
};

class XGCORE_API EmModelGroup {
public:
    EmModelGroup(const EmModelGroupShared* shared, int index);
    ~EmModelGroup() throw();
    static unsigned __int64 CalcHeapSize(const EmModelGroupShared* shared);
    void AssignMaterial(EmMaterialContainer* container);
    void Draw(EmDrawContext* context, const EmObjectCompiledPair* pair);
    const EMO_MODEL_GROUP* GetResource() const { return m_shared->m_header; }

protected:
    friend class EmObject;
    void Accept(IEmObjectTraverser* traverser, const EmObjectCompiledPair* pair);

public:
    const EmModelGroupShared* m_shared;  // 0x00
    EmModel** m_models;                  // 0x08  empty slots are null
    int m_index;                         // 0x10  slot in EmObjectCompiled::GetModelIndexList
    int m_model_count;                   // 0x14
};

}  // namespace Eva
}  // namespace XG
