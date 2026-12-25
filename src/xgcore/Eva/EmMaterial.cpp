#include "Eva/EmMaterial.h"
#include "Eva/EmMaterialImpl.h"
#include "Eva/EmMatrixMath.h"
#include "Eva/EmModel.h"
#include "Eva/EmObject.h"
#include "Eva/EmTechniqueNameMap.h"
#include <array>
#include <math.h>
#include <string.h>

// Called in retail, not expanded (0x1800319a0).
extern template void std::_Tree<std::_Tmap_traits<unsigned int, XG::Eva::IEmMaterialCallbackFunctor*,
    std::greater<unsigned int>, std::allocator<std::pair<const unsigned int, XG::Eva::IEmMaterialCallbackFunctor*>>,
    true>>::clear() noexcept;

namespace XG {
namespace Eva {

extern const EmShaderParamInfo g_shader_param_info[0x66];  // dat_180111350
extern const char g_context_parameter_names[26][32];      // dat_18010ffa0

namespace {

// The technique a material falls back to when its own cannot be created.
const char kDefaultTechnique[] = "White";

enum {
    CMD_COLOR_WRITE = 0x0f,
    CMD_STENCIL_TEST = 0x15,
    CMD_SET_CULL_MODE = 0x1a,
    CMD_BLEND_STATE = 0x1c,
    CMD_SET_ALPHA_TO_COVERAGE = 0x1e,
    CMD_PS_CONSTANT_BOOL = 0x35,
};

enum {
    PSB_MRT_GLARE = 3,
    PSB_MRT_DEPTH = 4,
};

// Pass numbers of EmGeDeviceContext::m_priority2.
enum {
    PASS_BLEND_SORT = 5,
    PASS_BLEND = 6,
    PASS_BLEND_ADD = 7,
    PASS_BLEND_SUB = 8,
};

// EmDrawContext flag 0x400: GUESS, draw every blend into the sorted pass.
const unsigned int FLAG_BLEND_SORT_ALL = 0x400;

const unsigned int FLAG_SUB_SCENE = EmContextParameter::FLAG_NO_EDGE | EmContextParameter::FLAG_SHIMMER |
                                    EmContextParameter::FLAG_BLUR | EmContextParameter::FLAG_LOW_REZ |
                                    EmContextParameter::FLAG_LOW_REZ_SMOKE;
const unsigned int FLAG_ANY_LOW_REZ = EmContextParameter::FLAG_LOW_REZ | EmContextParameter::FLAG_LOW_REZ_SMOKE;
const unsigned int FLAG_Z_MASK = EmContextParameter::FLAG_Z_TEST_MASK | EmContextParameter::FLAG_Z_WRITE_MASK;

// GE::DeviceBase and EmGeDeviceContext setters, inlined here by LTCG.
__forceinline void pushCommand(GE::DeviceBase& device, unsigned int id, unsigned long long value) {
    unsigned long long* cmd = device.m_command_list->Allocate(2, 8);
    cmd[0] = (id << 16) | 2;
    cmd[1] = value;
}

__forceinline void setColorBufferMaskMrt(EmGeDeviceContext* gdc, unsigned int mask, unsigned int index) {
    unsigned long long* cmd = gdc->m_device.m_command_list->Allocate(3, 8);
    cmd[0] = (CMD_COLOR_WRITE << 16) | 3;
    cmd[1] = index;
    cmd[2] = mask;
    gdc->m_color_mask[index] = mask;
}

__forceinline void applyColorBufferMaskMrt(EmGeDeviceContext* gdc, unsigned int index) {
    unsigned long long* cmd = gdc->m_device.m_command_list->Allocate(3, 8);
    cmd[0] = (CMD_COLOR_WRITE << 16) | 3;
    cmd[1] = index;
    cmd[2] = gdc->m_color_mask[index];
}

__forceinline void setBlendState(EmGeDeviceContext* gdc, unsigned int index, unsigned int blend) {
    unsigned long long* cmd = gdc->m_device.m_command_list->Allocate(3, 8);
    cmd[0] = (CMD_BLEND_STATE << 16) | 3;
    cmd[1] = index;
    cmd[2] = blend;
    gdc->m_blend[index].value = blend;
}

__forceinline void setCullMode(EmGeDeviceContext* gdc, unsigned int mode) {
    pushCommand(gdc->m_device, CMD_SET_CULL_MODE, mode);
    gdc->m_cull_mode = mode;
}

// EmShaderContext::ApplyMrtGlare(0) and ApplyMrtDepth(0).
__forceinline void clearPsBool(GE::DeviceBase* device, unsigned int reg) {
    unsigned long long* cmd = device->m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_PS_CONSTANT_BOOL << 16) | 4;
    cmd[1] = (reg << 16) | 1;
    *reinterpret_cast<int*>(&cmd[3]) = 0;
}

// EmShaderContext::GetNearFar.
__forceinline void getNearFar(const EmShaderContext* sc, float& near_clip, float& far_clip) {
    if (sc->m_matrix_dirty & 0x10) {
        float m22 = sc->m_projection.m[2][2];
        float n = -(sc->m_projection.m[3][2] / m22);
        sc->m_matrix_dirty &= ~0x10u;
        sc->m_near = n;
        sc->m_far = -((n * m22) / (1.0f - m22));
    }
    near_clip = sc->m_near;
    far_clip = sc->m_far;
}

// Blend states of the alpha blend types (GE::Blend values).
const unsigned int BLEND_ALPHA = 0x6250625;
const unsigned int BLEND_ADD = 0x2250225;
const unsigned int BLEND_SUB = 0x2650265;
const unsigned int BLEND_ALPHA_LOW_REZ = 0x6210625;
const unsigned int BLEND_ADD_LOW_REZ = 0x2210225;
const unsigned int BLEND_DEFAULT = 0x1220122;

// Sampler settings of EmContextParameter::m_texture_filter (log2 of the anisotropy).
struct TextureFilterDesc {
    int anisotropic;
    unsigned int filter_min;
    unsigned int filter_mip;
};

const TextureFilterDesc s_texture_filter[5] = {
    {0, 1, 0}, {1, 2, 2}, {1, 2, 2}, {1, 2, 2}, {1, 2, 2},
};

__forceinline void setBlendPair(EmGeDeviceContext* gdc, unsigned int value) {
    GE::Blend blend;
    blend.value = value;
    gdc->SetBlendState(0, blend);
    gdc->SetBlendState(1, blend);
}

__forceinline float rowLength(const EmMatrix& m, int row) {
    return sqrtf(m.m[row][0] * m.m[row][0] + m.m[row][1] * m.m[row][1] + m.m[row][2] * m.m[row][2]);
}

}  // namespace

// View-space depth of a mesh's bounding sphere centre. Skinned meshes move the
// centre with the mesh's most used palette matrix (sub_180030270).
static __declspec(noinline) float calcViewDepth(const EmShaderContext* sc, const EmVector* center,
                                                const EmMeshGroup* mesh_group, int mesh,
                                                const EmObjectCompiledPair* pair) {
    EmMatrix m;
    sc->GetWV(m);
    EmVector p = *center;
    if (mesh_group && pair && sc->m_skinning_enable) {
        const EmMeshGroupShared* shared = mesh_group->m_shared;
        const EMG_MESH* submesh = shared->m_meshes[mesh];
        int bone = shared->m_main_bones[mesh];
        if (bone >= 0) {
            const EmMatrix& palette = pair->first->GetPaletteMatrixList()[submesh->GetBones()[bone]];
            EmMatrix t;
            TransposeDirect(t, palette);
            t.m[0][3] = 0.0f;
            t.m[1][3] = 0.0f;
            t.m[2][3] = 0.0f;
            t.m[3][3] = 1.0f;
            m = t * m;
        }
    }
    __m128 v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(p.x), m.r[0]),
                                                 _mm_mul_ps(_mm_set1_ps(p.y), m.r[1])),
                                      _mm_mul_ps(_mm_set1_ps(p.z), m.r[2])),
                           m.r[3]);
    return _mm_cvtss_f32(_mm_shuffle_ps(v, v, 0xaa));
}

// Lifetime ---------------------------------------------------------------------

EmMaterial::EmMaterial(void*) : m_name(), m_tech_name(), m_tech_config() {
    m_tech_index = (unsigned int)-1;
    m_unk74 = 0;
    m_fvf_flag = 0;
    m_driver_flag.Clear();
    ClearContextParameter();
    m_priority0 = (unsigned int)-1;
    m_priority1 = (unsigned int)-1;
    m_priority2 = (unsigned int)-1;
    m_priority3 = (unsigned int)-1;
    m_keep_blend = 1;
    m_saved_cull_mode = 2;
    m_saved_alpha_test_enable = 0;
    m_saved_alpha_test_func = 7;
    m_saved_alpha_test_ref = 0;
    m_saved_color_mask = 0xf;
    m_saved_color_mask_mrt1 = 0xf;
    m_saved_zwrite_enable = 1;
    m_saved_mrt_depth_enable = 0;
    m_saved_zbuffer_enable = 1;
}

EmMaterial::~EmMaterial() { Release(); }

void EmMaterial::Uninstantiate() { delete this; }

EmMaterial* EmMaterial::Instantiate(const char* file, int line, const char* name, void* allocator) {
    return new (file, line, name) EmMaterial(allocator);
}

// Creation ---------------------------------------------------------------------

EmResult EmMaterial::Create(const char* name, const char* tech_name, int user) {
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    m_unk74 = user;
    memset(&m_tech_config, 0, sizeof(m_tech_config));
    strncpy(m_name, name, sizeof(m_name) - 1);
    strncpy(m_tech_name, tech_name, sizeof(m_tech_name) - 1);
    int index = techniques->GetIndex(tech_name);
    if (index >= 0) {
        m_tech_index = index;
        m_driver_flag = techniques->m_techniques.m_data[(unsigned int)index]->m_driver_flag;
        m_driver_chain.Create(m_driver_flag);
        return (EmResult)0;
    }
    return (EmResult)-3;
}

EmResult EmMaterial::Create(const char* name, unsigned int key_id, const void* key, unsigned int key_size,
                            int user) {
    const char* tech_name = nullptr;
    std::array<unsigned char, 16> hash;
    if (!EmTechniqueNameMap::GetInstance()->QueryTechniqueName(&tech_name, &hash, key_id, key, key_size))
        return (EmResult)-3;
    EmResult result = Create(name, tech_name, user);
    m_tech_config.has_key = 1;
    m_tech_config.key_id = key_id;
    memcpy(m_tech_config.hash, hash.data(), sizeof(m_tech_config.hash));
    return result;
}

EmResult EmMaterial::Create(const EMM_MATERIAL_INFO* info, int user) {
    if (Create(info->name, info->tech_name, user) != 0) return Create(info->name, kDefaultTechnique, 0);
    CopyMaterialInfo(info);
    return (EmResult)0;
}

EmResult EmMaterial::Create(const EMM_MATERIAL_INFO* info, const EMM_TECHNIQUE_CONFIG_HEAD* tech_config, int user) {
    EmResult result;
    const EMM_TECHNIQUE_CONFIG* config = nullptr;
    if (tech_config) {
        int index = info->tech_config;
        if (index >= 0 && index < tech_config->count && tech_config->offsets[index])
            config = reinterpret_cast<const EMM_TECHNIQUE_CONFIG*>(reinterpret_cast<const char*>(tech_config) +
                                                                   tech_config->offsets[index]);
    }
    if (config)
        result = Create(info->name, config->key_id, reinterpret_cast<const char*>(config) + config->key_offset,
                        config->key_size, user);
    else
        result = Create(info->name, info->tech_name, user);
    if (result != 0) return Create(info->name, kDefaultTechnique, 0);
    CopyMaterialInfo(info);
    return (EmResult)0;
}

void EmMaterial::Release() {
    memset(&m_tech_config, 0, sizeof(m_tech_config));
    m_driver_chain.Release();
}

// Parameters -------------------------------------------------------------------

void EmMaterial::ClearContextParameter() { memset(&m_context_param, 0, sizeof(m_context_param)); }

void EmMaterial::CopyMaterialInfo(const EMM_MATERIAL_INFO* info) {
    if (info->param_count == 0) return;
    for (int i = 0; i < info->param_count; ++i)
        copyMaterialParam(&m_driver_chain, &m_context_param, &info->params[i]);
}

// The index of a named parameter, or -1. GUESS: names.
static inline int findShaderParam(const char* name) {
    for (int i = 0; i < 0x66; ++i)
        if (!_stricmp(name, g_shader_param_info[i].name)) return i;
    return -1;
}

static inline int findContextParam(const char* name) {
    for (int i = 0; i < 26; ++i)
        if (!_stricmp(name, g_context_parameter_names[i])) return i;
    return -1;
}

__declspec(noinline) void EmMaterial::copyMaterialParam(EmShaderDriverChain* chain, EmContextParameter* param,
                                   const EMM_MATERIAL_PARAMETER* src) {
    if (src->kind == EMM_MATERIAL_PARAMETER::KIND_SHADER) {
        int id = findShaderParam(src->name);
        if (id < 0) return;
        if (src->type == EMM_MATERIAL_PARAMETER::TYPE_FLOAT) {
            for (IEmShaderDriverParam* driver = chain->m_params; driver; driver = driver->m_next)
                driver->SetParameter((EmShaderParamId)id, &src->value.f, 1);
        } else if (src->type == EMM_MATERIAL_PARAMETER::TYPE_INT) {
            float value = (float)src->value.i;
            for (IEmShaderDriverParam* driver = chain->m_params; driver; driver = driver->m_next)
                driver->SetParameter((EmShaderParamId)id, &value, 1);
        }
        return;
    }
    if (src->kind != EMM_MATERIAL_PARAMETER::KIND_CONTEXT) return;

    int name = findContextParam(src->name);
    switch (name) {
    case 14:
    case 15:
    case 16:
    case 17: {
        name -= 14;
        param->SetTextureFilterEnable(name, 1);
        // SetTextureFilter, which reads the old value before its argument here.
        unsigned char old = param->m_texture_filter[(unsigned int)name];
        unsigned char filter = (unsigned char)src->value.i;
        param->m_texture_filter[(unsigned int)name] = filter;
        if (old != filter) param->m_revision++;
        break;
    }
    case 18:
    case 19:
    case 20:
    case 21: {
        param->SetMipMapLodEnable(name - 18, 1);
        // SetMipMapLod, the same.
        float old = param->m_mip_map_lod[(unsigned int)(name - 18)];
        float lod = src->value.f;
        param->m_mip_map_lod[(unsigned int)(name - 18)] = lod;
        if (old != lod) param->m_revision++;
        break;
    }
    case 0: param->SetBackFaceEnable(src->value.i); break;
    case 1: param->SetTwoSidedRenderEnable(src->value.i); break;
    case 2:
        param->SetAlphaTestEnable(1);
        param->SetAlphaTestValue((unsigned char)src->value.i);
        break;
    case 3: param->SetAlphaBlendEnable(src->value.i); break;
    case 4: param->SetAlphaBlendType((unsigned char)src->value.i); break;
    case 5: param->SetZTestMaskEnable(src->value.i); break;
    case 6: param->SetZWriteMaskEnable(src->value.i); break;
    case 7: param->SetGlareEnable(src->value.i); break;
    case 8: param->SetNoEdgeEnable(src->value.i); break;
    case 9: param->SetShimmerEnable(src->value.i); break;
    case 10: param->SetBlurEnable(src->value.i); break;
    case 11: param->SetLowRezEnable(src->value.i); break;
    case 12: param->SetLowRezSmokeEnable(src->value.i); break;
    case 13: param->SetAlphaSortMaskEnable(src->value.i); break;
    case 22: param->m_animation_channel = src->value.i; break;
    case 23: param->SetBillboardEnable(src->value.i); break;
    case 24: param->SetBillboardType((unsigned char)src->value.i); break;
    case 25: param->SetCustomFlag(src->value.i); break;
    }
}

EmTechnique* EmMaterial::GetTechnique() { return EmTechniqueContainer::GetInstance()->m_techniques.m_data[m_tech_index]; }

int EmMaterial::IsValidVertexFormat(unsigned int* missing, unsigned int* unused) const {
    unsigned int fvf = m_fvf_flag;
    unsigned int need = 0;
    EmTechnique* technique = EmTechniqueContainer::GetInstance()->m_techniques.m_data[m_tech_index];
    if (technique) need = technique->m_vertex_shader->m_fvf_flag;
    fvf &= ~0x8000u;
    unsigned int common = need & fvf;
    unsigned int lack = common ^ need;
    if (missing) *missing = lack;
    if (unused) *unused = common ^ fvf;
    return lack == 0;
}

void EmMaterial::CopyMaterial(const EmMaterial* other) {
    for (int id = 0; id < 0x66; ++id) {
        float values[4];
        if (other->GetParameter((EmShaderParamId)id, values, 1) == 1) {
            for (IEmShaderDriverParam* driver = m_driver_chain.m_params; driver; driver = driver->m_next)
                driver->SetParameter((EmShaderParamId)id, values, 1);
        }
    }
    m_context_param = other->m_context_param;
    for (int i = 0; i < 4; ++i) m_callbacks[i] = other->m_callbacks[i];
}

void EmMaterial::ReflectMaterialOnSamplerDesc(GE::SamplerCreationDesc* desc, int sampler) const {
    if (m_context_param.IsTextureFilter(sampler)) {
        unsigned char value = m_context_param.m_texture_filter[(unsigned int)sampler];
        unsigned int filter = value < 4 ? value : 4;
        int filter_mip = s_texture_filter[filter].filter_mip;
        int filter_min = s_texture_filter[filter].filter_min;
        desc->filter_min = filter_min;
        desc->filter_mag = 2;
        desc->filter_mip = filter_mip;
        desc->unk0c = 0;
        if (s_texture_filter[filter].anisotropic) {
            desc->filter_min = 2;
            desc->filter_mag = 2;
            desc->filter_mip = 2;
            desc->unk0c = 1;
        }
        desc->max_anisotropy = m_context_param.GetAnisotropy(sampler);
    }
    if (m_context_param.IsMipMapLod(sampler)) {
        float value = m_context_param.GetMipMapLod(sampler);
        float lod;
        if (value < -1.0f) lod = -1.0f; else lod = value < 1.0f ? value : 1.0f;
        desc->mip_lod_bias = lod * (lod < 0.0f ? 16.0f : 15.96875f);
    }
}

int EmMaterial::SetParameter(EmShaderParamId id, const float* values, int count) {
    int result = 0;
    for (IEmShaderDriverParam* driver = m_driver_chain.m_params; driver; driver = driver->m_next)
        if (driver->SetParameter(id, values, count) == 1) result = 1;
    return result;
}

int EmMaterial::GetParameter(EmShaderParamId id, float* values, int count) const {
    int result = 0;
    for (IEmShaderDriverParam* driver = m_driver_chain.m_params; driver; driver = driver->m_next) {
        result = driver->GetParameter(id, values, count);
        if (result == 1) return 1;
    }
    return result;
}

// Callbacks --------------------------------------------------------------------

int EmMaterial::RegisterCallback(EmMaterialCallbackId id, IEmMaterialCallbackFunctor* functor) {
    if ((unsigned int)id > 3) return 0;
    if (!functor) return 0;
    CallbackMap& callbacks = m_callbacks[id];
    CallbackMap::iterator it;
    for (it = callbacks.begin(); it != callbacks.end(); ++it)
        if (functor == it->second) break;
    if (it != callbacks.end()) return 0;
    callbacks.insert(CallbackMap::value_type(functor->vf01(id), functor));
    return 1;
}

void EmMaterial::callMaterialCallback(EmDrawContext* context, EmMaterialCallbackId id) {
    if ((unsigned int)id > 3) return;
    CallbackMap& callbacks = m_callbacks[id];
    for (CallbackMap::iterator it = callbacks.begin(), end = callbacks.end(); it != end; ++it)
        it->second->Call(context, this, id);
}

// Drawing ----------------------------------------------------------------------

void EmMaterial::SavePriority(EmDrawContext* context) {
    m_priority0 = context->m_ge_device_context.m_priority[0];
    m_priority1 = context->m_ge_device_context.m_priority[1];
    m_priority2 = context->m_ge_device_context.m_priority[2];
    m_priority3 = context->m_ge_device_context.m_priority[3];
}

void EmMaterial::LoadPriority(EmDrawContext* context) {
    context->m_ge_device_context.m_priority[0] = m_priority0;
    context->m_ge_device_context.m_priority[1] = m_priority1;
    context->m_ge_device_context.m_priority[2] = m_priority2;
    context->m_ge_device_context.m_priority[3] = m_priority3;
}

void EmMaterial::ApplyMaterial(EmDrawContext* context, unsigned int flags) {
    EmTechniqueContainer::GetInstance()->m_techniques.m_data[m_tech_index]->ApplyTechnique(context);
    m_driver_chain.Apply(context, flags);
}

unsigned int EmMaterial::setPriority(EmDrawContext* context, const EmVector* sphere, const EmMeshGroup* mesh_group,
                                     int mesh, const EmObjectCompiledPair* pair) {
    EmGeDeviceContext* gdc = &context->m_ge_device_context;
    unsigned int result = 4;
    if (gdc->m_priority[2] & ~2u) return 0;

    unsigned int flags = m_context_param.m_flags;
    if (!(flags & FLAG_SUB_SCENE) && !(unsigned char)m_context_param.m_custom_flag) {
        if ((flags & EmContextParameter::FLAG_ALPHA_BLEND) &&
            (context->m_state.m_flags & EmDrawContext::FLAG_BLEND_ONLY_SUB_SCENE))
            gdc->m_priority[1] = gdc->m_system_sub_scene[1];
    } else if (context->m_state.m_flags & EmDrawContext::FLAG_SUB_SCENE_CHANGE) {
        if (flags & EmContextParameter::FLAG_BLUR) {
            gdc->m_priority[1] = gdc->m_system_sub_scene[3];
        } else if (flags & EmContextParameter::FLAG_LOW_REZ) {
            gdc->m_priority[1] = gdc->m_system_sub_scene[4];
        } else if (flags & EmContextParameter::FLAG_LOW_REZ_SMOKE) {
            gdc->m_priority[1] = gdc->m_system_sub_scene[5];
        } else if (flags & (EmContextParameter::FLAG_NO_EDGE | EmContextParameter::FLAG_SHIMMER)) {
            gdc->m_priority[1] = gdc->m_system_sub_scene[2];
        } else {
            unsigned int custom = m_context_param.m_custom_flag;
            for (int i = 0; i < 8; ++i) {
                if ((custom >> i) & 1) {
                    unsigned int sub = gdc->m_system_sub_scene[6 + i];
                    if (sub != (unsigned int)-1) {
                        gdc->m_priority[1] = sub;
                        break;
                    }
                }
            }
        }
    } else if (flags & (EmContextParameter::FLAG_BLUR | FLAG_ANY_LOW_REZ)) {
        return 6;
    }

    int depth_sort = 1;
    flags = m_context_param.m_flags;
    if (flags & EmContextParameter::FLAG_ALPHA_BLEND) {
        if (context->m_state.m_flags & FLAG_BLEND_SORT_ALL) {
            result = 0;
            gdc->m_priority[2] = PASS_BLEND_SORT;
            depth_sort = 0;
        } else {
            switch (m_context_param.m_alpha_blend_type) {
            case 0:
                gdc->m_priority[2] = PASS_BLEND;
                depth_sort = 0;
                break;
            case 1: gdc->m_priority[2] = PASS_BLEND_ADD; break;
            case 2: gdc->m_priority[2] = PASS_BLEND_SUB; break;
            }
        }
    } else if (flags & EmContextParameter::FLAG_ALPHA_TEST) {
        gdc->m_priority[2] = result;
    }

    if (!sphere) {
        gdc->m_priority[3] = 1;
    } else if (depth_sort) {
        // Front to back.
        float z = calcViewDepth(&context->m_shader_context, sphere, mesh_group, mesh, pair);
        float near_clip, far_clip;
        getNearFar(&context->m_shader_context, near_clip, far_clip);
        float d = far_clip - z;
        float rate;
        if (d < near_clip)
            rate = (far_clip - near_clip) / (far_clip - near_clip);
        else
            rate = (far_clip - (d < far_clip ? d : far_clip)) / (far_clip - near_clip);
        gdc->m_priority[3] = (int)(rate * 1048573.0f) + 1;
    } else if (!(context->m_state.m_flags & EmDrawContext::FLAG_BLEND_SORT)) {
        gdc->m_priority[3] = 1;
    } else if (!(m_context_param.m_flags & EmContextParameter::FLAG_ALPHA_SORT_MASK)) {
        // Back to front.
        float z = calcViewDepth(&context->m_shader_context, sphere, mesh_group, mesh, pair);
        float near_clip, far_clip;
        getNearFar(&context->m_shader_context, near_clip, far_clip);
        float d = z < near_clip ? near_clip : (far_clip < z ? far_clip : z);
        float rate = (far_clip - d) / (far_clip - near_clip);
        gdc->m_priority[3] = (int)(rate * 1048573.0f) + 1;
    }
    gdc->ApplyPriority();
    return result;
}

unsigned int EmMaterial::BeginContext(EmDrawContext* context, const EmVector* sphere, const EmMeshGroup* mesh_group,
                                      int mesh, const EmObjectCompiledPair* pair) {
    if (m_context_param.m_flags & EmContextParameter::FLAG_HIDDEN) return 2;

    EmGeDeviceContext* gdc = &context->m_ge_device_context;
    SavePriority(context);
    unsigned int result;
    if (mesh_group && pair)
        result = setPriority(context, sphere, mesh_group, mesh, pair);
    else
        result = setPriority(context, sphere, nullptr, -1, nullptr);
    callMaterialCallback(context, (EmMaterialCallbackId)0);
    if (result & 2) {
        LoadPriority(context);
        return result;
    }

    m_keep_blend = (result >> 2) & 1;
    if (m_context_param.m_flags & EmContextParameter::FLAG_ALPHA_TEST) {
        if (context->m_state.m_flags & EmDrawContext::FLAG_ACAA_MODE)
            pushCommand(gdc->m_device, CMD_SET_ALPHA_TO_COVERAGE, 1);
        m_saved_alpha_test_enable = gdc->m_alpha_test_enable;
        m_saved_alpha_test_func = gdc->m_alpha_test_func;
        m_saved_alpha_test_ref = gdc->m_alpha_test_ref;
        gdc->SetAlphaTestState(1);
        gdc->SetAlphaTestFunc((EmCmpType)7, m_context_param.m_alpha_test_value);
    } else {
        gdc->ApplyAlphaTestState();
        gdc->ApplyAlphaTestFunc();
    }

    if (m_keep_blend == 0) {
        unsigned int flags = m_context_param.m_flags;
        if (flags & EmContextParameter::FLAG_ALPHA_BLEND) {
            if (!(flags & FLAG_ANY_LOW_REZ)) {
                switch (m_context_param.m_alpha_blend_type) {
                case 0: setBlendPair(gdc, BLEND_ALPHA); break;
                case 1: setBlendPair(gdc, BLEND_ADD); break;
                case 2: setBlendPair(gdc, BLEND_SUB); break;
                }
            } else {
                switch (m_context_param.m_alpha_blend_type) {
                case 0: setBlendPair(gdc, BLEND_ALPHA_LOW_REZ); break;
                case 1: setBlendPair(gdc, BLEND_ADD_LOW_REZ); break;
                case 2: setBlendPair(gdc, BLEND_SUB); break;
                }
            }
        } else {
            gdc->ApplyBlendState(0);
        }
    }

    if (context->m_state.m_flags & EmDrawContext::FLAG_STENCIL_OBJECT_MODE) {
        pushCommand(gdc->m_device, CMD_STENCIL_TEST, (long long)gdc->m_stencil_enable);
        gdc->ApplyStencilTestFunc();
        gdc->ApplyStencilOperation();
    }

    unsigned int flags = m_context_param.m_flags;
    if (flags & EmContextParameter::FLAG_BACK_FACE) {
        m_saved_cull_mode = gdc->m_cull_mode;
        result = (flags & EmContextParameter::FLAG_TWO_SIDED) ? result | 1 : result;
        if (!(result & 1)) gdc->SetCullMode((EmCullMode)0);
    } else {
        pushCommand(gdc->m_device, CMD_SET_CULL_MODE, gdc->m_cull_mode);
    }

    if (m_context_param.m_flags & EmContextParameter::FLAG_SHIMMER) {
        m_saved_color_mask_mrt1 = gdc->m_color_mask[1];
        setColorBufferMaskMrt(gdc, 8, 1);
    }

    flags = m_context_param.m_flags;
    if (flags & FLAG_Z_MASK) {
        m_saved_zbuffer_enable = gdc->m_zbuffer_enable;
        m_saved_zwrite_enable = gdc->m_zwrite_enable;
        gdc->SetZBufferState(!(flags & EmContextParameter::FLAG_Z_TEST_MASK),
                             !(flags & EmContextParameter::FLAG_Z_WRITE_MASK));
    } else {
        gdc->ApplyZBufferState();
        applyColorBufferMaskMrt(gdc, 1);
    }

    context->m_state.m_material_animation_channel = m_context_param.m_animation_channel;
    if ((m_context_param.m_flags & EmContextParameter::FLAG_GLARE) && context->m_shader_context.m_mrt_glare_enable)
        context->m_shader_context.ApplyMrtGlare(1);

    flags = m_context_param.m_flags;
    m_saved_mrt_depth_enable = context->m_shader_context.m_mrt_depth_enable;
    int low_depth = (flags & FLAG_ANY_LOW_REZ) ? m_context_param.m_alpha_blend_type != 0 : m_saved_mrt_depth_enable;
    if (low_depth && (flags & EmContextParameter::FLAG_Z_WRITE_MASK)) {
        m_saved_color_mask_mrt1 = gdc->m_color_mask[1];
        setColorBufferMaskMrt(gdc, 7, 1);
    }
    if (context->m_shader_context.m_mrt_depth_enable) context->m_shader_context.ApplyMrtDepth(1);

    EmMatrix world = EmMathConst::mIdentity;
    if (m_context_param.m_flags & EmContextParameter::FLAG_BILLBOARD) {
        EmShaderContext& sc = context->m_shader_context;
        world = sc.m_world;
        unsigned char type = m_context_param.m_billboard_type;
        const EmMatrix& identity = EmMathConst::mIdentity;

        // Keep the scale and position of the world matrix, take the rotation from the view.
        EmMatrix scale;
        scale.r[3] = identity.r[3];
        scale.m[3][0] = world.m[3][0];
        scale.m[3][1] = world.m[3][1];
        scale.m[3][2] = world.m[3][2];
        scale.r[0] = _mm_mul_ps(identity.r[0], _mm_set1_ps(rowLength(world, 0)));
        scale.r[1] = _mm_mul_ps(identity.r[1], _mm_set1_ps(rowLength(world, 1)));
        scale.r[2] = _mm_mul_ps(identity.r[2], _mm_set1_ps(rowLength(world, 2)));
        EmMatrix view = sc.m_view;
        EmMatrix rotation;
        if (type == 0) {
            // Face the camera.
            TransposeRotation(&view, &view);
            view.m[3][0] = 0.0f;
            view.m[3][1] = 0.0f;
            view.m[3][2] = 0.0f;
            rotation = view;
        } else if (type == 1) {
            // Turn about Y only.
            float angle = 1.5707964f;
            if (view.m[0][0] > 0.0f)
                angle = -atanf(view.m[2][0] / view.m[0][0]);
            else if (view.m[0][0] < 0.0f)
                angle = 3.1415927f - atanf(view.m[2][0] / view.m[0][0]);
            else if (view.m[2][0] > 0.0f)
                angle = 4.712389f;
            float c = cosf(angle);
            float s = sinf(angle);
            rotation.r[0] = identity.r[0];
            rotation.r[2] = identity.r[2];
            rotation.m[2][2] = c;
            rotation.m[0][2] = -s;
            rotation.m[0][0] = c;
            rotation.m[2][0] = s;
            rotation.r[1] = identity.r[1];
            rotation.r[3] = identity.r[3];
        } else {
            goto done;
        }
        {
            EmMatrix m = *MultiplyMatrix(&rotation, &scale);
            sc.m_matrix_dirty |= 3;
            sc.m_world = m;
        }
    }
done:
    callMaterialCallback(context, (EmMaterialCallbackId)1);
    if (m_context_param.m_flags & EmContextParameter::FLAG_BILLBOARD)
        context->m_shader_context.m_matrix_stack.push_back(world);
    return result;
}

void EmMaterial::EndContext(EmDrawContext* context) {
    EmGeDeviceContext* gdc = &context->m_ge_device_context;
    EmMatrix world = EmMathConst::mIdentity;
    if (m_context_param.m_flags & EmContextParameter::FLAG_BILLBOARD) context->m_shader_context.PopMatrix(world);
    callMaterialCallback(context, (EmMaterialCallbackId)2);

    if (m_context_param.m_flags & EmContextParameter::FLAG_ALPHA_TEST) {
        if (context->m_state.m_flags & EmDrawContext::FLAG_ACAA_MODE)
            pushCommand(gdc->m_device, CMD_SET_ALPHA_TO_COVERAGE, 0);
        gdc->SetAlphaTestState(m_saved_alpha_test_enable);
        gdc->SetAlphaTestFunc((EmCmpType)m_saved_alpha_test_func, m_saved_alpha_test_ref);
    }
    if (m_keep_blend == 0 && (m_context_param.m_flags & EmContextParameter::FLAG_ALPHA_BLEND)) {
        setBlendState(gdc, 0, BLEND_DEFAULT);
        setBlendState(gdc, 1, BLEND_DEFAULT);
    }
    if (m_context_param.m_flags & EmContextParameter::FLAG_BACK_FACE) setCullMode(gdc, m_saved_cull_mode);
    if (m_context_param.m_flags & EmContextParameter::FLAG_SHIMMER)
        setColorBufferMaskMrt(gdc, m_saved_color_mask_mrt1, 1);
    if (m_context_param.m_flags & FLAG_Z_MASK) gdc->SetZBufferState(m_saved_zbuffer_enable, m_saved_zwrite_enable);
    if ((m_context_param.m_flags & EmContextParameter::FLAG_GLARE) && context->m_shader_context.m_mrt_glare_enable)
        clearPsBool(context->m_shader_context.m_device, PSB_MRT_GLARE);

    unsigned int flags = m_context_param.m_flags;
    int low_depth = (flags & FLAG_ANY_LOW_REZ) ? m_context_param.m_alpha_blend_type != 0 : m_saved_mrt_depth_enable;
    if (low_depth && (flags & EmContextParameter::FLAG_Z_WRITE_MASK))
        setColorBufferMaskMrt(gdc, m_saved_color_mask_mrt1, 1);
    if (context->m_shader_context.m_mrt_depth_enable) clearPsBool(context->m_shader_context.m_device, PSB_MRT_DEPTH);

    if (m_context_param.m_flags & EmContextParameter::FLAG_BILLBOARD) {
        context->m_shader_context.m_matrix_dirty |= 3;
        context->m_shader_context.m_world = world;
    }
    callMaterialCallback(context, (EmMaterialCallbackId)3);
    LoadPriority(context);
}

// Accessors --------------------------------------------------------------------

const char* EmMaterial::GetMaterialName() const { return m_name; }

void EmMaterial::SetMaterialName(const char* name) {
    strncpy(m_name, name, sizeof(m_name));
    m_name[sizeof(m_name) - 1] = '\0';
}

const char* EmMaterial::GetTechName() const { return m_tech_name; }

void EmMaterial::GetDriverFlag(EmShaderDriverFlagSet& flags) const { flags = m_driver_flag; }

const EmMaterialTechConfigInfo& EmMaterial::GetTechConfigInfo() const { return m_tech_config; }

int EmMaterial::GetTechIndex() const { return m_tech_index; }

void EmMaterial::SetFvfFlag(unsigned int flag) { m_fvf_flag = flag; }

unsigned int EmMaterial::GetFvfFlag() const { return m_fvf_flag; }

}  // namespace Eva
}  // namespace XG
