#pragma once
#include "XG/Api.h"
#include "Eva/EmMath.h"

namespace XG {
namespace Eva {

class EmDrawContext;
class EmMaterialContainer;
class IEmObjectTraverser;
struct EmObjectCompiledPair;

// EMG/EMO model data. All names are GUESSES from how the code reads them.

// Bounds of one mesh group.
struct EMO_MESH_GROUP_INFO {
    unsigned char unk00[0x10];
    float min_x, min_y, min_z;  // 0x10
    unsigned char unk1c[4];
    float max_x, max_y, max_z;  // 0x20
};

struct EMG_TEXTURE;

// One draw call: a list of 16-bit indices into the mesh group's vertices.
struct EMG_MESH {
    unsigned char unk00[0x12];
    unsigned short index_count;  // 0x12
    unsigned short bone_count;   // 0x14  palette entries the indices use
    unsigned char unk16[0x20];
    unsigned short indices[1];   // 0x36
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
    unsigned char unk18[2];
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
    ~EmMeshGroupShared();

    const EMG_MESH* GetMesh(int index) const { return m_meshes[index]; }
    int GetMeshCount() const { return m_mesh_count; }
    const EMG_TEXTURE** GetTextureList() const { return m_textures; }
    const EMG_TEXTURE* GetTexture(int index) const { return m_textures[index]; }
    int GetTextureCount() const { return m_texture_count; }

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

class XGCORE_API EmMeshGroup {
public:
    explicit EmMeshGroup(const EmMeshGroupShared* shared);
    ~EmMeshGroup();
    static unsigned __int64 CalcHeapSize(const EmMeshGroupShared* shared);
    void AssignMaterial(EmMaterialContainer* container);
    void Draw(EmDrawContext* context, const EmObjectCompiledPair* pair);

    const EmMeshGroupShared* m_shared;  // 0x00
};

class XGCORE_API EmModelShared {
public:
    static unsigned __int64 CalcHeapSize(const EMG_HEADER* header);
    EmModelShared(const EMG_HEADER* header, const EMG_HEADER* source);
    ~EmModelShared();

    int GetNodeIndex() const { return m_header->node_index; }

    const EMG_HEADER* m_header;              // 0x00
    EmMeshGroupShared** m_mesh_groups;       // 0x08
    int m_mesh_group_count;                  // 0x10
};

class XGCORE_API EmModelGroupShared {
public:
    static unsigned __int64 CalcHeapSize(const EMO_MODEL_GROUP* header);
    EmModelGroupShared(const EMO_MODEL_GROUP* header, const EMO_MODEL_GROUP* source);
    ~EmModelGroupShared();

    EmModelShared* GetModel(int index) const { return m_models[index]; }

    const EMO_MODEL_GROUP* m_header;  // 0x00
    EmModelShared** m_models;         // 0x08  empty slots are null
    int m_model_count;                // 0x10
};

class XGCORE_API EmModel {
public:
    explicit EmModel(const EmModelShared* shared);
    ~EmModel();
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
    ~EmModelGroup();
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
