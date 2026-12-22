#include "Eva/EmSprite.h"
#include "Eva/EmSpriteWork.h"
#include "Eva/EmTexture.h"
#include "Eva/EmMaterial.h"

namespace XG {
namespace Eva {

// GE command ids (see GE/Device.cpp).
enum {
    CMD_ALPHA_FUNC = 0x14,
    CMD_BLEND_STATE = 0x1c,
    CMD_TEXTURE = 0x38,
    CMD_RAW_TEXTURE = 0x4a,
};

static const GE::ShaderStage STAGE_PIXEL = static_cast<GE::ShaderStage>(4);

static inline unsigned long long stageArg(GE::ShaderStage stage) {
    GE::CommandArg arg;
    arg.stage = stage;
    return arg.u64;
}

// GE::DeviceBase::SetTexture, SetRawTexture, SetBlendState and SetAlphaFunc as
// LTCG inlined them.
static __forceinline void deviceSetTexture(GE::DeviceBase& device, unsigned int slot, GE::Texture2D* texture) {
    unsigned long long* cmd = device.m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_TEXTURE << 16) | 4;
    cmd[1] = stageArg(STAGE_PIXEL);
    cmd[2] = slot;
    cmd[3] = reinterpret_cast<unsigned long long>(texture);
}

static __forceinline void deviceSetRawTexture(GE::DeviceBase& device, unsigned int slot, const void* texture) {
    unsigned long long* cmd = device.m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_RAW_TEXTURE << 16) | 4;
    cmd[1] = stageArg(STAGE_PIXEL);
    cmd[2] = slot;
    cmd[3] = reinterpret_cast<unsigned long long>(texture);
}

static __forceinline void gdcSetBlendState(EmGeDeviceContext& gdc, unsigned int index, GE::Blend blend) {
    unsigned long long* cmd = gdc.m_device.m_command_list->Allocate(3, 8);
    cmd[0] = (CMD_BLEND_STATE << 16) | 3;
    cmd[1] = index;
    cmd[2] = blend.value;
    gdc.m_blend[index] = blend;
}

static __forceinline void gdcApplyAlphaTestFunc(EmGeDeviceContext& gdc) {
    unsigned int func = gdc.m_alpha_test_func;
    unsigned int ref = gdc.m_alpha_test_ref;
    unsigned long long* cmd = gdc.m_device.m_command_list->Allocate(3, 8);
    cmd[0] = (CMD_ALPHA_FUNC << 16) | 3;
    cmd[1] = func;
    cmd[2] = ref;
}

static __forceinline void setSpriteTexture(const EmTexture* texture, EmDrawContext* context) {
    GE::DeviceBase& device = context->m_ge_device_context.m_device;
    if (texture) {
        GE::Texture2D* tex = texture->m_texture;
        if (tex) {
            tex->AddRef();
            deviceSetTexture(device, 0, tex);
        }
    } else {
        deviceSetRawTexture(device, 0, 0);
    }
}

static const unsigned int kBlendNormal = 0x2250225;
static const unsigned int kBlendPreset0 = 0x1220122;
static const unsigned int kBlendPreset1 = 0x6250625;
static const unsigned int kBlendPreset2 = 0x2250225;
static const unsigned int kBlendPreset3 = 0x2650265;

EmSpriteContext::EmSpriteContext() { SetDefaultValue(); }

EmSpriteContext::~EmSpriteContext() {
    if (m_sampler_id != 0xffffffff) {
        EmSamplerMemoryPool* pool = EmSamplerMemoryPool::m_pInstance;
        if (pool && m_sampler_id != 0xffffffff) {
            pool->Remove(m_sampler_id);
            m_sampler_id = 0xffffffff;
        }
    }
}

void EmSpriteContext::SetDefaultValue() {
    m_texture = 0;
    m_blend.value = kBlendNormal;
    m_technique = 0;
    m_address_u = 1;
    m_address_v = 1;
    m_filter_min = 2;
    m_filter_mag = 2;
    m_filter_mip = 0;
    m_unk23 = 1;
    m_alpha_test = 0xffffffff;
    m_blend_presets[0].value = kBlendPreset0;
    m_blend_presets[1].value = kBlendPreset1;
    m_blend_presets[2].value = kBlendPreset2;
    m_blend_presets[3].value = kBlendPreset3;
    m_matrix_enable = 1;
    m_matrix = EmMathConst::mIdentity;
    m_sampler_id = 0xffffffff;
}

void EmSpriteContext::SetInvalidValue() {
    m_texture = 0;
    m_blend.value = 0xffffffff;
    m_state = 0xffffffff;
    m_filter = 0xffffffff;
    m_alpha_test = 0xfffffffe;
    m_matrix_enable = 0;
    m_matrix = EmMathConst::mIdentity;
}

int EmSpriteContext::IsEqual(const EmSpriteContext* other) const {
    if (m_texture == other->m_texture && m_state == other->m_state && m_blend.value == other->m_blend.value &&
        m_filter == other->m_filter && m_alpha_test == other->m_alpha_test &&
        IsEqualMatrix(&m_matrix, &other->m_matrix))
        return 1;
    return 0;
}

void EmSpriteContext::SetTexture(EmTexture* texture) { m_texture = texture; }
const EmTexture* EmSpriteContext::GetTexture() const { return m_texture; }

void EmSpriteContext::SetBlend(EMS_BLEND blend) {
    if (static_cast<unsigned int>(blend) <= 3) m_blend = m_blend_presets[blend];
}
GE::Blend EmSpriteContext::GetBlend() const { return m_blend; }

void EmSpriteContext::SetTechnique(unsigned int technique) { m_technique = static_cast<unsigned short>(technique); }
unsigned int EmSpriteContext::GetTechnique() const { return m_technique; }

void EmSpriteContext::SetFilter(EMS_FILTER filter) {
    m_filter_min = (filter & 2) ? 1 : 2;
    m_filter_mag = (filter & 1) ? 1 : 2;
    m_filter_mip = 0;
}

void EmSpriteContext::SetFilter(EmTextureFilter min, EmTextureFilter mag, EmTextureFilter mip) {
    int changed = (m_filter_min != static_cast<unsigned char>(min) || m_filter_mag != static_cast<unsigned char>(mag) ||
                   m_filter_mip != static_cast<unsigned char>(mip)) ? 1 : 0;
    m_filter_min = static_cast<unsigned char>(min);
    m_filter_mag = static_cast<unsigned char>(mag);
    m_filter_mip = static_cast<unsigned char>(mip);
    if (changed) createSampler();
}

EmTextureFilter EmSpriteContext::GetFilterMin() const { return static_cast<EmTextureFilter>(m_filter_min); }
EmTextureFilter EmSpriteContext::GetFilterMag() const { return static_cast<EmTextureFilter>(m_filter_mag); }
EmTextureFilter EmSpriteContext::GetFilterMip() const { return static_cast<EmTextureFilter>(m_filter_mip); }

void EmSpriteContext::SetAddress(EMS_CLAMP clamp) {
    unsigned char c = static_cast<unsigned char>(clamp);
    m_address_u = (c & 2) | 1;
    m_address_v = ((c & 1) << 1) | 1;
}

void EmSpriteContext::SetAddress(EmTextureAddress u, EmTextureAddress v) {
    int changed = (m_address_u != static_cast<unsigned char>(u) || m_address_v != static_cast<unsigned char>(v)) ? 1 : 0;
    m_address_u = static_cast<unsigned char>(u);
    m_address_v = static_cast<unsigned char>(v);
    if (changed) createSampler();
}

EmTextureAddress EmSpriteContext::GetAddressU() const { return static_cast<EmTextureAddress>(m_address_u); }
EmTextureAddress EmSpriteContext::GetAddressV() const { return static_cast<EmTextureAddress>(m_address_v); }

void EmSpriteContext::SetAlphaTest(int enable, int value) {
    if (enable && static_cast<unsigned int>(value) <= 0xff) m_alpha_test = value;
    else m_alpha_test = 0xffffffff;
}

int EmSpriteContext::IsAlphaTestEnable() const { return m_alpha_test <= 0xff; }
EmCmpType EmSpriteContext::GetAlphaTestFunc() const {
    return static_cast<EmCmpType>(m_alpha_test <= 0xff ? 5 : 8);
}
int EmSpriteContext::GetAlphaTestValue() const { return m_alpha_test <= 0xff ? m_alpha_test : 0; }

void EmSpriteContext::SetMatrix(const EmMatrix& matrix) {
    m_matrix_enable = 1;
    m_matrix = matrix;
}

void EmSpriteContext::Apply(EmDrawContext* context) const {
    EmGeDeviceContext& gdc = context->m_ge_device_context;
    unsigned int unused;
    setSpriteTexture(m_texture, context);
    if (m_texture) applySampler(context, unused);
    gdcSetBlendState(gdc, 0, m_blend);
    EmTechniqueContainer::GetInstance()->m_techniques.m_data[m_technique]->ApplyTechnique(context);
    gdc.SetAlphaTestState(IsAlphaTestEnable());
    gdc.SetAlphaTestFunc(GetAlphaTestFunc(), GetAlphaTestValue());
    gdc.ApplyAlphaTestState();
    gdcApplyAlphaTestFunc(gdc);
    EmMatrix matrix;
    TransposeMatrix(&matrix, &m_matrix);
    gdc.m_device.SetVertexShaderConstantFloat(0, matrix.m[0], 4);
}

void EmSpriteContext::Apply(EmDrawContext* context, const EmSpriteContext* prev) const {
    EmGeDeviceContext& gdc = context->m_ge_device_context;
    unsigned int unused;
    if (m_texture != prev->m_texture) setSpriteTexture(m_texture, context);
    if (m_texture && (m_address != prev->m_address || m_filter != prev->m_filter)) applySampler(context, unused);
    if (m_blend.value != prev->m_blend.value) gdcSetBlendState(gdc, 0, m_blend);
    if (m_technique != prev->m_technique)
        EmTechniqueContainer::GetInstance()->m_techniques.m_data[m_technique]->ApplyTechnique(context);
    if (m_alpha_test != prev->m_alpha_test) {
        gdc.SetAlphaTestState(IsAlphaTestEnable());
        gdc.SetAlphaTestFunc(GetAlphaTestFunc(), GetAlphaTestValue());
        gdc.ApplyAlphaTestState();
        gdcApplyAlphaTestFunc(gdc);
    }
    if (!IsEqualMatrix(&m_matrix, &prev->m_matrix)) {
        EmMatrix matrix;
        TransposeMatrix(&matrix, &m_matrix);
        gdc.m_device.SetVertexShaderConstantFloat(0, matrix.m[0], 4);
    }
}

void EmSpriteContext::Begin(EmDrawContext* context) { GetSpriteWork()->Begin(context); }
void EmSpriteContext::End(EmDrawContext* context) { GetSpriteWork()->End(context); }
void EmSpriteContext::DebugBegin(EmDrawContext* context) { GetSpriteWork()->DebugBegin(context); }
void EmSpriteContext::DebugEnd(EmDrawContext* context) { GetSpriteWork()->DebugEnd(context); }

// The original has no /GS cookie in these two (LTCG saw the callees do not
// index the local struct); safebuffers stands in for that.
__declspec(safebuffers) void EmSpriteContext::applySampler(EmDrawContext* context, const unsigned int&) const {
    EmSamplerMemoryPool* pool = EmSamplerMemoryPool::m_pInstance;
    if (!pool) return;
    if (m_sampler_id != 0xffffffff) {
        pool->SetSampler(context, STAGE_PIXEL, 0, m_sampler_id);
        return;
    }
    EmSpriteSamplerKey key;
    key.address_u = m_address_u;
    key.address_v = m_address_v;
    key.filter_min = m_filter_min;
    key.filter_mag = m_filter_mag;
    key.filter_mip = m_filter_mip;
    EmSpriteWork* work = GetSpriteWork();
    if (!work->m_sampler_enable || !EmSamplerMemoryPool::m_pInstance) return;
    EmSpriteSamplerHandle handle;
    handle.Find(key);
    if (handle.IsValid())
        EmSamplerMemoryPool::m_pInstance->SetSampler(context, STAGE_PIXEL, 0, work->m_samplers.m_ids[handle.index]);
}

__declspec(safebuffers) void EmSpriteContext::createSampler() {
    EmSamplerMemoryPool* pool = EmSamplerMemoryPool::m_pInstance;
    if (!pool) return;
    if (m_sampler_id != 0xffffffff) {
        pool->Remove(m_sampler_id);
        m_sampler_id = 0xffffffff;
    }
    GE::SamplerCreationDesc desc;
    desc.address_u = m_address_u;
    desc.address_v = m_address_v;
    desc.filter_min = m_filter_min;
    desc.filter_mag = m_filter_mag;
    desc.filter_mip = m_filter_mip;
    desc.unk0c = 0;
    desc.address_w = 1;
    desc.mip_lod_bias = 0.0f;
    desc.max_anisotropy = 1;
    desc.comparison = 1;
    desc.border_color = 0xffffffff;
    desc.min_lod = -3.402823466e+38f;
    desc.max_lod = 3.402823466e+38f;
    m_sampler_id = pool->CreateAddSampler(desc);
}

}  // namespace Eva
}  // namespace XG
