#pragma once
// Constructors, destructors and small members of the sprite classes that the
// game expands in other units (EmSpriteNode, EmSpriteWork, EmSpriteDrawQueue),
// for xgcore only. The classes still export them.
#include "Eva/EmSampler.h"
#include "Eva/EmSprite.h"

namespace XG {
namespace Eva {

static const unsigned int kSpriteBlendNormal = 0x2250225;
static const unsigned int kSpriteBlendPreset0 = 0x1220122;
static const unsigned int kSpriteBlendPreset1 = 0x6250625;
static const unsigned int kSpriteBlendPreset2 = 0x2250225;
static const unsigned int kSpriteBlendPreset3 = 0x2650265;

inline void EmSpriteAccum::SetDefaultValue() {
    m_flags = 0;
    m_translate_x = 0.0f;
    m_translate_y = 0.0f;
    m_translate_z = 0.0f;
    m_offset_x = 0.0f;
    m_offset_y = 0.0f;
    m_trans_scale_x = 1.0f;
    m_trans_scale_y = 1.0f;
    m_rotate = 0.0f;
    m_scale_x = 1.0f;
    m_scale_y = 1.0f;
    m_fade.value = 0;
    _mm_store_ss(&m_color[0].r, _mm_set_ss(1.0f));
    m_color[0].g = 1.0f;
    m_color[0].b = 1.0f;
    m_color[0].a = 1.0f;
    _mm_store_ss(&m_color[1].r, _mm_set_ss(1.0f));
    m_color[1].g = 1.0f;
    m_color[1].b = 1.0f;
    m_color[1].a = 1.0f;
    _mm_store_ss(&m_color[2].r, _mm_set_ss(1.0f));
    m_color[2].g = 1.0f;
    m_color[2].b = 1.0f;
    m_color[2].a = 1.0f;
    _mm_store_ss(&m_color[3].r, _mm_set_ss(1.0f));
    m_color[3].g = 1.0f;
    m_color[3].b = 1.0f;
    m_color[3].a = 1.0f;
}

inline EmSpriteAccum::EmSpriteAccum() { SetDefaultValue(); }

inline void EmSpriteContext::SetDefaultValue() {
    m_texture = 0;
    m_blend.value = kSpriteBlendNormal;
    m_technique = 0;
    m_address_u = 1;
    m_address_v = 1;
    m_filter_min = 2;
    m_filter_mag = 2;
    m_filter_mip = 0;
    m_unk23 = 1;
    m_alpha_test = 0xffffffff;
    m_blend_presets[0].value = kSpriteBlendPreset0;
    m_blend_presets[1].value = kSpriteBlendPreset1;
    m_blend_presets[2].value = kSpriteBlendPreset2;
    m_blend_presets[3].value = kSpriteBlendPreset3;
    m_matrix_enable = 1;
    m_matrix = EmMathConst::mIdentity;
    m_sampler_id = 0xffffffff;
}

inline EmSpriteContext::EmSpriteContext() { SetDefaultValue(); }

inline EmSpriteContext::~EmSpriteContext() {
    if (m_sampler_id != 0xffffffff) {
        EmSamplerMemoryPool* pool = EmSamplerMemoryPool::m_pInstance;
        if (pool && m_sampler_id != 0xffffffff) {
            pool->Remove(m_sampler_id);
            m_sampler_id = 0xffffffff;
        }
    }
}

inline void EmSpriteContext::SetInvalidValue() {
    m_texture = 0;
    m_blend.value = 0xffffffff;
    m_state = 0xffffffff;
    m_filter = 0xffffffff;
    m_alpha_test = 0xfffffffe;
    m_matrix_enable = 0;
    m_matrix = EmMathConst::mIdentity;
}

}  // namespace Eva
}  // namespace XG
