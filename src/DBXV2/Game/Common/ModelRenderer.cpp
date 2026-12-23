// The game's own model renderers, after Eva::ModelRenderer of xgcore.
#include "Game/Common/ModelRenderer.h"

#include "Eva/EmIndexBuffer.h"
#include "Eva/EmMaterial.h"
#include "Eva/EmMaterialContainer.h"
#include "Eva/EmSampler.h"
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
#include "Game/Battle/FpfMath.h"

namespace XG {
namespace Game {
namespace Common {

using namespace Eva;

namespace {

const EmPrimitiveType kTriangleList = static_cast<EmPrimitiveType>(4);
const EmPrimitiveType kTriangleStrip = static_cast<EmPrimitiveType>(5);

// The three rows of a matrix that a skinning shader reads.
struct PaletteRow {
    float m[12];
};

// The same source as xgcore's product, on the game's function.
inline EmMatrix Multiply(const EmMatrix& a, const EmMatrix& b) {
    EmMatrix r = a;
    return *Battle::PostMultiplyMatrix(&r, &b);
}

}  // namespace

template <class Traits>
void ModelRenderer<Traits>::ClearPart() {
    m_motion->part_groups = nullptr;
}

template <class Traits>
void ModelRenderer<Traits>::SetPart(unsigned int part) {
    if (m_motion->groups && part < m_motion->groups->size()) m_motion->part_groups = &(*m_motion->groups)[part];
}

template <>
int ModelRenderer<RendererMotionTraits>::Visit(const Model* model) {
    m_palette_enable = m_palette != nullptr;
    m_culling_enable = m_context.GetFrustumCullingEnable(&m_culling_frustum, &m_culling_view) && !m_palette_enable;
    m_materials = model->GetMaterialManager();
    if (m_context.GetMaterialEnable()) {
        if (m_materials) {
            m_context.SetMaterialContainer(const_cast<EmMaterialContainer*>(m_materials->GetCore()));
            m_context.SetMaterialEnable(1);
        } else {
            m_context.SetMaterialEnable(0);
        }
    }
    if (m_context.GetTextureEnable()) {
        const EmTextureContainer* textures = model->GetTexture();
        if (textures) {
            m_context.SetTextureContainer(const_cast<EmTextureContainer*>(textures));
            m_context.SetTextureEnable(1);
        } else {
            m_context.SetTextureEnable(0);
        }
    }
    return 1;
}

template <>
int ModelRenderer<RendererMaterialTraits>::Visit(const Model* model) {
    m_palette_enable = m_palette != nullptr;
    m_culling_enable = m_context.GetFrustumCullingEnable(&m_culling_frustum, &m_culling_view) && !m_palette_enable;
    if (m_material_enable) {
        m_materials = model->GetMaterialManager();
        if (m_materials) {
            m_context.SetMaterialContainer(m_source->materials);
            m_context.SetMaterialEnable(1);
        } else {
            m_context.SetMaterialEnable(0);
        }
    }
    if (m_texture_enable) {
        const EmTextureContainer* textures = model->GetTexture();
        if (textures) {
            m_context.SetTextureContainer(const_cast<EmTextureContainer*>(textures));
            m_context.SetTextureEnable(1);
        } else {
            m_context.SetTextureEnable(0);
        }
    }
    return 1;
}

template <class Traits>
int ModelRenderer<Traits>::Visit(const ModelGeometryGroup* group) {
    const int index = group->GetGeometryIndex();
    if (index >= 0) {
        if (m_palette_enable) {
            m_shader_context.SetWorldMatrix(m_world);
            if (m_context.GetPrevPaletteMatrixEnable()) m_shader_context.SetWorldMatrixPrev(m_motion->prev_world);
        }
        m_shader_context.SetSkinningEnable(m_palette_enable, 0);
    }
    return index;
}

template <>
void ModelRenderer<RendererMotionTraits>::Visit(const ModelGeometry* geometry) {
    if (m_palette_enable) return;
    const int node = geometry->GetNodeIndex();
    if (node >= 0 && node < m_node_count) {
        m_local_world = Multiply(m_node_matrices[node], m_world);
    } else {
        m_local_world = m_world;
    }
    m_shader_context.SetWorldMatrix(m_local_world);
    if (m_context.GetPrevPaletteMatrixEnable()) {
        if (node >= 0 && node < m_node_count && m_motion->prev_global) {
            RendererMotionParam* motion = m_motion;
            motion->prev_local_world = Multiply(motion->prev_global[node], motion->prev_world);
        } else {
            m_motion->prev_local_world = m_motion->prev_world;
        }
        m_shader_context.SetWorldMatrixPrev(m_motion->prev_local_world);
    }
}

template <>
void ModelRenderer<RendererMaterialTraits>::Visit(const ModelGeometry* geometry) {
    if (m_palette_enable) return;
    const int node = geometry->GetNodeIndex();
    if (node >= 0 && node < m_node_count) {
        m_local_world = Multiply(m_node_matrices[node], m_world);
    } else {
        m_local_world = m_world;
    }
    m_shader_context.SetWorldMatrix(m_local_world);
}

template <class Traits>
int ModelRenderer<Traits>::Visit(const ModelMeshGroup* group) {
    const ModelMeshGroupCore* core = group->GetCore();
    if (core->empty) return 0;
    if (m_culling_enable) {
        EmVector out;
        if (!emCalcViewFrustumCulling(&out, &m_local_world, &m_culling_view, &m_culling_frustum,
                                      reinterpret_cast<const EMG_BOUNDING*>(core->vectors)))
            return 0;
    }
    if (core->vertex_buffer == ~0u) return 0;

    EmMaterial* material = nullptr;
    unsigned int result = 0;
    if (!SetMaterial(group, core, material, result)) return 0;
    if (m_context.GetTextureEnable() && m_context.GetTextureContainer()) SetTexture(group, material);
    if (m_context.GetShadowMapTextureEnable()) m_context.ApplyShadowMapTexture();
    EmVsDeclContainer::GetInstance()->ApplyVertexDeclaration(&m_context, core->vertex_declaration, -1);
    EmVertexBufferMemoryPool::GetInstance()->SetVertexBuffer(&m_context, core->vertex_buffer);

    EmCullMode cull;
    m_ge_device_context.GetCullMode(cull);
    EmCullMode back_cull;
    switch (cull) {
    case 1: back_cull = static_cast<EmCullMode>(2); break;
    case 2: back_cull = static_cast<EmCullMode>(1); break;
    default: back_cull = static_cast<EmCullMode>(0); break;
    }
    DrawMeshGroup(group, core, result, cull, back_cull);
    if (m_context.GetMaterialEnable() && material) material->EndContext(&m_context);
    return 1;
}

template <class Traits>
inline int ModelRenderer<Traits>::SetMaterial(const ModelMeshGroup* group, const ModelMeshGroupCore* core,
                                              EmMaterial*& material, unsigned int& result) {
    return SetMaterialImpl(group, core, material, result, Tag());
}

// Hidden materials and those of a group that is off are not drawn, also in passes without materials.
template <class Traits>
int ModelRenderer<Traits>::SetMaterialImpl(const ModelMeshGroup* group, const ModelMeshGroupCore* core,
                                           EmMaterial*& material, unsigned int& result, RendererMotionTag) {
    const int index = group->GetMaterialIndex();
    if (m_materials) {
        EmMaterialContainer* container = const_cast<EmMaterialContainer*>(m_materials->GetCore());
        if (container) {
            if (m_motion->part_groups) {
                auto it = m_motion->part_groups->find(index);
                if (it != m_motion->part_groups->end() && !(it->second & m_motion->group_mask)) return 0;
            }
            if (index >= 0) material = container->GetMaterial(index);
        }
    }
    if (m_context.GetMaterialEnable()) {
        if (material) {
            if (material->GetContextParameter()->IsHidden()) return 0;
            result = material->BeginContext(&m_context, reinterpret_cast<const EmVector*>(core), nullptr, -1, nullptr);
            if (result & 2) return 0;
            const Material* animation = m_materials ? m_materials->GetMaterial(index) : nullptr;
            if (animation && animation->animation_flags) {
                const unsigned int flags = animation->animation_flags;
                const EmColor* colors = reinterpret_cast<const EmColor*>(animation->animation_values);
                for (unsigned int i = 0; i < 4; ++i)
                    m_shader_context.SetMaterialAnimationColor(flags & (1 << i) ? colors[i] : EmMathConst::cZero, i);
                const EmVector* offsets = animation->animation_values + 4;
                for (unsigned int i = 0; i < 4; ++i)
                    m_shader_context.SetMaterialAnimationUvOffset(
                        flags & (0x10 << i) ? offsets[i] : EmMathConst::vZero, i);
            } else {
                m_context.SetMaterialAnimationChannelFlag(0);
            }
            material->ApplyMaterial(&m_context, 3);
        } else {
            EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
            techniques->ApplyTechnique(&m_context, techniques->GetDefaultTechniqueIndex());
            m_shader_context.ApplyMatrixWVP();
        }
    } else {
        if (material && material->GetContextParameter()->IsHidden()) return 0;
        m_context.ApplyCommonMaterial(3);
    }
    return 1;
}

template <class Traits>
int ModelRenderer<Traits>::SetMaterialImpl(const ModelMeshGroup* group, const ModelMeshGroupCore* core,
                                           EmMaterial*& material, unsigned int& result, RendererMaterialTag) {
    EmMaterialContainer* container;
    if (m_context.GetMaterialEnable() && (container = m_context.GetMaterialContainer()) != nullptr) {
        const int index = group->GetMaterialIndex();
        if (index >= 0) material = container->GetMaterial(index);
        if (material) {
            result = material->BeginContext(&m_context, reinterpret_cast<const EmVector*>(core), nullptr, -1, nullptr);
            if (result & 2) return 0;
            const Material* animation = m_materials ? m_materials->GetMaterial(index) : nullptr;
            if (animation && animation->animation_flags) {
                const unsigned int flags = animation->animation_flags;
                const EmColor* colors = reinterpret_cast<const EmColor*>(animation->animation_values);
                for (unsigned int i = 0; i < 4; ++i)
                    m_shader_context.SetMaterialAnimationColor(flags & (1 << i) ? colors[i] : EmMathConst::cZero, i);
                const EmVector* offsets = animation->animation_values + 4;
                for (unsigned int i = 0; i < 4; ++i)
                    m_shader_context.SetMaterialAnimationUvOffset(
                        flags & (0x10 << i) ? offsets[i] : EmMathConst::vZero, i);
            } else {
                m_context.SetMaterialAnimationChannelFlag(0);
            }
            material->ApplyMaterial(&m_context, 3);
        } else {
            EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
            techniques->ApplyTechnique(&m_context, techniques->GetDefaultTechniqueIndex());
            m_shader_context.ApplyMatrixWVP();
        }
    } else {
        m_context.ApplyCommonMaterial(3);
    }
    return 1;
}

template <class Traits>
inline void ModelRenderer<Traits>::SetTexture(const ModelMeshGroup* group, const EmMaterial* material) {
    const ModelMeshGroupCore* core = group->GetCore();
    const unsigned int count = core->texture_count;
    const EMG_SAMPLER* textures = reinterpret_cast<const EMG_SAMPLER*>(core->textures);
    const EmTextureContainer* container = m_context.GetTextureContainer();
    // The game asks for these two and does not use them.
    if (material) material->GetContextParameter();
    const ModelSamplerArray* samplers = group->GetSamplers();
    if (samplers) samplers->GetSamplerNum();
    float scale[2][4] = {{0.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}};
    for (unsigned int i = 0; i < count; ++i) {
        const EMG_SAMPLER& texture = textures[i];
        if (container) container->SetTexture(&m_context, i, texture.texture_index);
        else EmCommonTexture::GetInstance()->SetTexture(&m_context, i, 0);
        EmSamplerMemoryPool* pool = EmSamplerMemoryPool::GetInstance();
        if (samplers)
            pool->SetSampler(&m_context, static_cast<GE::ShaderStage>(4), i,
                             material ? samplers->GetMaterialSampler(i) : samplers->GetMeshSampler(i));
        scale[0][i * 2] = texture.scale_u;
        scale[0][i * 2 + 1] = texture.scale_v;
    }
    m_ge_device_context.SetVertexShaderConstantF(0x29, scale[0], 2);
}

// Two-sided materials draw the back faces first.
template <class Traits>
void ModelRenderer<Traits>::DrawMeshGroup(const ModelMeshGroup* group, const ModelMeshGroupCore* core,
                                          const unsigned int& result, const EmCullMode& cull,
                                          const EmCullMode& back_cull) {
    const EmPrimitiveType type = core->primitive_type == 0 ? kTriangleList : kTriangleStrip;
    const unsigned int vertex_count = core->vertex_count;
    for (unsigned int i = 0, mesh_count = group->GetMeshNum(); i < mesh_count; ++i) {
        const ModelMesh* mesh = group->GetMesh(i);
        const ModelMeshCore* mesh_core = mesh->GetCore();
        EmIndexBufferMemoryPool::GetInstance()->SetIndexBuffer(&m_context, mesh_core->index_buffer);
        if (m_palette_enable) {
            const int prev_enable = m_context.GetPrevPaletteMatrixEnable();
            const int* nodes = mesh->GetNodeIndices();
            const unsigned int node_count = mesh->GetNodeNum();
            PaletteRow rows[24];
            PaletteRow* row = rows;
            for (unsigned int j = 0; j < node_count; ++j)
                *row++ = reinterpret_cast<const PaletteRow&>(m_palette[nodes[j]]);
            m_ge_device_context.SetVertexShaderConstantF(0x63, rows[0].m, node_count * 3);
            if (prev_enable && m_motion->prev_skin) {
                row = rows;
                for (unsigned int j = 0; j < node_count; ++j) {
                    const EmMatrix* matrix = m_motion->prev_skin + nodes[j];
                    *row++ = *reinterpret_cast<const PaletteRow*>(matrix);
                }
                m_ge_device_context.SetVertexShaderConstantF(0xab, rows[0].m, node_count * 3);
            }
        }
        unsigned int primitive_count = mesh_core->index_count;
        switch (type) {
        case 4: primitive_count /= 3; break;
        case 5: primitive_count -= 2; break;
        }
        if (result & 1) {
            m_ge_device_context.SetCullMode(back_cull);
            m_ge_device_context.DrawIndexedPrimitive(type, vertex_count, primitive_count, 0, 0);
            m_ge_device_context.SetCullMode(cull);
        }
        m_ge_device_context.DrawIndexedPrimitive(type, vertex_count, primitive_count, 0, 0);
    }
}

// Members one by one: a whole instantiation would also make each kind's material function for the other.
template void ModelRenderer<RendererMotionTraits>::ClearPart();
template void ModelRenderer<RendererMotionTraits>::SetPart(unsigned int part);
template int ModelRenderer<RendererMotionTraits>::Visit(const ModelGeometryGroup* group);
template int ModelRenderer<RendererMotionTraits>::Visit(const ModelMeshGroup* group);
template int ModelRenderer<RendererMaterialTraits>::Visit(const ModelGeometryGroup* group);
template int ModelRenderer<RendererMaterialTraits>::Visit(const ModelMeshGroup* group);

}  // namespace Common
}  // namespace Game
}  // namespace XG
