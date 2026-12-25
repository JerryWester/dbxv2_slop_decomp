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
#include "Eva/EmMatrixMath.h"
#include "Eva/EmPlacement.h"
#include "Eva/EmSampler.h"
#include "Eva/EmTexture.h"
#include "Eva/EmTextureContainer.h"
#include "Eva/EmDrawImpl.h"

namespace XG {
namespace Eva {

namespace {

// EMG sampler fields to GE values. GUESS names.
const unsigned int s_filter[] = {1, 1, 2};
const unsigned int s_address[] = {1, 2, 3};

// Texture slots of one mesh.
inline unsigned int samplerCount(const EmMeshGroupShared* shared, const EMG_MESH* mesh) {
    return shared->GetTextureCount() > 0 ? shared->GetTexture(mesh->texture_index)->sampler_count : 0;
}

// EmMaterialContainer::GetMaterial and GetIndex, inlined by LTCG.
inline EmMaterial* getMaterial(const EmMaterialContainer* container, int index) {
    if (index < 0 || index >= static_cast<int>(container->m_impl->m_materials.m_count)) return 0;
    return container->m_impl->m_materials[index]->m_material;
}
inline int getIndex(const EmMaterialContainer* container, const char* name) {
    for (int i = container->m_impl->m_materials.m_count - 1; i >= 0; --i)
        if (_stricmp(container->m_impl->m_materials[i]->m_material->m_name, name) == 0) return i;
    return -1;
}

}  // namespace

// --- EmMeshGroup ---------------------------------------------------------

// The samplers of one mesh: one set built with its material's settings, one without.
class EmMeshGroup::SamplerArray {
public:
    SamplerArray(const EmMeshGroupShared* shared, int index) : m_material(0), m_revision(0) {
        unsigned char* p = alignPtr(this + 1);
        const EMG_MESH* mesh = shared->GetMesh(index);
        m_count = 0;
        if (shared->GetTextureCount() > 0) {
            m_count = shared->GetTexture(mesh->texture_index)->sampler_count;
            if (m_count) {
                m_material_samplers = reinterpret_cast<unsigned int*>(p);
                m_default_samplers = reinterpret_cast<unsigned int*>(alignPtr(p + m_count * sizeof(unsigned int)));
                for (unsigned int i = 0; i < m_count; ++i) {
                    m_material_samplers[i] = (unsigned int)-1;
                    m_default_samplers[i] = (unsigned int)-1;
                }
            }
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

    static unsigned __int64 CalcHeapSize(const EmMeshGroupShared* shared, int index) {
        const EMG_MESH* mesh = shared->GetMesh(index);
        unsigned __int64 size = alignSize(sizeof(SamplerArray));
        if (samplerCount(shared, mesh)) {
            const unsigned int count = samplerCount(shared, mesh);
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

__declspec(noinline) unsigned __int64 EmMeshGroup::CalcHeapSize(const EmMeshGroupShared* shared) {
    const int count = shared->GetMeshCount();
    EmHeapSize size(sizeof(EmMeshGroup));
    size.Add(count * sizeof(int));
    size.Add(count * sizeof(SamplerArray*));
    for (int i = 0; i < count; ++i) size.Add(SamplerArray::CalcHeapSize(shared, i));
    return size.Get();
}

void EmMeshGroup::Accept(IEmObjectTraverser* traverser, const EmObjectCompiledPair* pair) {
    traverser->VisitMeshGroup(this, pair);
}

__declspec(noinline) EmMeshGroup::EmMeshGroup(const EmMeshGroupShared* shared) {
    m_shared = shared;
    m_mesh_count = shared->GetMeshCount();
    m_texture_count = shared->GetTextureCount();
    EmHeapCursor cursor(this + 1);
    m_material_indices = static_cast<int*>(cursor.Alloc(m_mesh_count * sizeof(int)));
    int i;
    for (i = 0; i < m_mesh_count; ++i) m_material_indices[i] = -1;
    m_samplers = static_cast<SamplerArray**>(cursor.Alloc(m_mesh_count * sizeof(SamplerArray*)));
    for (i = 0; i < m_mesh_count; ++i) {
        m_samplers[i] = new (EmStorage(cursor.Get())) SamplerArray(shared, i);
        cursor.Skip(SamplerArray::CalcHeapSize(shared, i));
    }
    for (i = 0; i < m_mesh_count; ++i) updateSamplers(i, 0);
}

EmMeshGroup::~EmMeshGroup() throw() {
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

__declspec(noinline) void EmMeshGroup::AssignMaterial(EmMaterialContainer* container) {
    const EMG_MESH** meshes = m_shared->m_meshes;
    unsigned int format = m_shared->m_header->vertex_format;
    for (int i = 0; i < m_mesh_count; ++i) {
        if (container) {
            m_material_indices[i] = getIndex(container, meshes[i]->material_name);
            EmMaterial* material = getMaterial(container, m_material_indices[i]);
            if (material) material->m_fvf_flag = format;
        } else {
            m_material_indices[i] = -1;
        }
        EmMaterial* material = 0;
        if (container) material = getMaterial(container, m_material_indices[i]);
        updateSamplers(i, material);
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
        int bone_count = mesh->bone_count;
        if (bone_count > 24) return;
        int i;
        if (context->m_state.m_flags & EmDrawContext::FLAG_PREV_PALETTE_MATRIX) {
            const EmMatrix* palette_prev = previous->GetPaletteMatrixList();
            if (EmDraw::GetInstance()->m_flags & 2) {
                for (i = 0; i < bone_count; ++i) {
                    int bone = bones[i];
                    context->m_ge_device_context.m_device.SetVertexShaderConstantFloatPointer(0x63 + i * 3, palette[bone].m[0], 3);
                    context->m_ge_device_context.m_device.SetVertexShaderConstantFloatPointer(0xab + i * 3,
                                                                                      palette_prev[bone].m[0], 3);
                }
            } else {
                for (i = 0; i < bone_count; ++i) {
                    int bone = bones[i];
                    context->m_ge_device_context.m_device.SetVertexShaderConstantFloat(0x63 + i * 3, palette[bone].m[0], 3);
                    context->m_ge_device_context.m_device.SetVertexShaderConstantFloat(0xab + i * 3,
                                                                                      palette_prev[bone].m[0], 3);
                }
            }
        } else if (EmDraw::GetInstance()->m_flags & 2) {
            for (i = 0; i < bone_count; ++i)
                context->m_ge_device_context.m_device.SetVertexShaderConstantFloatPointer(0x63 + i * 3, palette[bones[i]].m[0], 3);
        } else {
            for (i = 0; i < bone_count; ++i)
                context->m_ge_device_context.m_device.SetVertexShaderConstantFloat(0x63 + i * 3, palette[bones[i]].m[0], 3);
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
        }
        gdc.DrawIndexedPrimitive((EmPrimitiveType)4, header->vertex_count, mesh->index_count / 3, 0, 0);
        break;
    case 1:  // triangle strip
        if (result & 1) {
            EmCullMode cull;
            gdc.GetCullMode(cull);
            gdc.SetCullMode((EmCullMode)1);
            gdc.DrawIndexedPrimitive((EmPrimitiveType)5, header->vertex_count, mesh->index_count - 2, 0, 0);
            gdc.SetCullMode(cull);
        }
        gdc.DrawIndexedPrimitive((EmPrimitiveType)5, header->vertex_count, mesh->index_count - 2, 0, 0);
        break;
    }
    if ((context->m_state.m_flags & EmDrawContext::FLAG_MATERIAL) && material) material->EndContext(context);
}

void EmMeshGroup::SetTexture(EmDrawContext* context, int texture, EmMaterial* material, SamplerArray* samplers) {
    const EMG_TEXTURE* data = m_shared->m_textures[texture];
    if (!data) return;
    // Per-slot uv scales, two slots to a register.
    EmSamplerMemoryPool* pool = SamplerArray::samplerPool();
    float scale[2][4];
    _mm_storeu_ps(scale[0], _mm_set1_ps(1.0f));
    _mm_storeu_ps(scale[1], _mm_set1_ps(1.0f));
    float* dst[8] = {&scale[0][0], &scale[0][1], &scale[0][2], &scale[0][3],
                     &scale[1][0], &scale[1][1], &scale[1][2], &scale[1][3]};
    EmTextureContainer* textures = context->m_state.m_texture_container;
    __int64 count = data->sampler_count;
    int slot_index = 0;
    for (__int64 i = 0; i < count; ++slot_index, ++i) {
        const EMG_SAMPLER& sampler = data->samplers[i];
        const EmTexture* t;
        if (textures) {
            unsigned int slot = sampler.texture_index;
            t = slot < textures->m_textures.m_count ? textures->m_textures[slot] : 0;
        } else {
            EmTextureContainer* common = EmCommonTexture::GetInstance();
            t = common->m_textures.m_count > 0 ? common->m_textures[0] : 0;
        }
        if (t) t->SetTexture(context, slot_index);
        if (samplers) {
            unsigned int handle = material ? samplers->GetMaterialSampler(slot_index) : samplers->GetDefaultSampler(slot_index);
            pool->SetSampler(context, (GE::ShaderStage)4, slot_index, handle);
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

// --- EmModel -------------------------------------------------------------

unsigned __int64 EmModel::CalcHeapSize(const EmModelShared* shared) {
    const int count = shared->m_mesh_group_count;
    EmHeapSize size(sizeof(EmModel));
    size.Add(count * sizeof(EmMeshGroup*));
    for (int i = 0; i < count; ++i) size.Add(EmMeshGroup::CalcHeapSize(shared->m_mesh_groups[i]));
    return size.Get();
}

namespace {

// What EmShaderContext::SetWorldMatrix, SetWorldMatrixPrev, SetSkinningEnable(e, 0)
// and EmDrawContext::GetPrevPaletteMatrixEnable expand to here.
inline void setWorldMatrix(EmShaderContext& shader, const EmMatrix& m) {
    shader.m_world = m;
    shader.m_matrix_dirty |= EmShaderContext::DIRTY_WORLD_VIEW | EmShaderContext::DIRTY_WVP;
}

inline void setWorldMatrixPrev(EmShaderContext& shader, const EmMatrix& m) { shader.m_world_prev = m; }

inline void setSkinningEnable(EmShaderContext& shader, int enable) { shader.m_skinning_enable = enable; }

inline int isPrevPaletteMatrixEnabled(const EmDrawContext* context) {
    return context->m_state.m_flags & EmDrawContext::FLAG_PREV_PALETTE_MATRIX;
}

}  // namespace

__forceinline void EmModel::Accept(IEmObjectTraverser* traverser, const EmObjectCompiledPair* pair) {
    traverser->VisitModel(this, pair);
    for (int i = 0; i < m_mesh_group_count; ++i) traverser->VisitMeshGroup(m_mesh_groups[i], pair);
}

__declspec(noinline) EmModel::EmModel(const EmModelShared* shared) {
    m_shared = shared;
    m_mesh_group_count = shared->m_mesh_group_count;
    EmHeapCursor cursor(this + 1);
    m_mesh_groups = static_cast<EmMeshGroup**>(cursor.Alloc(m_mesh_group_count * sizeof(EmMeshGroup*)));
    for (int i = 0; i < m_mesh_group_count; ++i) {
        const EmMeshGroupShared* mesh_group = shared->m_mesh_groups[i];
        m_mesh_groups[i] = new (EmStorage(cursor.Get())) EmMeshGroup(mesh_group);
        cursor.Skip(EmMeshGroup::CalcHeapSize(mesh_group));
    }
}

EmModel::~EmModel() throw() {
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
        const int node = m_shared->GetNodeIndex();
        const EmMatrix& local = current->GetLocalMatrixList()[node];
            setWorldMatrix(context->m_shader_context, local * *current->GetBaseMatrix());
        if (isPrevPaletteMatrixEnabled(context)) {
            setWorldMatrixPrev(context->m_shader_context, local * *previous->GetBaseMatrix());
        }
    }
    for (int i = 0; i < m_mesh_group_count; ++i) m_mesh_groups[i]->Draw(context, pair);
}

// --- EmModelGroup --------------------------------------------------------

unsigned __int64 EmModelGroup::CalcHeapSize(const EmModelGroupShared* shared) {
    const int count = shared->m_model_count;
    EmHeapSize size(sizeof(EmModelGroup));
    size.Add(count * sizeof(EmModel*));
    for (int i = 0; i < count; ++i) {
        const EmModelShared* model = shared->m_models[i];
        if (model) size.Add(EmModel::CalcHeapSize(model));
    }
    return size.Get();
}

void EmModelGroup::Accept(IEmObjectTraverser* traverser, const EmObjectCompiledPair* pair) {
    if (!traverser) return;
    if (!pair || !pair->first) return;
    const int* indices = pair->first->GetModelIndexList();
    if (!indices) return;
    int index = indices[m_index];
    if (index < 0) return;
    if (index >= m_model_count) index = 0;
    traverser->VisitModelGroup(this);
    EmModel* model = m_models[index];
    if (model) model->Accept(traverser, pair);
}

EmModelGroup::EmModelGroup(const EmModelGroupShared* shared, int index) {
    m_shared = shared;
    m_model_count = shared->m_model_count;
    m_index = index;
    EmHeapCursor cursor(this + 1);
    m_models = static_cast<EmModel**>(cursor.Alloc(m_model_count * sizeof(EmModel*)));
    for (int i = 0; i < m_model_count; ++i) {
        const EmModelShared* model = shared->m_models[i];
        if (model) {
            m_models[i] = new (EmStorage(cursor.Get())) EmModel(model);
            cursor.Skip(EmModel::CalcHeapSize(model));
        } else {
            m_models[i] = 0;
        }
    }
}

EmModelGroup::~EmModelGroup() throw() {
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
        setWorldMatrix(context->m_shader_context, *current->GetBaseMatrix());
        if (isPrevPaletteMatrixEnabled(context))
            setWorldMatrixPrev(context->m_shader_context, *previous->GetBaseMatrix());
        setSkinningEnable(context->m_shader_context, 1);
    }
    EmModel* model = m_models[index];
    if (model) model->Draw(context, pair);
}

// --- EmModelGroupShared --------------------------------------------------

EmModelGroupShared::EmModelGroupShared(const EMO_MODEL_GROUP* header, const EMO_MODEL_GROUP* source) {
    m_header = header;
    m_model_count = header->model_count;
    EmHeapCursor cursor(this + 1);
    m_models = static_cast<EmModelShared**>(cursor.Alloc(m_model_count * sizeof(EmModelShared*)));
    for (int i = 0; i < m_model_count; ++i) {
        const EMG_HEADER* model = header->GetModel(i);
        if (model) {
            if (source)
                m_models[i] = new (EmStorage(cursor.Get())) EmModelShared(model, source->GetModel(i));
            else
                m_models[i] = new (EmStorage(cursor.Get())) EmModelShared(model, 0);
            cursor.Skip(EmModelShared::CalcHeapSize(model));
        } else {
            m_models[i] = 0;
        }
    }
}

EmModelGroupShared::~EmModelGroupShared() throw() {
    for (int i = 0; i < m_model_count; ++i) {
        if (m_models[i]) {
            m_models[i]->~EmModelShared();
            m_models[i] = 0;
        }
    }
}

// --- EmModelShared -------------------------------------------------------

__declspec(noinline) unsigned __int64 EmModelShared::CalcHeapSize(const EMG_HEADER* header) {
    const int count = header->mesh_group_count;
    EmHeapSize size(sizeof(EmModelShared));
    size.Add(count * sizeof(EmMeshGroupShared*));
    for (int i = 0; i < count; ++i) size.Add(EmMeshGroupShared::CalcHeapSize(header->GetMeshGroup(i)));
    return size.Get();
}

__declspec(noinline) EmModelShared::EmModelShared(const EMG_HEADER* header, const EMG_HEADER* source) {
    m_header = header;
    m_mesh_group_count = header->mesh_group_count;
    EmHeapCursor cursor(this + 1);
    m_mesh_groups = static_cast<EmMeshGroupShared**>(cursor.Alloc(m_mesh_group_count * sizeof(EmMeshGroupShared*)));
    for (int i = 0; i < m_mesh_group_count; ++i) {
        const EMG_MESH_GROUP* mesh_group = header->GetMeshGroup(i);
        if (source)
            m_mesh_groups[i] = new (EmStorage(cursor.Get())) EmMeshGroupShared(mesh_group, source->GetMeshGroup(i));
        else
            m_mesh_groups[i] = new (EmStorage(cursor.Get())) EmMeshGroupShared(mesh_group, 0);
        cursor.Skip(EmMeshGroupShared::CalcHeapSize(mesh_group));
    }
}

EmModelShared::~EmModelShared() throw() {
    for (int i = 0; i < m_mesh_group_count; ++i) {
        if (m_mesh_groups[i]) {
            m_mesh_groups[i]->~EmMeshGroupShared();
            m_mesh_groups[i] = 0;
        }
    }
}

// --- EmMeshGroupShared ---------------------------------------------------

unsigned __int64 EmMeshGroupShared::CalcHeapSize(const EMG_MESH_GROUP* header) {
    const int mesh_count = header->mesh_count;
    const int texture_count = header->texture_count;
    EmHeapSize size(sizeof(EmMeshGroupShared));
    size.Add(mesh_count * sizeof(EMG_MESH*));
    size.Add(texture_count * sizeof(EMG_TEXTURE*));
    size.Add(mesh_count * sizeof(unsigned int));
    size.Add(mesh_count * sizeof(int));
    return size.Get();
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
    const void* data;
    unsigned int vertex_count;
    unsigned int vertex_size;
    if (source) {
        data = source->GetVertices();
        vertex_count = source->vertex_count;
        vertex_size = source->vertex_size;
    } else {
        data = m_header->GetVertices();
        vertex_count = m_header->vertex_count;
        vertex_size = m_header->vertex_size;
    }
    m_vertex_buffer = EmVertexBufferMemoryPool::GetInstance()->CreateAddVB(
        data, vertex_count, vertex_size, static_cast<EmVertexBufferUsageType>(0), 0);
    EmIndexBufferMemoryPool* index_pool = EmIndexBufferMemoryPool::GetInstance();
    for (int k = 0; k < m_mesh_count; ++k)
        m_index_buffers[k] =
            index_pool->CreateAddIB(m_meshes[k]->indices, m_meshes[k]->index_count,
                                    static_cast<EmIndexBufferElementType>(2), 0);

    EmVsDeclContainer* decls = EmVsDeclContainer::GetInstance();
    const unsigned int decl = decls->GetIndex(m_header->vertex_format);
    m_vs_decl = decl;

    // Find the blend indices and record the palette entry each mesh uses most.
    const EmVertexElementList& list = g_vertex_element_lists[decls->m_decls[decl]->m_type];
    for (unsigned int e = 0; e < list.count - 1; ++e) {
        if (list.elements[e].usage != 1) continue;
        unsigned short offset = list.elements[e].offset;
        if (offset >= 0xffff) break;
        unsigned short stride = m_header->vertex_size;
        const unsigned char* blend = reinterpret_cast<const unsigned char*>(
                                         source ? source->GetVertices() : m_header->GetVertices()) + offset;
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

__declspec(noinline) EmMeshGroupShared::~EmMeshGroupShared() throw() {
    EmIndexBufferMemoryPool* index_pool = EmIndexBufferMemoryPool::GetInstance();
    for (int i = 0; i < m_mesh_count; ++i) index_pool->Remove(m_index_buffers[i]);
    EmVertexBufferMemoryPool::GetInstance()->Remove(m_vertex_buffer);
}

}  // namespace Eva
}  // namespace XG
