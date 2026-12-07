#include <new>
#include <string.h>
#include "Eva/EmModel.h"
#include "Eva/EmObject.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmDrawUtil.h"
#include "Eva/EmIndexBuffer.h"
#include "Eva/EmVertexBuffer.h"

namespace XG {
namespace Eva {

EmMatrix* MultiplyMatrix(EmMatrix* dst, const EmMatrix* src);  // sub_18000f8e0, dst = dst * src

// GUESS: the vertex element lists of each vertex declaration type, D3D9 style:
// the last element is the end marker.
struct EmVertexElement {
    int usage;                // 0x00  1: blend indices
    unsigned char unk04[0xc];
    unsigned short offset;    // 0x10  0xffff: unused
    unsigned char unk12[2];
};
struct EmVertexElementList {
    unsigned char unk00[4];
    unsigned int count;              // 0x04
    const EmVertexElement* elements; // 0x08
};
extern const EmVertexElementList g_vertex_element_lists[];  // dat_180113df0

namespace {

// Lists placed after an object start on 16-byte boundaries.
inline unsigned __int64 alignSize(unsigned __int64 size) { return (size + 0xf) & ~0xfull; }
inline unsigned char* alignPtr(const void* p) {
    return reinterpret_cast<unsigned char*>((reinterpret_cast<unsigned __int64>(p) + 0xf) & ~0xfull);
}

}  // namespace

// --- EmModel -------------------------------------------------------------

unsigned __int64 EmModel::CalcHeapSize(const EmModelShared* shared) {
    int count = shared->m_mesh_group_count;
    unsigned __int64 size = alignSize(sizeof(EmModel));
    size = alignSize(size + count * sizeof(EmMeshGroup*));
    EmMeshGroupShared* const* groups = shared->m_mesh_groups;
    for (int i = 0; i < count; ++i) size = alignSize(size + EmMeshGroup::CalcHeapSize(groups[i]));
    return size;
}

void EmModel::Accept(IEmObjectTraverser* traverser, const EmObjectCompiledPair* pair) {
    traverser->VisitModel(this, pair);
    for (int i = 0; i < m_mesh_group_count; ++i) traverser->VisitMeshGroup(m_mesh_groups[i], pair);
}

EmModel::EmModel(const EmModelShared* shared) {
    m_shared = shared;
    m_mesh_groups = reinterpret_cast<EmMeshGroup**>(alignPtr(reinterpret_cast<unsigned char*>(this) + sizeof(EmModel)));
    m_mesh_group_count = shared->m_mesh_group_count;
    unsigned char* p = alignPtr(m_mesh_groups + m_mesh_group_count);
    for (int i = 0; i < m_mesh_group_count; ++i) {
        const EmMeshGroupShared* mesh_group = shared->m_mesh_groups[i];
        m_mesh_groups[i] = new (p) EmMeshGroup(mesh_group);
        p = alignPtr(p + EmMeshGroup::CalcHeapSize(mesh_group));
    }
}

EmModel::~EmModel() {
    for (int i = 0; i < m_mesh_group_count; ++i) {
        if (m_mesh_groups[i]) {
            m_mesh_groups[i]->~EmMeshGroup();
            m_mesh_groups[i] = 0;
        }
    }
}

void EmModel::AssignMaterial(EmMaterialContainer* container) {
    for (int i = 0; i < m_mesh_group_count; ++i) m_mesh_groups[i]->AssignMaterial(container);
}

void EmModel::Draw(EmDrawContext* context, const EmObjectCompiledPair* pair) {
    const EmObjectCompiled* current = pair->first;
    const EmObjectCompiled* previous = pair->second;
    if (!current->GetPaletteMatrixEnable()) {
        // Rigid model: place it at its node.
        const EmMatrix* local = &current->GetLocalMatrixList()[m_shared->GetNodeIndex()];
        EmMatrix m = *local;
        context->m_shader_context.SetWorldMatrix(*MultiplyMatrix(&m, current->GetBaseMatrix()));
        if (context->GetPrevPaletteMatrixEnable()) {
            m = *local;
            context->m_shader_context.SetWorldMatrixPrev(*MultiplyMatrix(&m, previous->GetBaseMatrix()));
        }
    }
    for (int i = 0; i < m_mesh_group_count; ++i) m_mesh_groups[i]->Draw(context, pair);
}

// --- EmModelGroup --------------------------------------------------------

unsigned __int64 EmModelGroup::CalcHeapSize(const EmModelGroupShared* shared) {
    int count = shared->m_model_count;
    unsigned __int64 size = alignSize(sizeof(EmModelGroup));
    size = alignSize(size + count * sizeof(EmModel*));
    EmModelShared* const* models = shared->m_models;
    for (int i = 0; i < count; ++i) {
        const EmModelShared* model = models[i];
        if (model) size = alignSize(size + EmModel::CalcHeapSize(model));
    }
    return size;
}

void EmModelGroup::Accept(IEmObjectTraverser* traverser, const EmObjectCompiledPair* pair) {
    if (!traverser) return;
    if (!pair || !pair->first) return;
    const int* indices = pair->first->GetModelIndexList();
    if (!indices) return;
    int index = indices[m_index];
    if (index < 0) return;
    traverser->VisitModelGroup(this);
    if (index >= m_model_count) index = 0;
    EmModel* model = m_models[index];
    if (model) model->Accept(traverser, pair);
}

EmModelGroup::EmModelGroup(const EmModelGroupShared* shared, int index) {
    m_shared = shared;
    m_index = index;
    m_model_count = shared->m_model_count;
    m_models = reinterpret_cast<EmModel**>(alignPtr(reinterpret_cast<unsigned char*>(this) + sizeof(EmModelGroup)));
    unsigned char* p = alignPtr(m_models + m_model_count);
    for (int i = 0; i < m_model_count; ++i) {
        const EmModelShared* model = shared->m_models[i];
        if (model) {
            m_models[i] = new (p) EmModel(model);
            p = alignPtr(p + EmModel::CalcHeapSize(model));
        } else {
            m_models[i] = 0;
        }
    }
}

EmModelGroup::~EmModelGroup() {
    for (int i = 0; i < m_model_count; ++i) {
        if (m_models[i]) {
            m_models[i]->~EmModel();
            m_models[i] = 0;
        }
    }
}

void EmModelGroup::AssignMaterial(EmMaterialContainer* container) {
    for (int i = 0; i < m_model_count; ++i) {
        if (m_models[i]) m_models[i]->AssignMaterial(container);
    }
}

void EmModelGroup::Draw(EmDrawContext* context, const EmObjectCompiledPair* pair) {
    if (!context || !pair) return;
    const EmObjectCompiled* current = pair->first;
    const EmObjectCompiled* previous = pair->second;
    if (!current || !previous) return;
    const int* indices = current->GetModelIndexList();
    if (!indices) return;
    int index = indices[m_index];
    if (index < 0) return;
    if (index >= m_model_count) index = 0;
    if (current->GetPaletteMatrixEnable()) {
        // Skinned model: the palette already holds world matrices.
        context->m_shader_context.SetWorldMatrix(*current->GetBaseMatrix());
        if (context->GetPrevPaletteMatrixEnable())
            context->m_shader_context.SetWorldMatrixPrev(*previous->GetBaseMatrix());
        context->m_shader_context.SetSkinningEnable(1, 0);
    }
    EmModel* model = m_models[index];
    if (model) model->Draw(context, pair);
}

// --- EmModelGroupShared --------------------------------------------------

unsigned __int64 EmModelGroupShared::CalcHeapSize(const EMO_MODEL_GROUP* header) {
    int count = header->model_count;
    unsigned __int64 size = alignSize(sizeof(EmModelGroupShared));
    size = alignSize(size + count * sizeof(EmModelShared*));
    for (int i = 0; i < count; ++i) {
        const EMG_HEADER* model = header->GetModel(i);
        if (model) size = alignSize(size + EmModelShared::CalcHeapSize(model));
    }
    return size;
}

EmModelGroupShared::EmModelGroupShared(const EMO_MODEL_GROUP* header, const EMO_MODEL_GROUP* source) {
    m_header = header;
    m_models = reinterpret_cast<EmModelShared**>(
        alignPtr(reinterpret_cast<unsigned char*>(this) + sizeof(EmModelGroupShared)));
    m_model_count = header->model_count;
    unsigned char* p = alignPtr(m_models + m_model_count);
    for (int i = 0; i < m_model_count; ++i) {
        const EMG_HEADER* model = header->GetModel(i);
        if (model) {
            m_models[i] = new (p) EmModelShared(model, source ? source->GetModel(i) : 0);
            p = alignPtr(p + EmModelShared::CalcHeapSize(model));
        } else {
            m_models[i] = 0;
        }
    }
}

EmModelGroupShared::~EmModelGroupShared() {
    for (int i = 0; i < m_model_count; ++i) {
        if (m_models[i]) {
            m_models[i]->~EmModelShared();
            m_models[i] = 0;
        }
    }
}

// --- EmModelShared -------------------------------------------------------

unsigned __int64 EmModelShared::CalcHeapSize(const EMG_HEADER* header) {
    unsigned int count = header->mesh_group_count;
    unsigned __int64 size = alignSize(sizeof(EmModelShared));
    size = alignSize(size + count * sizeof(EmMeshGroupShared*));
    for (unsigned int i = 0; i < count; ++i) size = alignSize(size + EmMeshGroupShared::CalcHeapSize(header->GetMeshGroup(i)));
    return size;
}

EmModelShared::EmModelShared(const EMG_HEADER* header, const EMG_HEADER* source) {
    m_header = header;
    m_mesh_groups = reinterpret_cast<EmMeshGroupShared**>(
        alignPtr(reinterpret_cast<unsigned char*>(this) + sizeof(EmModelShared)));
    m_mesh_group_count = header->mesh_group_count;
    unsigned char* p = alignPtr(m_mesh_groups + m_mesh_group_count);
    for (int i = 0; i < m_mesh_group_count; ++i) {
        const EMG_MESH_GROUP* mesh_group = header->GetMeshGroup(i);
        m_mesh_groups[i] = new (p) EmMeshGroupShared(mesh_group, source ? source->GetMeshGroup(i) : 0);
        p = alignPtr(p + EmMeshGroupShared::CalcHeapSize(mesh_group));
    }
}

EmModelShared::~EmModelShared() {
    for (int i = 0; i < m_mesh_group_count; ++i) {
        if (m_mesh_groups[i]) {
            m_mesh_groups[i]->~EmMeshGroupShared();
            m_mesh_groups[i] = 0;
        }
    }
}

// --- EmMeshGroupShared ---------------------------------------------------

unsigned __int64 EmMeshGroupShared::CalcHeapSize(const EMG_MESH_GROUP* header) {
    unsigned int mesh_count = header->mesh_count;
    unsigned int texture_count = header->texture_count;
    unsigned __int64 size = alignSize(sizeof(EmMeshGroupShared));
    size = alignSize(size + mesh_count * sizeof(EMG_MESH*));
    size = alignSize(size + texture_count * sizeof(EMG_TEXTURE*));
    size = alignSize(size + mesh_count * sizeof(unsigned int));
    size = alignSize(size + mesh_count * sizeof(int));
    return size;
}

EmMeshGroupShared::EmMeshGroupShared(const EMG_MESH_GROUP* header, const EMG_MESH_GROUP* source) {
    m_header = header;
    info = &header->info;
    m_mesh_count = header->mesh_count;
    m_texture_count = header->texture_count;
    m_meshes = reinterpret_cast<const EMG_MESH**>(
        alignPtr(reinterpret_cast<unsigned char*>(this) + sizeof(EmMeshGroupShared)));
    m_textures = reinterpret_cast<const EMG_TEXTURE**>(alignPtr(m_meshes + m_mesh_count));
    m_index_buffers = reinterpret_cast<unsigned int*>(alignPtr(m_textures + m_texture_count));
    m_main_bones = reinterpret_cast<int*>(alignPtr(m_index_buffers + m_mesh_count));

    unsigned int i;
    const unsigned int* table =
        reinterpret_cast<const unsigned int*>(reinterpret_cast<const char*>(header) + header->mesh_offset);
    for (i = 0; i < m_mesh_count; ++i) m_meshes[i] = m_header->GetMesh(i, table);
    table = reinterpret_cast<const unsigned int*>(reinterpret_cast<const char*>(m_header) + m_header->texture_offset);
    for (i = 0; i < m_texture_count; ++i) m_textures[i] = m_header->GetTexture(i, table);

    // The vertices come from the original data when there is one.
    const EMG_MESH_GROUP* vertices = source ? source : m_header;
    m_vertex_buffer = EmVertexBufferMemoryPool::GetInstance()->CreateAddVB(
        vertices->GetVertices(), vertices->vertex_count, vertices->vertex_size, static_cast<EmVertexBufferUsageType>(0),
        0);
    EmIndexBufferMemoryPool* index_pool = EmIndexBufferMemoryPool::GetInstance();
    for (int k = 0; k < m_mesh_count; ++k)
        m_index_buffers[k] =
            index_pool->CreateAddIB(m_meshes[k]->indices, m_meshes[k]->index_count,
                                    static_cast<EmIndexBufferElementType>(2), 0);

    EmVsDeclContainer* decls = EmVsDeclContainer::GetInstance();
    unsigned int decl = 0;
    for (; decl < decls->m_decls.m_count; ++decl)
        if (decls->m_decls[decl]->m_format == m_header->vertex_format) break;
    if (decl >= decls->m_decls.m_count) decl = (unsigned int)-3;
    m_vs_decl = decl;

    // Find the blend indices and record the palette entry each mesh uses most.
    const EmVertexElementList& list = g_vertex_element_lists[decls->m_decls[decl]->m_type];
    for (unsigned int e = 0; e < list.count - 1; ++e) {
        if (list.elements[e].usage != 1) continue;
        unsigned short offset = list.elements[e].offset;
        if (offset >= 0xffff) break;
        unsigned short stride = m_header->vertex_size;
        const unsigned char* blend = reinterpret_cast<const unsigned char*>(vertices->GetVertices()) + offset;
        for (unsigned int m = 0; m < m_mesh_count; ++m) {
            unsigned int counts[24];
            memset(counts, 0, sizeof(counts));
            const EMG_MESH* mesh = m_meshes[m];
            for (unsigned int n = 0; n < mesh->index_count; ++n) ++counts[blend[mesh->indices[n] * stride + 3]];
            int best = -1;
            unsigned int most = 0;
            for (int b = 0; b < mesh->bone_count; ++b) {
                if (counts[b] > most) {
                    most = counts[b];
                    best = b;
                }
            }
            m_main_bones[m] = best;
        }
        return;
    }
    for (unsigned int m = 0; m < m_mesh_count; ++m) m_main_bones[m] = -1;
}

__declspec(noinline) EmMeshGroupShared::~EmMeshGroupShared() {
    EmIndexBufferMemoryPool* index_pool = EmIndexBufferMemoryPool::GetInstance();
    for (int i = 0; i < m_mesh_count; ++i) index_pool->Remove(m_index_buffers[i]);
    EmVertexBufferMemoryPool::GetInstance()->Remove(m_vertex_buffer);
}

}  // namespace Eva
}  // namespace XG
