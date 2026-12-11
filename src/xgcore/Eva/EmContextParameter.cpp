#include <windows.h>
#include <stddef.h>
#include <string.h>
#include "Eva/EmMaterial.h"

namespace XG {
namespace Eva {

EmContextParameter::EmContextParameter() {
    m_flags = 0;
    m_alpha_test_value = 0;
    m_alpha_blend_type = 0;
    m_billboard_type = 0;
    m_unk07 = 0;
    m_texture_filter_mask = 0;
    m_mip_map_lod_mask = 0;
    m_animation_channel = 0;
    m_custom_flag = 0;
    m_revision = 0;
}

EmContextParameter::EmContextParameter(const EmContextParameter& other) {
    memcpy(this, &other, offsetof(EmContextParameter, m_revision));
    m_revision = 1;
}

EmContextParameter& EmContextParameter::operator=(const EmContextParameter& other) {
    if (this != &other) {
        memcpy(this, &other, offsetof(EmContextParameter, m_revision));
        m_revision++;
    }
    return *this;
}

#define FLAG_ACCESSORS(IS, SET, BIT) \
    unsigned int EmContextParameter::IS() const { return m_flags & BIT; } \
    void EmContextParameter::SET(int enable) { \
        if (enable) m_flags |= BIT; \
        else m_flags &= ~BIT; \
    }

FLAG_ACCESSORS(IsBackFace, SetBackFaceEnable, FLAG_BACK_FACE)
FLAG_ACCESSORS(IsTwoSidedRender, SetTwoSidedRenderEnable, FLAG_TWO_SIDED)
FLAG_ACCESSORS(IsAlphaTest, SetAlphaTestEnable, FLAG_ALPHA_TEST)
FLAG_ACCESSORS(IsAlphaBlend, SetAlphaBlendEnable, FLAG_ALPHA_BLEND)
FLAG_ACCESSORS(IsZTestMask, SetZTestMaskEnable, FLAG_Z_TEST_MASK)
FLAG_ACCESSORS(IsZWriteMask, SetZWriteMaskEnable, FLAG_Z_WRITE_MASK)
FLAG_ACCESSORS(IsGlare, SetGlareEnable, FLAG_GLARE)
FLAG_ACCESSORS(IsNoEdge, SetNoEdgeEnable, FLAG_NO_EDGE)
FLAG_ACCESSORS(IsShimmer, SetShimmerEnable, FLAG_SHIMMER)
FLAG_ACCESSORS(IsBlur, SetBlurEnable, FLAG_BLUR)
FLAG_ACCESSORS(IsLowRez, SetLowRezEnable, FLAG_LOW_REZ)
FLAG_ACCESSORS(IsLowRezSmoke, SetLowRezSmokeEnable, FLAG_LOW_REZ_SMOKE)
FLAG_ACCESSORS(IsAlphaSortMask, SetAlphaSortMaskEnable, FLAG_ALPHA_SORT_MASK)
FLAG_ACCESSORS(IsBillboard, SetBillboardEnable, FLAG_BILLBOARD)

int EmContextParameter::IsHidden() const { return m_flags & FLAG_HIDDEN; }

void EmContextParameter::SetHidden(int hidden) {
    if (hidden) m_flags |= FLAG_HIDDEN;
    else m_flags &= ~FLAG_HIDDEN;
}

unsigned int EmContextParameter::IsZMask() const { return m_flags & (FLAG_Z_TEST_MASK | FLAG_Z_WRITE_MASK); }
unsigned int EmContextParameter::IsAnyLowRez() const { return m_flags & (FLAG_LOW_REZ | FLAG_LOW_REZ_SMOKE); }

unsigned int EmContextParameter::IsSubSceneChagne() const {
    if ((m_flags & (FLAG_NO_EDGE | FLAG_SHIMMER | FLAG_BLUR | FLAG_LOW_REZ | FLAG_LOW_REZ_SMOKE)) ||
        static_cast<unsigned char>(m_custom_flag))
        return 1;
    return 0;
}

unsigned char EmContextParameter::GetAlphaTestValue() const { return m_alpha_test_value; }
void EmContextParameter::SetAlphaTestValue(unsigned char value) { m_alpha_test_value = value; }
unsigned char EmContextParameter::GetAlphaBlendType() const { return m_alpha_blend_type; }
void EmContextParameter::SetAlphaBlendType(unsigned char type) { m_alpha_blend_type = type; }
unsigned char EmContextParameter::GetBillboardType() const { return m_billboard_type; }
void EmContextParameter::SetBillboardType(unsigned char type) { m_billboard_type = type; }

unsigned int EmContextParameter::IsTextureFilterEnalble() const { return m_texture_filter_mask; }

unsigned int EmContextParameter::IsTextureFilter(unsigned int sampler) const {
    return m_texture_filter_mask & (1 << sampler);
}

void EmContextParameter::SetTextureFilterEnable(unsigned int sampler, int enable) {
    unsigned short old = m_texture_filter_mask;
    unsigned short mask = old;
    if (enable) mask |= 1 << sampler;
    else mask &= ~(1 << sampler);
    m_texture_filter_mask = mask;
    if (old != mask) m_revision++;
}

unsigned int EmContextParameter::GetTextureFilter(unsigned int sampler) const { return m_texture_filter[sampler]; }

void EmContextParameter::SetTextureFilter(unsigned int sampler, unsigned int filter) {
    unsigned char old = m_texture_filter[sampler];
    m_texture_filter[sampler] = static_cast<unsigned char>(filter);
    if (old != static_cast<unsigned char>(filter)) m_revision++;
}

unsigned int EmContextParameter::GetAnisotropy(unsigned int sampler) const { return 1 << m_texture_filter[sampler]; }

unsigned int EmContextParameter::IsMipMapLod(unsigned int sampler) const {
    return (1 << sampler) & m_mip_map_lod_mask;
}

void EmContextParameter::SetMipMapLodEnable(unsigned int sampler, int enable) {
    unsigned int old = m_mip_map_lod_mask;
    unsigned int mask;
    if (enable) mask = (1 << sampler) | old;
    else mask = ~(1 << sampler) & old;
    m_mip_map_lod_mask = mask;
    if (old != mask) m_revision++;
}

float EmContextParameter::GetMipMapLod(unsigned int sampler) const { return m_mip_map_lod[sampler]; }

void EmContextParameter::SetMipMapLod(unsigned int sampler, float lod) {
    float old = m_mip_map_lod[sampler];
    m_mip_map_lod[sampler] = lod;
    if (old != lod) m_revision++;
}

unsigned int EmContextParameter::IsAnimationChannel(unsigned int channel) const {
    return (1 << channel) & m_animation_channel;
}

void EmContextParameter::SetAnimationChannelEnable(unsigned int channel, int enable) {
    if (enable) m_animation_channel |= 1 << channel;
    else m_animation_channel &= ~(1 << channel);
}

int EmContextParameter::IsCustomFlag(unsigned int bit) const { return (1 << bit) & m_custom_flag; }
void EmContextParameter::SetCustomFlag(unsigned int flags) { m_custom_flag = flags; }

void EmContextParameter::SetCustomFlagEnable(unsigned int bit, int enable) {
    if (enable) m_custom_flag |= 1 << bit;
    else m_custom_flag &= ~(1 << bit);
}

unsigned int EmContextParameter::GetSamplerEditRevision() const { return m_revision; }

unsigned int EmContextParameter::GetEnableNum() {
    unsigned int count = 0;
    for (unsigned int i = 0; i < 4; ++i)
        if (IsTextureFilter(i)) ++count;
    for (unsigned int i = 0; i < 4; ++i)
        if (IsMipMapLod(i)) ++count;
    if (IsBackFace()) ++count;
    if (IsTwoSidedRender()) ++count;
    if (IsAlphaTest()) ++count;
    if (IsAlphaBlend()) ++count;
    if (IsAlphaBlend()) ++count;  // AlphaBlendType
    if (IsZTestMask()) ++count;
    if (IsZWriteMask()) ++count;
    if (IsGlare()) ++count;
    if (IsNoEdge()) ++count;
    if (IsShimmer()) ++count;
    if (IsBlur()) ++count;
    if (IsLowRez()) ++count;
    if (IsLowRezSmoke()) ++count;
    if (IsAlphaSortMask()) ++count;
    for (unsigned int i = 0; i < 8; ++i) {
        if (IsCustomFlag(i)) {
            ++count;
            break;
        }
    }
    for (unsigned int i = 0; i < 20; ++i) {
        if (IsAnimationChannel(i)) {
            ++count;
            break;
        }
    }
    if (IsBillboard()) ++count;
    if (IsBillboard()) ++count;  // BillboardType
    return count;
}

// Record names, 32 bytes each (dat_18010ffa0).
extern const char g_context_parameter_names[26][32];

enum ContextParameterName {
    NAME_BACK_FACE,
    NAME_TWO_SIDED_RENDER,
    NAME_ALPHA_TEST,
    NAME_ALPHA_BLEND,
    NAME_ALPHA_BLEND_TYPE,
    NAME_Z_TEST_MASK,
    NAME_Z_WRITE_MASK,
    NAME_GLARE,
    NAME_NO_EDGE,
    NAME_SHIMMER,
    NAME_BLUR,
    NAME_LOW_REZ,
    NAME_LOW_REZ_SMOKE,
    NAME_ALPHA_SORT_MASK,
    NAME_TEXTURE_FILTER0,
    NAME_MIP_MAP_LOD0 = NAME_TEXTURE_FILTER0 + 4,
    NAME_ANIMATION_CHANNEL = NAME_MIP_MAP_LOD0 + 4,
    NAME_BILLBOARD,
    NAME_BILLBOARD_TYPE,
    NAME_CUSTOM_FLAG,
};

static __forceinline unsigned short SwapBytes(unsigned short value) {
    return static_cast<unsigned short>((value >> 8) | (value << 8));
}

static __forceinline unsigned int SwapBytes(unsigned int value) {
    return (value >> 24) | ((value >> 8) & 0xff00) | ((value << 8) & 0xff0000) | (value << 24);
}

static __forceinline void WriteName(void* file, int name) {
    DWORD written;
    WriteFile(file, g_context_parameter_names[name], 32, &written, nullptr);
}

static __forceinline void WriteU16(void* file, unsigned short value, int swap) {
    if (swap) value = SwapBytes(value);
    DWORD written;
    WriteFile(file, &value, sizeof(value), &written, nullptr);
}

static __forceinline void WriteU32(void* file, unsigned int value, int swap) {
    if (swap) value = SwapBytes(value);
    DWORD written;
    WriteFile(file, &value, sizeof(value), &written, nullptr);
}

static __forceinline void WriteF32(void* file, float value, int swap) {
    if (swap) *reinterpret_cast<unsigned int*>(&value) = SwapBytes(*reinterpret_cast<unsigned int*>(&value));
    DWORD written;
    WriteFile(file, &value, sizeof(value), &written, nullptr);
}

// Record header: name, type (1: integer, 0: float) and count (always 1).
static __forceinline void WriteHeader(void* file, int name, unsigned short type, int swap) {
    WriteName(file, name);
    WriteU16(file, type, swap);
    WriteU16(file, 1, swap);
}

int EmContextParameter::Save(void* file, int swap) {
    int count = 0;
    for (int name = NAME_TEXTURE_FILTER0; name < NAME_TEXTURE_FILTER0 + 4; ++name) {
        if (IsTextureFilter(name - NAME_TEXTURE_FILTER0)) {
            WriteHeader(file, name, 1, swap);
            WriteU32(file, m_texture_filter[name - NAME_TEXTURE_FILTER0], swap);
            ++count;
        }
    }
    for (int name = NAME_MIP_MAP_LOD0; name < NAME_MIP_MAP_LOD0 + 4; ++name) {
        if (IsMipMapLod(name - NAME_MIP_MAP_LOD0)) {
            WriteHeader(file, name, 0, swap);
            WriteF32(file, m_mip_map_lod[name - NAME_MIP_MAP_LOD0], swap);
            ++count;
        }
    }
    if (IsAlphaTest()) {
        WriteHeader(file, NAME_ALPHA_TEST, 1, swap);
        WriteU32(file, m_alpha_test_value, swap);
        ++count;
    }
    if (IsAlphaBlend()) {
        WriteHeader(file, NAME_ALPHA_BLEND, 1, swap);
        WriteU32(file, 1, swap);
        ++count;
        if (IsAlphaBlend()) {
            WriteHeader(file, NAME_ALPHA_BLEND_TYPE, 1, swap);
            WriteU32(file, m_alpha_blend_type, swap);
            ++count;
        }
    }
    if (IsBackFace()) {
        WriteHeader(file, NAME_BACK_FACE, 1, swap);
        WriteU32(file, 1, swap);
        ++count;
    }
    if (IsTwoSidedRender()) {
        WriteHeader(file, NAME_TWO_SIDED_RENDER, 1, swap);
        WriteU32(file, 1, swap);
        ++count;
    }
    if (IsZTestMask()) {
        WriteHeader(file, NAME_Z_TEST_MASK, 1, swap);
        WriteU32(file, 1, swap);
        ++count;
    }
    if (IsZWriteMask()) {
        WriteHeader(file, NAME_Z_WRITE_MASK, 1, swap);
        WriteU32(file, 1, swap);
        ++count;
    }
    if (IsGlare()) {
        WriteHeader(file, NAME_GLARE, 1, swap);
        WriteU32(file, 1, swap);
        ++count;
    }
    if (IsNoEdge()) {
        WriteHeader(file, NAME_NO_EDGE, 1, swap);
        WriteU32(file, 1, swap);
        ++count;
    }
    if (IsShimmer()) {
        WriteHeader(file, NAME_SHIMMER, 1, swap);
        WriteU32(file, 1, swap);
        ++count;
    }
    if (IsBlur()) {
        WriteHeader(file, NAME_BLUR, 1, swap);
        WriteU32(file, 1, swap);
        ++count;
    }
    if (IsLowRez()) {
        WriteHeader(file, NAME_LOW_REZ, 1, swap);
        WriteU32(file, 1, swap);
        ++count;
    }
    if (IsLowRezSmoke()) {
        WriteHeader(file, NAME_LOW_REZ_SMOKE, 1, swap);
        WriteU32(file, 1, swap);
        ++count;
    }
    if (IsAlphaSortMask()) {
        WriteHeader(file, NAME_ALPHA_SORT_MASK, 1, swap);
        WriteU32(file, 1, swap);
        ++count;
    }
    for (unsigned int i = 0; i < 8; ++i) {
        if (IsCustomFlag(i)) {
            WriteHeader(file, NAME_CUSTOM_FLAG, 1, swap);
            WriteU32(file, m_custom_flag, swap);
            ++count;
            break;
        }
    }
    for (unsigned int i = 0; i < 20; ++i) {
        if (IsAnimationChannel(i)) {
            WriteHeader(file, NAME_ANIMATION_CHANNEL, 1, swap);
            WriteU32(file, m_animation_channel, swap);
            ++count;
            break;
        }
    }
    if (IsBillboard()) {
        WriteHeader(file, NAME_BILLBOARD, 1, swap);
        WriteU32(file, 1, swap);
        ++count;
        if (IsBillboard()) {
            WriteHeader(file, NAME_BILLBOARD_TYPE, 1, swap);
            WriteU32(file, m_billboard_type, swap);
            ++count;
        }
    }
    return count;
}

}  // namespace Eva
}  // namespace XG
