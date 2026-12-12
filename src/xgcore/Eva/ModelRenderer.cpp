#include "Eva/ModelRenderer.h"

#include "Eva/EmIndexBuffer.h"
#include "Eva/EmMaterial.h"
#include "Eva/EmMaterialContainer.h"
#include "Eva/EmMaterialContainerList.h"
#include "Eva/EmMatrixMath.h"
#include "Eva/EmSampler.h"
#include "Eva/EmTexture.h"
#include "Eva/EmTextureContainer.h"
#include "Eva/EmVertexBuffer.h"
#include "Eva/EmVertexDeclaration.h"
#include "Eva/MaterialManager.h"
#include "Eva/Model.h"
#include "Eva/ModelGeometry.h"
#include "Eva/ModelGeometryGroup.h"
#include "Eva/ModelMeshCore.h"
#include "Eva/ModelMeshGroup.h"
#include "Eva/ModelMeshGroupCore.h"

namespace XG {
namespace Eva {

namespace {

enum {
    CMD_CULL_FACE = 0x1a,
    CMD_DRAW_INDEXED = 0x21,
    CMD_DRAW_INDEXED_INSTANCED = 0x22,
    CMD_VERTEX_BUFFER = 0x28,
    CMD_INDEX_BUFFER = 0x29,
    CMD_INPUT_LAYOUT = 0x2a,
};

const EmPrimitiveType kTriangleList = static_cast<EmPrimitiveType>(4);
const EmPrimitiveType kTriangleStrip = static_cast<EmPrimitiveType>(5);

// EmGeDeviceContext and EmDrawContext members that LTCG inlined here.
inline void setResource(EmGeDeviceContext& gdc, unsigned int id, GE::Resource* resource) {
    if (!resource) return;
    resource->AddRef();
    unsigned long long* cmd = gdc.m_device.m_command_list->Allocate(2, 8);
    cmd[0] = (id << 16) | 2;
    cmd[1] = reinterpret_cast<unsigned long long>(resource);
}

inline void setCullMode(EmGeDeviceContext& gdc, EmCullMode mode) {
    unsigned long long* cmd = gdc.m_device.m_command_list->Allocate(2, 8);
    cmd[0] = (CMD_CULL_FACE << 16) | 2;
    cmd[1] = static_cast<unsigned int>(mode);
    gdc.m_cull_mode = mode;
}

inline void drawIndexed(EmGeDeviceContext& gdc, EmPrimitiveType type, unsigned int vertex_count,
                        unsigned int primitive_count) {
    unsigned long long* cmd = gdc.m_device.m_command_list->Allocate(7, 8);
    cmd[0] = (CMD_DRAW_INDEXED << 16) | 7;
    cmd[1] = type;
    cmd[2] = primitive_count;
    cmd[3] = 0;
    cmd[4] = 0;
    cmd[5] = vertex_count;
    cmd[6] = 0;
}

inline void drawIndexedInstanced(EmGeDeviceContext& gdc, EmPrimitiveType type, unsigned int vertex_count,
                                 unsigned int primitive_count, unsigned int instance_count) {
    if (instance_count <= 0) return;
    unsigned long long* cmd = gdc.m_device.m_command_list->Allocate(7, 8);
    cmd[0] = (CMD_DRAW_INDEXED_INSTANCED << 16) | 7;
    cmd[1] = type;
    cmd[2] = primitive_count;
    cmd[3] = instance_count;
    cmd[4] = 0;
    cmd[5] = vertex_count;
    cmd[6] = 0;
}

inline void setVertexBuffer(EmGeDeviceContext& gdc, GE::VertexBuffer* buffer, unsigned int slot) {
    GE::DeviceBase& device = gdc.m_device;
    unsigned long long stride = buffer->m_desc->stride;
    buffer->AddRef();
    unsigned long long* cmd = device.m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_VERTEX_BUFFER << 16) | 4;
    cmd[1] = stride;
    cmd[2] = slot;
    cmd[3] = reinterpret_cast<unsigned long long>(buffer);
}

inline void setMaterialEnable(EmDrawContext& context, int enable) {
    if (enable) context.m_state.m_flags |= EmDrawContext::FLAG_MATERIAL;
    else context.m_state.m_flags &= ~EmDrawContext::FLAG_MATERIAL;
}

inline void setTextureEnable(EmDrawContext& context, int enable) {
    if (enable) context.m_state.m_flags |= EmDrawContext::FLAG_TEXTURE;
    else context.m_state.m_flags &= ~EmDrawContext::FLAG_TEXTURE;
}

inline void setWorldMatrix(EmShaderContext& shader, const EmMatrix& world) {
    shader.m_world = world;
    shader.m_matrix_dirty |= EmShaderContext::DIRTY_WORLD_VIEW | EmShaderContext::DIRTY_WVP;
}

inline void setAnimationColor(EmShaderContext& shader, const EmColor& color, int index) {
    if (static_cast<unsigned int>(index) <= 3) shader.m_material_anim_color[index] = color;
}

inline void setAnimationUvOffset(EmShaderContext& shader, const EmVector& offset, int index) {
    if (static_cast<unsigned int>(index) <= 3) shader.m_material_anim_uv[index] = offset;
}

inline const Material* getMaterial(const MaterialManager* materials, unsigned int index) {
    return index < materials->material_count ? &materials->materials[index] : nullptr;
}

inline int getSampler(const unsigned int* samplers, unsigned int count, unsigned int index) {
    if (index >= count) return -1;
    return samplers[index];
}

inline const EmTexture* getTexture(const EmTextureContainer* container, unsigned int index) {
    return index < container->m_textures.m_count ? container->m_textures[index] : nullptr;
}

inline void setIndexBuffer(EmIndexBufferMemoryPool* pool, EmDrawContext* context, unsigned int handle) {
    if (!handle) return;
    EmIndexBuffer* buffer = pool->m_pool.Find(handle);
    setResource(context->m_ge_device_context, CMD_INDEX_BUFFER, buffer->m_buffer);
}

inline const EmColor& getAnimationColor(const Material& m, unsigned int flags, unsigned int i) {
    return flags & (1 << i) ? reinterpret_cast<const EmColor&>(m.animation_values[i]) : EmMathConst::cZero;
}

inline const EmVector& getAnimationUvOffset(const Material& m, unsigned int flags, unsigned int i) {
    return flags & (0x10 << i) ? (m.animation_values + 4)[i] : EmMathConst::vZero;
}

inline void applyMaterial(EmMaterial* material, EmDrawContext* context) {
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    techniques->m_techniques[material->m_tech_index]->ApplyTechnique(context);
    material->m_driver_chain.Apply(context, 3);
}

// instance selects an instanced variant of the declaration, -1 the plain one.
inline void applyVertexDeclaration(const EmVsDeclContainer* container, EmDrawContext* context, int index,
                                   int instance) {
    const EmVertexDeclaration* declaration = container->m_decls[index];
    GE::InputLayout* layout;
    if (instance == -1) {
        layout = declaration->m_layout;
    } else {
        if (instance < 0 || static_cast<unsigned long long>(instance) >= declaration->m_instanced.size()) return;
        layout = declaration->m_instanced[instance];
    }
    setResource(context->m_ge_device_context, CMD_INPUT_LAYOUT, layout);
}

}  // namespace

// Refreshes the samplers of a group when its material changed or was edited.
void sub_1800abff0(EmDrawContext* context, ModelMeshGroup* group) {
    EmMaterialContainer* container = context->m_state.m_material_container;
    if (!container || !(context->m_state.m_flags & EmDrawContext::FLAG_MATERIAL)) return;
    if (EmMaterialContainerList::m_pInstance->m_internal->m_count <= 0) return;
    const int index = group->material_index;
    if (index < 0) return;
    const EmMaterial* material = container->m_impl->GetMaterial(index);
    if (!material) return;
    const ModelSamplerArray* samplers = group->samplers;
    if (!samplers) return;
    if (samplers->m_material != material || samplers->m_revision != material->m_context_param.m_revision)
        group->RefreshSamplers(material);
}

template <class Traits>
ModelRenderer<Traits>::ModelRenderer(EmDrawContext& context, const EmMatrix& world, int node_count,
                                     const EmMatrix* node_matrices, const EmMatrix* palette)
    : m_context(context), m_shader_context(context.m_shader_context),
      m_ge_device_context(context.m_ge_device_context), m_world(world), m_node_count(node_count),
      m_node_matrices(node_matrices), m_palette(palette), m_local_world(EmMathConst::mIdentity),
      m_culling_view(EmMathConst::mIdentity), m_culling_frustum(), m_culling_enable(0), m_palette_enable(0) {
    m_material_enable = (m_context.m_state.m_flags >> 1) & 1;
    m_texture_enable = m_context.m_state.m_flags & 1;
    m_materials = nullptr;
    m_instancing = nullptr;
    memset(&m_culling_frustum, 0, sizeof(m_culling_frustum));
}

template <class Traits>
ModelRenderer<Traits>::ModelRenderer(EmDrawContext& context, const EmMatrix& world,
                                     const InstancedRenderingParam* instancing, int node_count,
                                     const EmMatrix* node_matrices, const EmMatrix* palette)
    : m_context(context), m_shader_context(context.m_shader_context),
      m_ge_device_context(context.m_ge_device_context), m_world(world), m_node_count(node_count),
      m_node_matrices(node_matrices), m_palette(palette), m_local_world(EmMathConst::mIdentity),
      m_culling_view(EmMathConst::mIdentity), m_culling_frustum(), m_culling_enable(0), m_palette_enable(0) {
    m_material_enable = (m_context.m_state.m_flags >> 1) & 1;
    m_texture_enable = m_context.m_state.m_flags & 1;
    m_materials = nullptr;
    m_instancing = instancing;
    memset(&m_culling_frustum, 0, sizeof(m_culling_frustum));
}

template <class Traits>
ModelRenderer<Traits>::~ModelRenderer() {
    setMaterialEnable(m_context, m_material_enable);
    setTextureEnable(m_context, m_texture_enable);
}

template <class Traits>
int ModelRenderer<Traits>::Visit(const Model* model) {
    m_palette_enable = m_palette != nullptr;
    m_culling_enable = m_context.GetFrustumCullingEnable(&m_culling_frustum, &m_culling_view) && !m_palette_enable;
    if (m_material_enable) {
        m_materials = model->m_materials;
        if (m_materials) {
            m_context.m_state.m_material_container = m_materials->container;
            setMaterialEnable(m_context, 1);
        } else {
            setMaterialEnable(m_context, 0);
        }
    }
    if (m_texture_enable) {
        EmTextureContainer* textures = model->m_textures;
        if (textures) {
            m_context.m_state.m_texture_container = textures;
            setTextureEnable(m_context, 1);
        } else {
            setTextureEnable(m_context, 0);
        }
    }
    return 1;
}

// A group with its sign bit set is hidden.
template <class Traits>
int ModelRenderer<Traits>::Visit(const ModelGeometryGroup* group) {
    const int visible = group->unk18;
    if (visible >= 0) {
        if (m_palette_enable) setWorldMatrix(m_shader_context, m_world);
        m_shader_context.m_skinning_enable = m_palette_enable;
    }
    return visible;
}

template <class Traits>
void ModelRenderer<Traits>::Visit(const ModelGeometry* geometry) {
    if (m_palette_enable) return;
    int node = geometry->unk0c;
    if (node >= 0 && node < m_node_count) {
        m_local_world = m_node_matrices[node] * m_world;
    } else {
        m_local_world = m_world;
    }
    setWorldMatrix(m_shader_context, m_local_world);
}

template <class Traits>
void ModelRenderer<Traits>::Visit(const ModelMeshGroup* group) {
    const ModelMeshGroupCore* core = group->core;
    if (core->empty) return;
    if (m_culling_enable) {
        EmVector out;
        if (!TestFrustumCulling(core, out)) return;
    }
    sub_1800abff0(&m_context, const_cast<ModelMeshGroup*>(group));

    EmMaterial* material = nullptr;
    unsigned int result = 0;
    SetMaterial(group, core, material, result);
    if ((m_context.m_state.m_flags & EmDrawContext::FLAG_TEXTURE) && m_context.m_state.m_texture_container)
        SetTexture(group, material);
    if (m_context.m_state.m_flags & EmDrawContext::FLAG_SHADOW_MAP_TEXTURE) m_context.ApplyShadowMapTexture();
    SetVertexDeclaration(core);
    EmVertexBufferMemoryPool::m_pInstance->SetVertexBuffer(&m_context, core->vertex_buffer);

    EmCullMode cull = static_cast<EmCullMode>(m_ge_device_context.m_cull_mode);
    EmCullMode back_cull;
    switch (cull) {
    case 1: back_cull = static_cast<EmCullMode>(2); break;
    case 2: back_cull = static_cast<EmCullMode>(1); break;
    default: back_cull = static_cast<EmCullMode>(0); break;
    }
    DrawMeshGroup(group, core, result, cull, back_cull);
    if ((m_context.m_state.m_flags & EmDrawContext::FLAG_MATERIAL) && material) material->EndContext(&m_context);
}

template <class Traits>
int ModelRenderer<Traits>::TestFrustumCulling(const ModelMeshGroupCore* core, EmVector& out) {
    return emCalcViewFrustumCulling(&out, &m_local_world, &m_culling_view, &m_culling_frustum,
                                    reinterpret_cast<const EMG_BOUNDING*>(core->vectors));
}

template <class Traits>
void ModelRenderer<Traits>::SetMaterial(const ModelMeshGroup* group, const ModelMeshGroupCore* core,
                                        EmMaterial*& material, unsigned int& result) {
    EmDrawContext& context = m_context;
    if (!(context.m_state.m_flags & EmDrawContext::FLAG_MATERIAL) || !context.m_state.m_material_container) {
        context.ApplyCommonMaterial(3);
        return;
    }
    int index = group->material_index;
    if (index >= 0) material = context.m_state.m_material_container->m_impl->GetMaterial(index);
    if (material) {
        result = material->BeginContext(&m_context, nullptr, nullptr, -1, nullptr);
        if (result & 2) return;
        const Material* animation = m_materials ? getMaterial(m_materials, index) : nullptr;
        if (animation && animation->animation_flags) {
            const unsigned int flags = animation->animation_flags;
            for (unsigned int i = 0; i < 4; ++i)
                setAnimationColor(m_shader_context, getAnimationColor(*animation, flags, i), i);
            for (unsigned int i = 0; i < 4; ++i)
                setAnimationUvOffset(m_shader_context, getAnimationUvOffset(*animation, flags, i), i);
        } else {
            m_context.m_state.m_material_animation_channel = 0;
        }
        applyMaterial(material, &m_context);
    } else {
        EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
        techniques->m_techniques[techniques->m_unk18]->ApplyTechnique(&m_context);
        EmMatrix wvp;
        EmShaderContext& shader = m_shader_context;
        shader.GetWVPTranspose(wvp);
        shader.m_device->SetVertexShaderConstantFloat(0, wvp.m[0], 4);
    }
}

template <class Traits>
void ModelRenderer<Traits>::SetTexture(const ModelMeshGroup* group, const EmMaterial* material) {
    const ModelSamplerArray* samplers = group->samplers;
    const ModelMeshGroupCore* core = group->core;
    const unsigned int count = core->texture_count;
    const EMG_SAMPLER* textures = reinterpret_cast<const EMG_SAMPLER*>(core->textures);
    const EmTextureContainer* container = m_context.m_state.m_texture_container;
    float scale[2][4] = {{0.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}};
    EmSamplerMemoryPool* pool = EmSamplerMemoryPool::m_pInstance;
    for (unsigned int i = 0; i < count; ++i) {
        const EMG_SAMPLER& texture = textures[i];
        if (container) {
            const EmTexture* t = getTexture(container, texture.texture_index);
            if (t) t->SetTexture(&m_context, i);
        } else {
            EmDrawContext* context = &m_context;
            const EmTexture* t = getTexture(EmCommonTexture::GetInstance(), 0);
            if (t) t->SetTexture(context, i);
        }
        if (samplers)
            pool->SetSampler(&m_context, static_cast<GE::ShaderStage>(4), i,
                             material ? getSampler(samplers->m_material_samplers, samplers->m_count, i)
                                      : getSampler(samplers->m_mesh_samplers, samplers->m_count, i));
        scale[0][i * 2] = texture.scale_u;
        scale[0][i * 2 + 1] = texture.scale_v;
    }
    m_ge_device_context.m_device.SetVertexShaderConstantFloat(0x29, scale[0], 1);
    m_ge_device_context.m_device.SetVertexShaderConstantFloat(0x2a, scale[1], 1);
}

template <class Traits>
void ModelRenderer<Traits>::SetVertexDeclaration(const ModelMeshGroupCore* core) {
    SetVertexDeclarationImpl(core, Tag());
}

template <class Traits>
void ModelRenderer<Traits>::SetVertexDeclarationImpl(const ModelMeshGroupCore* core, RendererBaseTag) {
    EmVsDeclContainer* container = EmVsDeclContainer::GetInstance();
    applyVertexDeclaration(container, &m_context, core->vertex_declaration, -1);
}

template <class Traits>
void ModelRenderer<Traits>::SetVertexDeclarationImpl(const ModelMeshGroupCore* core, RendererInstancedTag) {
    EmVsDeclContainer* container = EmVsDeclContainer::GetInstance();
    applyVertexDeclaration(container, &m_context, core->vertex_declaration, m_instancing->declaration);
}

template <class Traits>
void ModelRenderer<Traits>::DrawMeshGroup(const ModelMeshGroup* group, const ModelMeshGroupCore* core,
                                          const unsigned int& result, const EmCullMode& cull,
                                          const EmCullMode& back_cull) {
    const EmPrimitiveType type = core->primitive_type == 0 ? kTriangleList : kTriangleStrip;
    const unsigned int vertex_count = core->vertex_count;
    const unsigned int mesh_count = group->mesh_count;
    for (unsigned int i = 0; i < mesh_count; ++i) {
        const ModelMesh* mesh = i < group->mesh_count ? group->meshes[i] : nullptr;
        const ModelMeshCore* mesh_core = mesh->core;
        setIndexBuffer(EmIndexBufferMemoryPool::m_pInstance, &m_context, mesh_core->index_buffer);
        if (m_palette_enable) {
            const int* nodes = mesh->node_indices;
            const unsigned int node_count = mesh->node_count;
            for (unsigned int j = 0; j < node_count; ++j)
                m_ge_device_context.m_device.SetVertexShaderConstantFloat(0x63 + j * 3, m_palette[nodes[j]].m[0], 3);
        }
        unsigned int primitive_count = mesh_core->index_count;
        switch (type) {
        case 4: primitive_count /= 3; break;
        case 5: primitive_count -= 2; break;
        }
        DrawMesh(type, vertex_count, primitive_count, result, cull, back_cull);
    }
}

template <class Traits>
void ModelRenderer<Traits>::DrawMesh(const EmPrimitiveType& type, const unsigned int& vertex_count,
                                     const unsigned int& primitive_count, const unsigned int& result,
                                     const EmCullMode& cull, const EmCullMode& back_cull) {
    DrawMeshImpl(type, vertex_count, primitive_count, result, cull, back_cull, Tag());
}

// Two-sided materials draw the back faces first.
template <class Traits>
__declspec(noinline) void ModelRenderer<Traits>::DrawMeshImpl(
    const EmPrimitiveType& type, const unsigned int& vertex_count, const unsigned int& primitive_count,
    const unsigned int& result, const EmCullMode& cull, const EmCullMode& back_cull, RendererBaseTag) {
    if (result & 1) {
        setCullMode(m_ge_device_context, back_cull);
        drawIndexed(m_ge_device_context, type, vertex_count, primitive_count);
        setCullMode(m_ge_device_context, cull);
    }
    drawIndexed(m_ge_device_context, type, vertex_count, primitive_count);
}

template <class Traits>
__declspec(noinline) void ModelRenderer<Traits>::DrawMeshImpl(
    const EmPrimitiveType& type, const unsigned int& vertex_count, const unsigned int& primitive_count,
    const unsigned int& result, const EmCullMode& cull, const EmCullMode& back_cull, RendererInstancedTag) {
    setVertexBuffer(m_ge_device_context, m_instancing->buffer, 1);
    if (result & 1) {
        setCullMode(m_ge_device_context, back_cull);
        drawIndexedInstanced(m_ge_device_context, type, vertex_count, primitive_count, m_instancing->instance_count);
        setCullMode(m_ge_device_context, cull);
    }
    drawIndexedInstanced(m_ge_device_context, type, vertex_count, primitive_count, m_instancing->instance_count);
}

template class ModelRenderer<RendererBaseTraits>;
template class ModelRenderer<RendererInstancedTraits>;

}  // namespace Eva
}  // namespace XG
