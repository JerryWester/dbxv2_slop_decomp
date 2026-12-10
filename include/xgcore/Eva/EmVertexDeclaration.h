#pragma once
// Vertex declarations (input layouts) and their container. Each declaration
// is built from one entry of g_vertex_element_lists; instanced variants add
// per-instance elements described by an EmInstancedVertexDeclDesign.
#include <vector>
#include "XG/Api.h"
#include "GE/Resource.h"
#include "Eva/EmArray.h"

namespace XG {
namespace Eva {

class EmDrawContext;
enum EmResult : int;
enum EmVsDeclId { };
enum EmVertexDeclUsage { };

// One element of a vertex declaration. GUESS: names.
struct EmVertexElement {
    int usage;                // 0x00  index into the semantic names; 1: blend indices
    unsigned int index;       // 0x04  semantic index
    unsigned int slot;        // 0x08  input slot; non-zero slots are per instance
    int format;               // 0x0c  index into the DXGI formats
    unsigned short offset;    // 0x10  0xffff: unused
    unsigned char unk12[2];
};

struct EmVertexElementList {
    unsigned int vtx_flag;            // 0x00
    unsigned int count;               // 0x04
    const EmVertexElement* elements;  // 0x08
};
extern const EmVertexElementList g_vertex_element_lists[];  // dat_180113df0

// One element of an instanced vertex declaration. GUESS: names.
struct EmInstancedVertexElement {
    unsigned int usage;  // 0x00
    unsigned int index;  // 0x04
    bool instanced;      // 0x08
};

// GUESS: names. A vertex declaration to build with per-instance streams.
class EmInstancedVertexDeclDesign {
public:
    std::vector<EmInstancedVertexElement> elements;  // 0x00
    int unk18;                                        // 0x18
};

class XGCORE_API EmVertexDeclaration {
public:
    EmVertexDeclaration(void* allocator);
    virtual void Uninstantiate() { delete this; }  // [0]
    virtual ~EmVertexDeclaration();                  // [1]

    static EmVertexDeclaration* Instantiate(const char* file, int line, const char* name, void* allocator);
    EmResult Create(EmVsDeclId id);
    EmResult BuildInstancedVertexDeclarations(const std::vector<EmInstancedVertexDeclDesign>& designs);
    void DestroyInstancedVertexDeclarations();
    void Release();
    void ApplyVertexDeclaration(EmDrawContext* context, int instance);
    unsigned short GetOffset(EmVertexDeclUsage usage) const;
    unsigned int GetVtxFlag() const;

    GE::InputLayout* m_layout;                   // 0x08
    std::vector<GE::InputLayout*> m_instanced;   // 0x10
    unsigned int m_format;                       // 0x28  vertex flag, EMG_MESH_GROUP::vertex_format
    int m_type;                                  // 0x2c  EmVsDeclId
};

class XGCORE_API EmVsDeclContainer {
public:
    EmVsDeclContainer();
    virtual void Uninstantiate() {}  // [0]
    virtual ~EmVsDeclContainer();    // [1]

    static EmVsDeclContainer* GetInstance();
    static EmVsDeclContainer* Instantiate(const char* file, int line, const char* name);

    void Initialize();
    void Finalize();
    EmResult BuildInstancedVertexDeclarations(const std::vector<EmInstancedVertexDeclDesign>& designs);
    void DestroyInstancedVertexDeclarations();
    void ApplyVertexDeclaration(EmDrawContext* context, int index, int instance);
    const EmVertexDeclaration* GetVertexDeclaration(int index) const;
    int GetIndex(unsigned int vtx_flag) const;
    unsigned int GetVtxFlag(int index) const;

    int m_instancing_open;  // 0x08  1 while instanced declarations may be built
#ifdef XGCORE_EXPORTS
    EmOwnedPtrArray<EmVertexDeclaration> m_decls;  // 0x10
#else
    EmPtrArray<EmVertexDeclaration> m_decls;  // 0x10
#endif
};

#ifdef XGCORE_EXPORTS
inline int EmVsDeclContainer::GetIndex(unsigned int vtx_flag) const {
    for (unsigned int i = 0; i < m_decls.m_count; ++i)
        if (m_decls[i]->m_format == vtx_flag) return (int)i;
    return -3;
}
#endif

}  // namespace Eva
}  // namespace XG
