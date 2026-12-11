#include <new>
#include <string.h>
#include "Eva/EmModel.h"
#include "Eva/EmObject.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmDrawUtil.h"
#include "Eva/EmIndexBuffer.h"
#include "Eva/EmVertexBuffer.h"
#include "Eva/EmMaterial.h"
#include "Eva/EmMaterialContainer.h"
#include "Eva/EmMaterialContainerList.h"
#include "Eva/EmSampler.h"
#include "Eva/EmTexture.h"
#include "Eva/EmTextureContainer.h"

namespace XG {
namespace Eva {

namespace {

// Lists placed after an object start on 16-byte boundaries.
inline unsigned __int64 alignSize(unsigned __int64 size) { return (size + 0xf) & ~0xfull; }
inline unsigned char* alignPtr(const void* p) {
    return reinterpret_cast<unsigned char*>((reinterpret_cast<unsigned __int64>(p) + 0xf) & ~0xfull);
}

// EMG sampler fields to GE values. GUESS names.
const unsigned int s_filter[] = {1, 1, 2};
const unsigned int s_address[] = {1, 2, 3};

// Texture slots of one mesh.
inline unsigned int samplerCount(const EmMeshGroupShared* shared, int mesh) {
    if (!shared->GetTextureCount()) return 0;
    return shared->GetTexture(shared->GetMesh(mesh)->texture_index)->sampler_count;
}

// EmMaterialContainer::GetMaterial and GetIndex, inlined by LTCG.
inline EmMaterial* getMaterial(const EmMaterialContainer* container, int index) {
    return container->m_impl->GetMaterial(index);
}
inline int getIndex(const EmMaterialContainer* container, const char* name) {
    for (int i = container->m_impl->m_materials.m_count - 1; i >= 0; --i)
        if (_stricmp(container->m_impl->m_materials[i]->m_material->m_name, name) == 0) return i;
    return -1;
}

}  // namespace

// The samplers of one mesh: one set built with its material's settings, one without.
class EmMeshGroup::SamplerArray {
public:
    SamplerArray(const EmMeshGroupShared* shared, int mesh) {
        m_material = 0;
        m_revision = 0;
        unsigned int* list = reinterpret_cast<unsigned int*>(alignPtr(reinterpret_cast<unsigned char*>(this) + sizeof(SamplerArray)));
        m_count = 0;
        if (!shared->GetTextureCount()) return;
        m_count = shared->GetTexture(shared->GetMesh(mesh)->texture_index)->sampler_count;
        if (!m_count) return;
        m_material_samplers = list;
        m_default_samplers = reinterpret_cast<unsigned int*>(alignPtr(m_material_samplers + m_count));
        for (unsigned int i = 0; i < m_count; ++i) {
            m_material_samplers[i] = (unsigned int)-1;
            m_default_samplers[i] = (unsigned int)-1;
        }
    }
    ~SamplerArray() throw();

    // The pools' GetInstance, inlined by LTCG.
    static EmSamplerMemoryPool* samplerPool() { return EmSamplerMemoryPool::m_pInstance; }
    static EmVertexBufferMemoryPool* vertexBufferPool() { return EmVertexBufferMemoryPool::m_pInstance; }
    static EmIndexBufferMemoryPool* indexBufferPool() { return EmIndexBufferMemoryPool::m_pInstance; }
    static EmMaterialContainerList* materialContainerList() { return EmMaterialContainerList::m_pInstance; }

    static void safeRemove(unsigned int& handle) {
        if (handle != (unsigned int)-1) {
            samplerPool()->Remove(handle);
            handle = (unsigned int)-1;
        }
    }

    static unsigned __int64 CalcHeapSize(unsigned int count) {
        unsigned __int64 size = alignSize(sizeof(SamplerArray));
        if (count) {
            size = alignSize(size + count * sizeof(unsigned int));
            size = alignSize(size + count * sizeof(unsigned int));
        }
        return size;
    }

    unsigned int GetMaterialSampler(int i) const {
        return i >= 0 && (unsigned int)i < m_count ? m_material_samplers[i] : (unsigned int)-1;
    }
    unsigned int GetDefaultSampler(int i) const {
        return i >= 0 && (unsigned int)i < m_count ? m_default_samplers[i] : (unsigned int)-1;
    }
    static void createSampler(unsigned int& handle, const GE::SamplerCreationDesc& desc) {
        EmSamplerMemoryPool* pool = samplerPool();
        if (handle != (unsigned int)-1) {
            pool->Remove(handle);
            handle = (unsigned int)-1;
        }
        handle = pool->CreateAddSampler(desc);
    }
    void SetMaterialSampler(int i, const GE::SamplerCreationDesc& desc) {
        if (i >= 0 && (unsigned int)i < m_count) createSampler(m_material_samplers[i], desc);
    }
    void SetDefaultSampler(int i, const GE::SamplerCreationDesc& desc) {
        if (i >= 0 && (unsigned int)i < m_count) createSampler(m_default_samplers[i], desc);
    }

    unsigned int m_count;               // 0x00
    unsigned int* m_material_samplers;  // 0x08
    unsigned int* m_default_samplers;   // 0x10
    EmMaterial* m_material;             // 0x18  the material m_material_samplers were built for
    unsigned int m_revision;            // 0x20  its sampler edit revision then
};

__declspec(noinline) EmMeshGroup::SamplerArray::~SamplerArray() throw() {
    for (unsigned int i = 0; i < m_count; ++i) {
        safeRemove(m_material_samplers[i]);
        safeRemove(m_default_samplers[i]);
    }
}

unsigned __int64 EmMeshGroup::CalcHeapSize(const EmMeshGroupShared* shared) {
    int count = shared->GetMeshCount();
    unsigned __int64 size = alignSize(sizeof(EmMeshGroup));
    size = alignSize(size + count * sizeof(int));
    size = alignSize(size + count * sizeof(SamplerArray*));
    for (int i = 0; i < count; ++i) size = alignSize(size + SamplerArray::CalcHeapSize(samplerCount(shared, i)));
    return size;
}

void EmMeshGroup::Accept(IEmObjectTraverser* traverser, const EmObjectCompiledPair* pair) {
    traverser->VisitMeshGroup(this, pair);
}

EmMeshGroup::EmMeshGroup(const EmMeshGroupShared* shared) {
    m_shared = shared;
    m_mesh_count = shared->GetMeshCount();
    m_texture_count = shared->GetTextureCount();
    unsigned char* p = alignPtr(reinterpret_cast<unsigned char*>(this) + sizeof(EmMeshGroup));
    m_material_indices = reinterpret_cast<int*>(p);
    p = alignPtr(p + shared->GetMeshCount() * sizeof(int));
    int i;
    for (i = 0; i < m_mesh_count; ++i) m_material_indices[i] = -1;
    m_samplers = reinterpret_cast<SamplerArray**>(p);
    p = alignPtr(p + m_mesh_count * sizeof(SamplerArray*));
    for (i = 0; i < m_mesh_count; ++i) {
        m_samplers[i] = new (p) SamplerArray(shared, i);
        p = alignPtr(p + SamplerArray::CalcHeapSize(samplerCount(shared, i)));
    }
    for (i = 0; i < m_mesh_count; ++i) updateSamplers(i, 0);
}

EmMeshGroup::~EmMeshGroup() {
    for (int i = 0; i < m_mesh_count; ++i) {
        if (m_samplers[i]) {
            m_samplers[i]->~SamplerArray();
            m_samplers[i] = 0;
        }
    }
}

const EMG_BOUNDING* EmMeshGroup::GetBounding() const {
    return reinterpret_cast<const EMG_BOUNDING*>(m_shared->info);
}

const EMG_MESH** EmMeshGroup::GetMeshList() const { return m_shared->m_meshes; }

const EMG_MESH* EmMeshGroup::GetMesh(int index) const { return m_shared->GetMesh(index); }

void EmMeshGroup::AssignMaterial(EmMaterialContainer* container) {
    unsigned int format = m_shared->m_header->vertex_format;
    for (int i = 0; i < m_mesh_count; ++i) {
        if (container) {
            m_material_indices[i] = getIndex(container, m_shared->GetMesh(i)->material_name);
            EmMaterial* material = getMaterial(container, m_material_indices[i]);
            if (material) material->m_fvf_flag = format;
        } else {
            m_material_indices[i] = -1;
        }
        updateSamplers(i, container ? getMaterial(container, m_material_indices[i]) : 0);
    }
}

// No /GS cookie in the original (LTCG); safebuffers stands in for that.
__declspec(safebuffers) void EmMeshGroup::Draw(EmDrawContext* context, const EmObjectCompiledPair* pair) {
    if (!pair->first->GetPaletteMatrixEnable() && (context->m_state.m_flags & EmDrawContext::FLAG_FRUSTUM_CULLING)) {
        const EMG_BOUNDING* bounding = reinterpret_cast<const EMG_BOUNDING*>(m_shared->info);
        EmFrustum frustum = context->m_state.m_culling_frustum;
        EmMatrix view = context->m_state.m_culling_matrix;
        EmMatrix world = context->m_shader_context.m_world;
        EmVector out;
        if (!emCalcViewFrustumCulling(&out, &world, &view, &frustum, bounding)) return;
    }
    checkAndKeepSamplersUpToDate(context);
    for (int i = 0; i < m_mesh_count; ++i) DrawMesh(context, pair, i);
}

void EmMeshGroup::DrawMesh(EmDrawContext* context, const EmObjectCompiledPair* pair, int index) {
    const EmObjectCompiled* current = pair->first;
    const EmObjectCompiled* previous = pair->second;
    EmMaterialContainer* container = context->m_state.m_material_container;
    EmTextureContainer* textures = context->m_state.m_texture_container;
    const EMG_MESH* mesh = m_shared->GetMesh(index);
    EmMaterial* material = 0;
    unsigned int result = 0;
    if (container && (context->m_state.m_flags & EmDrawContext::FLAG_MATERIAL)) {
        int material_index = m_material_indices[index];
        material = getMaterial(container, material_index);
        if (material) {
            if (current->GetPaletteMatrixEnable())
                result = material->BeginContext(context, reinterpret_cast<const EmVector*>(mesh), this, index, pair);
            else
                result = material->BeginContext(context, reinterpret_cast<const EmVector*>(mesh), 0, -1, 0);
            if (result & 2) return;
            const EmMaterialValue* values = current->GetMaterialValueList();
            if (values) {
                const EmMaterialValue& value = values[material_index];
                const EmColor& zero = EmMathConst::cZero;
                if (value.flags) {
                    EmShaderContext& shader = context->m_shader_context;
                    shader.m_material_anim_color[0] = value.flags & 0x1 ? value.color[0] : zero;
                    shader.m_material_anim_color[1] = value.flags & 0x2 ? value.color[1] : zero;
                    shader.m_material_anim_color[2] = value.flags & 0x4 ? value.color[2] : zero;
                    shader.m_material_anim_color[3] = value.flags & 0x8 ? value.color[3] : zero;
                    shader.m_material_anim_uv[0] = value.flags & 0x10 ? value.uv_offset[0] : EmMathConst::vZero;
                    shader.m_material_anim_uv[1] = value.flags & 0x20 ? value.uv_offset[1] : EmMathConst::vZero;
                    shader.m_material_anim_uv[2] = value.flags & 0x40 ? value.uv_offset[2] : EmMathConst::vZero;
                    shader.m_material_anim_uv[3] = value.flags & 0x80 ? value.uv_offset[3] : EmMathConst::vZero;
                } else {
                    context->m_state.m_material_animation_channel = 0;
                }
            }
            material->ApplyMaterial(context, 3);
        } else {
            EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
            techniques->m_techniques[techniques->m_unk18]->ApplyTechnique(context);
            EmMatrix wvp;
            context->m_shader_context.GetWVPTranspose(wvp);
            context->m_shader_context.m_device->SetVertexShaderConstantFloat(0, wvp.m[0], 4);
        }
    } else {
        context->ApplyCommonMaterial(3);
    }

    if ((context->m_state.m_flags & EmDrawContext::FLAG_TEXTURE) && textures)
        SetTexture(context, mesh->texture_index, material, m_samplers[index]);
    if (context->m_state.m_flags & EmDrawContext::FLAG_SHADOW_MAP_TEXTURE) context->ApplyShadowMapTexture();

    context->m_ge_device_context.SetInputLayout(
        EmVsDeclContainer::GetInstance()->m_decls[m_shared->m_vs_decl]->m_layout);
    SamplerArray::vertexBufferPool()->SetVertexBuffer(context, m_shared->m_vertex_buffer);
    if (m_shared->m_index_buffers[index])
        SamplerArray::indexBufferPool()->SetIndexBuffer(context, m_shared->m_index_buffers[index]);

    if (current->GetPaletteMatrixEnable()) {
        const unsigned short* bones = mesh->GetBones();
        const EmMatrix* palette = current->GetPaletteMatrixList();
        unsigned int bone_count = mesh->bone_count;
        if (bone_count > 24) return;
        GE::DeviceBase& device = context->m_ge_device_context.m_device;
        unsigned int i;
        if (context->m_state.m_flags & EmDrawContext::FLAG_PREV_PALETTE_MATRIX) {
            const EmMatrix* palette_prev = previous->GetPaletteMatrixList();
            if (EmDraw::GetInstance()->m_flags & 2) {
                for (i = 0; i < bone_count; ++i) {
                    device.SetVertexShaderConstantFloatPointer(0x63 + i * 3, palette[bones[i]].m[0], 3);
                    device.SetVertexShaderConstantFloatPointer(0xab + i * 3, palette_prev[bones[i]].m[0], 3);
                }
            } else {
                for (i = 0; i < bone_count; ++i) {
                    device.SetVertexShaderConstantFloat(0x63 + i * 3, palette[bones[i]].m[0], 3);
                    device.SetVertexShaderConstantFloat(0xab + i * 3, palette_prev[bones[i]].m[0], 3);
                }
            }
        } else if (EmDraw::GetInstance()->m_flags & 2) {
            for (i = 0; i < bone_count; ++i)
                device.SetVertexShaderConstantFloatPointer(0x63 + i * 3, palette[bones[i]].m[0], 3);
        } else {
            for (i = 0; i < bone_count; ++i)
                device.SetVertexShaderConstantFloat(0x63 + i * 3, palette[bones[i]].m[0], 3);
        }
    }

    const EMG_MESH_GROUP* header = m_shared->m_header;
    EmGeDeviceContext& gdc = context->m_ge_device_context;
    switch (header->primitive_type) {
    case 0:  // triangle list
        if (result & 1) {
            EmCullMode cull;
            gdc.GetCullMode(cull);
            gdc.SetCullMode((EmCullMode)1);
            gdc.DrawIndexedPrimitive((EmPrimitiveType)4, header->vertex_count, mesh->index_count / 3, 0, 0);
            gdc.SetCullMode(cull);
        } else {
            gdc.DrawIndexedPrimitive((EmPrimitiveType)4, header->vertex_count, mesh->index_count / 3, 0, 0);
        }
        break;
    case 1:  // triangle strip
        if (result & 1) {
            EmCullMode cull;
            gdc.GetCullMode(cull);
            gdc.SetCullMode((EmCullMode)1);
            gdc.DrawIndexedPrimitive((EmPrimitiveType)5, header->vertex_count, mesh->index_count - 2, 0, 0);
            gdc.SetCullMode(cull);
        } else {
            gdc.DrawIndexedPrimitive((EmPrimitiveType)5, header->vertex_count, mesh->index_count - 2, 0, 0);
        }
        break;
    }
    if ((context->m_state.m_flags & EmDrawContext::FLAG_MATERIAL) && material) material->EndContext(context);
}

void EmMeshGroup::SetTexture(EmDrawContext* context, int texture, EmMaterial* material, SamplerArray* samplers) {
    const EMG_TEXTURE* data = m_shared->m_textures[texture];
    if (!data) return;
    // Per-slot uv scales, two slots to a register.
    float scale[2][4] = {{1.0f, 1.0f, 1.0f, 1.0f}, {1.0f, 1.0f, 1.0f, 1.0f}};
    float* dst[8] = {&scale[0][0], &scale[0][1], &scale[0][2], &scale[0][3],
                     &scale[1][0], &scale[1][1], &scale[1][2], &scale[1][3]};
    EmSamplerMemoryPool* pool = SamplerArray::samplerPool();
    EmTextureContainer* textures = context->m_state.m_texture_container;
    __int64 count = data->sampler_count;
    for (int i = 0; i < count; ++i) {
        const EMG_SAMPLER& sampler = data->samplers[i];
        const EmTexture* t;
        if (textures) {
            unsigned int slot = sampler.texture_index;
            t = slot < textures->m_textures.m_count ? textures->m_textures[slot] : 0;
        } else {
            EmTextureContainer* common = EmCommonTexture::GetInstance();
            t = common->m_textures.m_count ? common->m_textures[0] : 0;
        }
        if (t) t->SetTexture(context, i);
        if (samplers) {
            unsigned int handle = material ? samplers->GetMaterialSampler(i) : samplers->GetDefaultSampler(i);
            pool->SetSampler(context, (GE::ShaderStage)4, i, handle);
        }
        *dst[i * 2] = sampler.scale_u;
        *dst[i * 2 + 1] = sampler.scale_v;
    }
    context->m_ge_device_context.m_device.SetVertexShaderConstantFloat(0x29, scale[0], 1);
    context->m_ge_device_context.m_device.SetVertexShaderConstantFloat(0x2a, scale[1], 1);
}

__declspec(noinline) __declspec(safebuffers) void EmMeshGroup::updateSamplers(int index, EmMaterial* material) {
    const EmMeshGroupShared* shared = m_shared;
    const EMG_TEXTURE* data = shared->GetTextureCount() ? shared->GetTexture(shared->GetMesh(index)->texture_index) : 0;
    const EmContextParameter* param = material ? &material->m_context_param : 0;
    __int64 count = data ? data->sampler_count : 0;
    for (int i = 0; i < count; ++i) {
        const EMG_SAMPLER& sampler = data->samplers[i];
        GE::SamplerCreationDesc desc;
        desc.filter_min = 1;
        desc.filter_mag = 1;
        desc.filter_mip = 0;
        desc.unk0c = 0;
        desc.address_u = s_address[sampler.address >> 4];
        desc.address_v = s_address[sampler.address & 0xf];
        desc.address_w = 1;
        desc.mip_lod_bias = 0.0f;
        desc.max_anisotropy = 1;
        desc.comparison = 1;
        desc.border_color = 0xffffffff;
        desc.min_lod = -3.402823466e+38f;
        desc.max_lod = 3.402823466e+38f;
        if (!param || !(param->m_texture_filter_mask & (1 << i))) {
            desc.filter_mip = 2;
            desc.unk0c = 0;
            desc.filter_min = s_filter[sampler.filter & 0xf];
            desc.filter_mag = s_filter[sampler.filter >> 4];
        }
        if (material) {
            material->ReflectMaterialOnSamplerDesc(&desc, i);
            m_samplers[index]->SetMaterialSampler(i, desc);
        } else {
            m_samplers[index]->SetDefaultSampler(i, desc);
        }
    }
    SamplerArray* samplers = m_samplers[index];
    samplers->m_material = material;
    samplers->m_revision = material ? material->m_context_param.m_revision : 0;
}

void EmMeshGroup::checkAndKeepSamplersUpToDate(EmDrawContext* context) {
    EmMaterialContainer* container = context->m_state.m_material_container;
    if (!container || !(context->m_state.m_flags & EmDrawContext::FLAG_MATERIAL)) return;
    if (SamplerArray::materialContainerList()->m_internal->m_count <= 0) return;
    for (int i = 0; i < m_mesh_count; ++i) {
        EmMaterial* material = getMaterial(container, m_material_indices[i]);
        if (!material) continue;
        const SamplerArray* samplers = m_samplers[i];
        if (samplers->m_material != material || samplers->m_revision != material->m_context_param.m_revision) {
            AssignMaterial(container);
            return;
        }
    }
}

}  // namespace Eva
}  // namespace XG
