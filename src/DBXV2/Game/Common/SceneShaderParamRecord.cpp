// The defaults of the plain structures of SceneShaderParam. A file of its own:
// the constructor of SceneShaderParam only matches while cl does not see
// SceneShaderParamRecord::Clear.
#include "Game/Common/SceneShaderParam.h"

namespace XG {
namespace Game {
namespace Common {

void SceneShaderParamLayerInfo::Clear() {
    m_id = -1;
    m_parts = 0;
    m_unk08 = 0;
    m_enable = 0;
    m_move = 0;
    m_speed = 0.0f;
    m_start = 0.0f;
    m_end = 1.0f;
}

void SceneShaderParamBankInfo::Clear() { memset(this, 0, sizeof(*this)); }

template <class T, unsigned int NUM>
static inline void ClearArray(T (&array)[NUM]) {
    for (int i = 0; i < sizeof(array) / sizeof(array[0]); ++i) array[i] = 0;
}

void SceneShaderParamRecord::Clear() {
    m_unk010 = 0;
    m_postfx_u07 = 0;
    m_unk014 = 0;
    m_postfx_u02 = 0;
    m_unk22a = 0;
    m_postfx_u08 = 0;
    m_state_unk14 = 0;
    m_postfx_u0e = 0;
    ClearArray(m_unk01e);
    m_clear_color.v = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    m_light_diffuse[1].v = _mm_setr_ps(0.8f, 0.8f, 0.85f, 0.1f);
    m_light_dir[0].v = _mm_setr_ps(-0.56901f, -0.77946f, 0.26203f, 1.0f);
    m_light_diffuse[0].v = _mm_setr_ps(1.0f, 1.0f, 1.0f, 1.0f);
    m_light_specular[0].v = _mm_setr_ps(1.0f, 1.0f, 1.0f, 0.3f);
    m_light_dir[1].v = _mm_setr_ps(0.95941f, -0.26276f, -0.10239f, 0.0f);
    m_light_specular[1].v = _mm_setr_ps(0.304f, 0.3f, 0.3f, 0.0f);
    m_hemi_upper.v = _mm_setr_ps(0.72477f, 0.94495f, 0.98624f, 1.5f);
    m_hemi_middle.v = _mm_setr_ps(0.82569f, 0.69725f, 0.57339f, 1.0f);
    m_hemi_lower.v = _mm_setr_ps(1.0f, 0.78899f, 0.6422f, 1.3f);
    m_rim_color.v = _mm_setr_ps(0.77876f, 0.90265f, 1.0f, 1.0f);
    m_rim_front = 0.0f;
    m_rim_back = 1.0f;
    m_amb_ocl_color.v = _mm_setr_ps(0.181f, 0.115f, 0.19f, 1.0f);
    m_fog_color.v = _mm_setr_ps(0.4633f, 0.47706f, 0.44037f, 1.0f);
    m_fog_unk20.v = _mm_setr_ps(0.30275f, 0.33486f, 0.3945f, 1.0f);
    m_fog_near = 40.0f;
    m_fog_far = 300.0f;
    m_height_fog[0] = 20.0f;
    m_height_fog[1] = -10.0f;
    m_height_fog[2] = 0.1f;
    m_height_fog[3] = 10.0f;
    m_height_fog_color = Eva::EmMathConst::vOne;
    m_height_fog_unk30 = Eva::EmMathConst::vZero;
    m_color_filter[0] = 0.0f;
    for (int i = 1; i < 8; ++i) m_color_filter[i] = 1.0f;
    m_color_filter[8] = 0.0f;
    m_color_filter[9] = 0.0f;
    m_color_filter[10] = 0.0f;
    m_color_filter[11] = 6500.0f;
    m_color_filter[12] = 1.0f;
    m_color_filter[13] = 1.0f;
    m_postfx_ub0.Set(1.0f, 1.0f, 1.0f, 0.0f);
    m_unk2f4 = 0;
    m_unk2f0 = 750.0f;
    m_unk2d0[0] = 0.5f;
    m_unk2d0[1] = 0.5f;
    m_unk2d0[2] = 0.5f;
    m_unk2d0[3] = 1.0f;
    m_unk2d0[4] = 0.5f;
    m_unk2d0[5] = 0.5f;
    m_unk2d0[6] = 0.5f;
    m_unk2d0[7] = 1.0f;
    m_depth_factor_near = 6.1f;
    m_postfx_u2c = 1.4f;
    m_depth_factor_mode = -1;
    m_postfx_u34 = -1;
    m_postfx_u14[0] = 3.0f;
    m_postfx_u14[1] = 0.0f;
    m_postfx_u14[2] = 1.0f;
    m_glare[0] = 3.0f;
    m_glare[1] = 1.0f;
    m_glare[2] = 1.0f;
    m_glare[3] = 1.0f;
    m_glare[4] = 1.0f;
    m_glare_vfx[0] = 1.0f;
    m_glare_vfx[1] = 1.0f;
    m_glare_vfx[2] = 1.0f;
    m_glare_vfx[3] = 1.0f;
    m_glare_vfx[4] = 1.0f;
    m_glare_chara[0] = 0.0f;
    m_glare_chara[1] = 0.0f;
    m_glare_chara[2] = 0.0f;
    ClearArray(m_unk188);
    ClearArray(m_unk1a4);
    m_target_unk24 = 0;
    m_target_unk28[0] = 0.5f;
    m_target_unk28[1] = 10.0f;
    m_target_color[0] = 0.1f;
    m_target_color[1] = 0.1f;
    m_target_color[2] = 0.1f;
    m_target_unk64 = 0;
    m_target_unk70 = 0.0f;
    m_target_unk68 = 1.0f;
    m_target_unk6c = 0.0f;
    m_target_unk58 = 0;
    m_target_unk5c[0] = 1.0f;
    m_target_unk5c[1] = 0.0f;
    ClearArray(m_unk1e0);
    m_unk1f0[0] = 0.001f;
    m_unk1f0[1] = 1.0f;
    m_unk1f0[2] = 1.0f;
    m_unk1f0[3] = 1.0f;
    m_unk1f0[4] = 0.001f;
    m_unk1f0[5] = 1.0f;
    m_unk1f0[6] = 1.0f;
    m_unk1f0[7] = 20.0f;
    m_unk210[0] = 0.0f;
    m_unk210[1] = 0.0f;
    m_unk210[2] = 0.0f;
    m_unk210[3] = 0.0f;
    m_unk220 = 1;
    m_id = -1;
    m_unk226 = -1;
    m_fog_enable = 1;
    m_height_fog_enable = 0;
    m_height_fog_unk04 = 0;
    m_bg_hemi_upper.v = _mm_setr_ps(0.72477f, 0.94495f, 0.98624f, 1.5f);
    m_bg_hemi_middle.v = _mm_setr_ps(0.82569f, 0.69725f, 0.57339f, 1.0f);
    m_bg_hemi_lower.v = _mm_setr_ps(1.0f, 0.78899f, 0.6422f, 1.3f);
    m_bg_light_dir.v = _mm_setr_ps(-0.56901f, -0.77946f, 0.26203f, 1.0f);
    m_bg_light_diffuse.v = _mm_setr_ps(1.0f, 1.0f, 1.0f, 1.0f);
    m_bg_light_specular.v = _mm_setr_ps(1.0f, 1.0f, 1.0f, 0.3f);
    m_shadow_scene_min_y = -9999.0f;
    m_shadow_aabb_ceiling = 9999.0f;
    m_shadow_lispsm = 0;
    m_shadow_moving_aabb = 0;
    m_unk364 = 0;
    m_shadow_far = 60.0f;
    m_unk174 = 0.0f;
    m_shadow_near = 20.0f;
    m_shadow_fade = 1.0f;
    m_shadow_height = 0.0f;
    m_shadow_unk40 = 0.0f;
    m_shadow_unk48 = 1.0f;
    m_shadow_unk44 = 6e-05f;
    m_shadow_color0.Set(0.25f, 0.25f, 0.25f, 0.0f);
    m_shadow_color1.Set(0.5f, 0.5f, 0.5f, 0.0f);
    m_shadow_aabb_floor = -9999.0f;
    m_shadow_height_offset = 1.0f;
    m_postfx_uf0 = 0;
    for (int i = 0; i < 4; ++i) m_postfx_u100[i] = 1.0f;
    m_postfx_u114[0] = 1.0f;
    m_postfx_u114[1] = 0.25f;
    m_postfx_u114[2] = 1.0f;
    m_postfx_u114[3] = 1.0f;
    m_postfx_u114[4] = 1.0f;
    m_bg_fill_enable = 0;
    m_bg_fill_unk0c = 0x405599;
    m_blend.value = 0x1220122;
    m_edge_enable = 0;
    m_edge_unk08[2] = 5.0f;
    m_edge_unk08[3] = 50.0f;
    m_edge_unk08[0] = 3.0f;
    m_edge_unk08[1] = 6.0f;
    m_edge_color = 0xffb1ff4a;
    m_target_unk40 = 0;
    m_target_unk44[0] = 0.05f;
    m_target_unk44[1] = 0.65f;
    m_target_unk44[2] = 0.75f;
    m_target_unk44[3] = 0.3f;
    m_target_unk44[4] = 10.0f;
    m_postfx_u03 = 0;
    m_velocity_scale[0] = 0.5f;
    m_velocity_scale[1] = 0.5f;
    m_shimmer_enable = 0;
    m_shimmer = 0.0f;
    m_grass_action = 1;
    m_wind[0] = 0.01f;
    m_wind[1] = 1.0f;
    m_wind[2] = 1.0f;
    m_wind[3] = 0.0f;
    m_grass_fade_alpha = 0x30;
    m_grass_radial[0] = 1.0f;
    m_grass_radial[1] = 1.0f;
    m_state_unk1c = 0;
    m_far_bg_enable = 0;
    m_far_bg_merge = 0;
    m_far_bg_unk1c[0] = 0.999996f;
    m_far_bg_unk1c[1] = 1.0f;
    m_far_bg_unk1c[2] = 0.9583299f;
    m_far_bg_projection = 0;
    m_far_bg_fov_y = 45.0f;
    m_far_bg_aspect = 1.77778f;
    m_far_bg_near = 1000.0f;
    m_far_bg_far = 60000.0f;
    m_bg_fill_mode = 0;
    m_bg_fill_f10[0] = -1.0f;
    m_bg_fill_f10[1] = -1.0f;
    m_bg_fill_f10[2] = -9999.0f;
    m_bg_fill_f10[3] = -9999.0f;
    m_bg_fill_f10[4] = -1.0f;
    m_bg_fill_f10[5] = -1.0f;
    m_bg_fill_color[0] = 0xffffffff;
    m_bg_fill_color[1] = 0;
    m_bg_fill_color[2] = 0xffffffff;
    m_bg_fill_color[3] = 0;
    m_bg_fill_f10[6] = 1.0f;
    m_bg_fill_f10[7] = 1.0f;
    m_bg_fill_blend_mode = 1;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
