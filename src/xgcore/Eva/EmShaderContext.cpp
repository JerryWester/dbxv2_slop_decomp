#include "Eva/EmDrawContext.h"

namespace XG {
namespace Eva {

void EmShaderContext::SetGeDeviceContext(EmGeDeviceContext* context) {
    m_ge_device_context = context;
    m_device = &context->m_device;
}

void EmShaderContext::SetVertexShaderConstantF(EmVshConst reg, const float* data, unsigned int count) {
    m_device->SetVertexShaderConstantFloat(reg, data, count);
}

void EmShaderContext::SetVertexShaderConstantB(EmVshBool reg, const int* data, unsigned int count) {
    m_device->SetVertexShaderConstantBool(reg, data, count);
}

void EmShaderContext::SetPixelShaderConstantF(EmPshConst reg, const float* data, unsigned int count) {
    m_device->SetPixelShaderConstantFloat(reg, data, count);
}

void EmShaderContext::SetPixelShaderConstantB(EmPshBool reg, const int* data, unsigned int count) {
    m_device->SetPixelShaderConstantBool(reg, data, count);
}

// Matrices -----------------------------------------------------------------

void EmShaderContext::SetWorldMatrix(const EmMatrix& m) {
    m_world = m;
    m_matrix_dirty |= DIRTY_WORLD_VIEW | DIRTY_WVP;
}

void EmShaderContext::GetWorldMatrix(EmMatrix& m) const { m = m_world; }

void EmShaderContext::SetViewMatrix(const EmMatrix& m) {
    m_view = m;
    m_matrix_dirty |= DIRTY_WORLD_VIEW | DIRTY_WVP;
}

void EmShaderContext::GetViewMatrix(EmMatrix& m) const { m = m_view; }

void EmShaderContext::SetProjectionMatrix(const EmMatrix& m) {
    m_projection = m;
    m_matrix_dirty |= DIRTY_WVP | DIRTY_PROJECTION;
}

void EmShaderContext::GetProjectionMatrix(EmMatrix& m) const { m = m_projection; }

void EmShaderContext::SetWorldMatrixPrev(const EmMatrix& m) { m_world_prev = m; }
void EmShaderContext::GetWorldMatrixPrev(EmMatrix& m) const { m = m_world_prev; }
void EmShaderContext::SetViewMatrixPrev(const EmMatrix& m) { m_view_prev = m; }
void EmShaderContext::GetViewMatrixPrev(EmMatrix& m) const { m = m_view_prev; }
void EmShaderContext::SetProjectionMatrixPrev(const EmMatrix& m) { m_projection_prev = m; }
void EmShaderContext::GetProjectionMatrixPrev(EmMatrix& m) const { m = m_projection_prev; }

void EmShaderContext::ApplyMatrixWVP() {
    EmMatrix m;
    GetWVPTranspose(m);
    m_device->SetVertexShaderConstantFloat(0, m.m[0], 4);
}

void EmShaderContext::SetLightViewMatrix_PM(const EmMatrix& m) {
    m_light_view_pm = m;
    m_matrix_dirty |= DIRTY_LIGHT_PM;
}

void EmShaderContext::GetLightViewMatrix_PM(EmMatrix& m) const { m = m_light_view_pm; }

void EmShaderContext::SetLightProjectionMatrix_PM(const EmMatrix& m) {
    m_light_projection_pm = m;
    m_matrix_dirty |= DIRTY_LIGHT_PM;
}

void EmShaderContext::GetLightProjectionMatrix_PM(EmMatrix& m) const { m = m_light_projection_pm; }
void EmShaderContext::GetLightScaleBiasMatrix_PM(EmMatrix& m) const { m = m_light_scale_bias_pm; }

void EmShaderContext::SetLightViewMatrix_SM(const EmMatrix& m) {
    m_light_view_sm = m;
    m_matrix_dirty |= DIRTY_LIGHT_SM;
}

void EmShaderContext::GetLightViewMatrix_SM(EmMatrix& m) const { m = m_light_view_sm; }

void EmShaderContext::SetLightProjectionMatrix_SM(const EmMatrix& m) {
    m_light_projection_sm = m;
    m_matrix_dirty |= DIRTY_LIGHT_SM;
}

void EmShaderContext::GetLightProjectionMatrix_SM(EmMatrix& m) const { m = m_light_projection_sm; }
void EmShaderContext::GetLightScaleBiasMatrix_SM(EmMatrix& m) const { m = m_light_scale_bias_sm; }

// Lights -------------------------------------------------------------------

void EmShaderContext::SetLightDirection(int index, const EmVector& v) {
    if (static_cast<unsigned int>(index) <= 3) m_light_direction[index] = v;
}

void EmShaderContext::GetLightDirection(EmVector& v, int index) const {
    if (static_cast<unsigned int>(index) <= 3) {
        v = m_light_direction[index];
        return;
    }
    v = EmMathConst::vX;
}

void EmShaderContext::SetLightDiffuseColor(int index, const EmVector& v) {
    if (static_cast<unsigned int>(index) <= 3) m_light_diffuse[index] = v;
}

void EmShaderContext::GetLightDiffuseColor(EmVector& v, int index) const {
    if (static_cast<unsigned int>(index) <= 3) {
        v = m_light_diffuse[index];
        return;
    }
    v.v = _mm_setr_ps(1.0f, 0.0f, 0.0f, 1.0f);
}

void EmShaderContext::SetLightSpecularColor(int index, const EmVector& v) {
    if (static_cast<unsigned int>(index) <= 3) m_light_specular[index] = v;
}

void EmShaderContext::SetHemiSphereUpperColor(const EmVector& v) {
    m_hemisphere_upper = v;
    m_light_dirty |= 7;
}

void EmShaderContext::GetHemiSphereUpperColor(EmVector& v) const { v = m_hemisphere_upper; }

void EmShaderContext::SetHemiSphereMiddleColor(const EmVector& v) {
    m_hemisphere_middle = v;
    m_light_dirty |= 5;
}

void EmShaderContext::GetHemiSphereMiddleColor(EmVector& v) const { v = m_hemisphere_middle; }

void EmShaderContext::SetHemiSphereLowerColor(const EmVector& v) {
    m_hemisphere_lower = v;
    m_light_dirty |= 7;
}

void EmShaderContext::GetHemiSphereLowerColor(EmVector& v) const { v = m_hemisphere_lower; }

void EmShaderContext::SetLightRimColor(const EmVector& v) { m_rim_color = v; }
void EmShaderContext::GetLightRimColor(EmVector& v) const { v = m_rim_color; }

void EmShaderContext::SetLightRimColorParam(float a, float b) {
    m_rim_param[0] = a;
    m_rim_param[1] = b;
}

void EmShaderContext::GetLightRimColorParam(float& a, float& b) const {
    a = m_rim_param[0];
    b = m_rim_param[1];
}

void EmShaderContext::SetMaterialEdge(int type, float width, const EmVector& color) {
    m_edge_width = width;
    m_edge_type = type;
    m_edge_color = color;
}

void EmShaderContext::GetMaterialEdge(int& type, float& width, EmVector& color) const {
    type = m_edge_type;
    width = m_edge_width;
    color = m_edge_color;
}

void EmShaderContext::SetBrushParam(int type, float param, const EmVector& color) {
    m_brush_param = param;
    m_brush_type = type;
    m_brush_color = color;
}

void EmShaderContext::GetBrushParam(int& type, float& param, EmVector& color) const {
    type = m_brush_type;
    param = m_brush_param;
    color = m_brush_color;
}

// Fog, time, flags -----------------------------------------------------------

void EmShaderContext::GetFogEnable(int& enable) const { enable = m_fog_enable; }

void EmShaderContext::GetFogInfo(float& near_dist, float& far_dist, EmVector& color, EmVector& param) const {
    near_dist = m_fog_near;
    far_dist = m_fog_far;
    color = m_fog_color;
    param = m_fog_param;
}

void EmShaderContext::SetHeightFog(float a, float b, float c, float d) {
    m_height_fog[3] = d;
    m_height_fog[0] = a;
    m_height_fog[1] = b;
    m_height_fog[2] = c;
}

void EmShaderContext::GetHeightFogInfo(float& a, float& b, float& c, float& d) const {
    a = m_height_fog[0];
    b = m_height_fog[1];
    c = m_height_fog[2];
    d = m_height_fog[3];
}

void EmShaderContext::SetElapsedTime(const EmTuple& t) { m_elapsed_time = t; }
void EmShaderContext::GetElapsedTime(EmTuple& t) const { t = m_elapsed_time; }

void EmShaderContext::SetUserFlagVs(int value, int index) { m_user_flag_vs[index] = value; }
void EmShaderContext::GetUserFlagVs(int& value, int index) const { value = m_user_flag_vs[index]; }

// Material animation -----------------------------------------------------------

void EmShaderContext::SetMaterialAnimationColor(const EmColor& c, int index) {
    if (static_cast<unsigned int>(index) <= 3) m_material_anim_color[index] = c;
}

void EmShaderContext::GetMaterialAnimationColor(EmColor& c, int index) const {
    if (static_cast<unsigned int>(index) <= 3) c = m_material_anim_color[index];
}

void EmShaderContext::SetMaterialAnimationUvOffset(const EmVector& v, int index) {
    if (static_cast<unsigned int>(index) <= 3) m_material_anim_uv[index] = v;
}

void EmShaderContext::GetMaterialAnimationUvOffset(EmVector& v, int index) const {
    if (static_cast<unsigned int>(index) <= 3) v = m_material_anim_uv[index];
}

// Fade, shadows ----------------------------------------------------------------

void EmShaderContext::SetFadeColor(const EmVector& a, const EmVector& b, const EmVector& c, float param, int apply) {
    m_fade_color[0] = a;
    m_fade_color[0].w = param;
    m_fade_color[1] = b;
    m_fade_color[2] = c;
    if (apply) ApplyFadeColor();
}

void EmShaderContext::GetFadeColor(EmVector* a, EmVector* b, EmVector* c, float* param) const {
    *a = m_fade_color[0];
    a->w = 1.0f;
    *b = m_fade_color[1];
    *c = m_fade_color[2];
    *param = m_fade_color[0].w;
}

void EmShaderContext::GetShadowMapParameter(float& a, float& b, float& c, float& d) const {
    a = m_shadow_map_param[0];
    b = m_shadow_map_param[1];
    c = m_shadow_map_param[2];
    d = m_shadow_map_param[3];
}

void EmShaderContext::GetShadowMapColor(EmColor& c) const { c = m_shadow_map_color; }

void EmShaderContext::GetLayerShadowParameter(float& a, float& b, float& c, float& d, EmColor& color) const {
    a = m_layer_shadow_param[0];
    b = m_layer_shadow_param[1];
    c = m_layer_shadow_param[2];
    d = m_layer_shadow_param[3];
    color = m_layer_shadow_color;
}

// Feature switches -------------------------------------------------------------

int EmShaderContext::GetSkinningEnable() const { return m_skinning_enable; }

void EmShaderContext::SetSkinningEnable(int enable, int apply) {
    m_skinning_enable = enable;
    if (apply) ApplySkinningEnable();
}

void EmShaderContext::ApplySkinningEnable() {
    m_device->SetVertexShaderConstantBool(0, &m_skinning_enable, 1);
}

void EmShaderContext::SetNearBlurEnable(int enable, int apply) {
    m_near_blur_enable = enable;
    if (apply) ApplyNearBlurEnable();
}

void EmShaderContext::ApplyNearBlurEnable() {
    m_device->SetVertexShaderConstantBool(1, &m_near_blur_enable, 1);
}

int EmShaderContext::GetAmbOclEnable() const { return m_amb_ocl_enable; }
void EmShaderContext::GetAmbOclColor(EmVector& v) const { v = m_amb_ocl_color; }

void EmShaderContext::SetAmbOclEnable(int enable, const EmVector* color, int apply) {
    m_amb_ocl_enable = enable;
    if (color) m_amb_ocl_color = *color;
    if (apply) ApplyAmbOclEnable();
}

int EmShaderContext::GetLodViewportEnable() const { return m_lod_viewport_enable; }
void EmShaderContext::GetLodViewport(EmVector& v) const { v = m_lod_viewport; }

void EmShaderContext::SetLodViewportEnable(int enable, const EmVector* viewport, int apply) {
    m_lod_viewport_enable = enable;
    if (viewport) m_lod_viewport = *viewport;
    if (apply) ApplyLodViewportEnable();
}

int EmShaderContext::GetFixProjectionXEnable() const { return m_fix_proj_x_enable; }
void EmShaderContext::GetFixProjectionXCenter(EmVector& v) const { v = m_fix_proj_x_center; }

void EmShaderContext::SetFixProjectionXEnable(int enable, const EmVector* center, int apply) {
    m_fix_proj_x_enable = enable;
    if (center) m_fix_proj_x_center.v = center->v;
    if (apply) ApplyFixProjXEnable();
}

int EmShaderContext::GetMrtGlareEnable() const { return m_mrt_glare_enable; }
int EmShaderContext::GetMrtDepthEnable() const { return m_mrt_depth_enable; }

void EmShaderContext::SetMrtDepthEnable(int enable, const float* near_dist, const float* far_dist, int apply) {
    m_mrt_depth_enable = enable;
    if (near_dist) m_mrt_depth_near = *near_dist;
    if (far_dist) m_mrt_depth_far = *far_dist;
    if (apply) ApplyMrtDepth(enable);
}

void EmShaderContext::GetScreenSize2D(unsigned int& width, unsigned int& height) const {
    width = m_screen_width;
    height = m_screen_height;
}

}  // namespace Eva
}  // namespace XG
