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

}  // namespace Eva
}  // namespace XG
