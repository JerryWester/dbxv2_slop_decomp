#include "Eva/EmDrawContext.h"
#include "Eva/EmMatrixMath.h"
#include <math.h>
#include <string.h>

namespace XG {
namespace Eva {

namespace {

enum {
    CMD_VS_CONSTANT_FLOAT = 0x2f,
    CMD_PS_CONSTANT_FLOAT = 0x33,
    CMD_PS_CONSTANT_BOOL = 0x35,
};

// Shader registers. GUESS names.
enum {
    VS_LIGHT_DIRECTION = 0x3a,  // three registers per light: direction, diffuse, specular
    VS_HEMISPHERE_MIDDLE = 0x35,
    VS_RIM_COLOR = 0x36,
    VS_HEMISPHERE_COEFF = 0x37,
    VS_AMB_OCL_COLOR = 0x28,
    VS_ONE_A = 0x29,
    VS_ONE_B = 0x2a,
    VS_MRT_DEPTH = 0x2c,
    VS_FIX_PROJ_X = 0x2d,
    VS_LAYER_SHADOW = 0x2f,
    VS_LAYER_SHADOW_INV = 0x30,
    VS_LAYER_SHADOW_COLOR = 0x31,
    VS_HEIGHT_FOG = 0x32,
    VS_FOG = 0x33,
    VS_CAMERA_POSITION = 0x46,
    VS_LOD_VIEWPORT = 0x62,

    PS_SHADOW_MAP = 0,
    PS_SHADOW_MAP_COLOR = 6,
    PS_MRT_GLARE = 7,
    PS_FOG_COLOR = 8,
    PS_FOG_PARAM = 9,
    PS_FADE_COLOR = 0xa,
    PS_ONE = 0xd,
    PS_ZERO = 0xe,
    PS_HEMISPHERE_MIDDLE = 0x10,
    PS_RIM_COLOR = 0x11,
    PS_HEMISPHERE_COEFF = 0x12,
    PS_LIGHT_DIRECTION = 0x15,
    PS_LOD_VIEWPORT = 0x3d,

    VSB_SKINNING = 0,
    VSB_NEAR_BLUR = 1,
    VSB_FIX_PROJ_X = 2,
    VSB_AMB_OCL = 3,
    VSB_LOD_VIEWPORT = 4,
    PSB_FOG = 2,
    PSB_MRT_GLARE = 3,
    PSB_MRT_DEPTH = 4,
};

const unsigned int s_ps_light_specular[4] = {0x17, 0x1a, 0x1d, 0x20};
const unsigned int s_vs_light_specular[4] = {0x3c, 0x3f, 0x42, 0x45};
const unsigned int s_ps_light_diffuse[4] = {0x16, 0x19, 0x1c, 0x1f};
const unsigned int s_vs_light_diffuse[4] = {0x3b, 0x3e, 0x41, 0x44};

// Defaults. Plain arrays: the original keeps them as initialised data.
__declspec(align(16)) const float s_hemisphere_lower[4] = {0.2f, 0.2f, 0.2f, 1.0f};
__declspec(align(16)) const float s_hemisphere_middle[4] = {0.5f, 0.5f, 0.5f, 1.0f};
__declspec(align(16)) const float s_hemisphere_upper[4] = {0.8f, 0.8f, 0.8f, 1.0f};
__declspec(align(16)) const float s_light_target[4] = {0.0f, 5.0f, 0.0f, 1.0f};
__declspec(align(16)) const float s_axis_z[4] = {0.0f, 0.0f, 1.0f, 0.0f};
__declspec(align(16)) const float s_camera_eye[4] = {7.0f, 4.0f, 7.0f, 1.0f};
__declspec(align(16)) const float s_origin[4] = {0.0f, 0.0f, 0.0f, 1.0f};
__declspec(align(16)) const float s_axis_y[4] = {0.0f, 1.0f, 0.0f, 0.0f};

inline const EmVector& vec(const float* f) { return *reinterpret_cast<const EmVector*>(f); }

// GE::DeviceBase::SetVertexShaderConstantFloat / SetPixelShaderConstantFloat for one
// register, inlined by LTCG.
// DeviceBase::Set*ShaderConstantFloat for a constant count. The size must come
// from count: a fixed 16-byte copy moves the payload store before the header.
inline void setVsConst(GE::DeviceBase* d, unsigned int reg, const void* value, unsigned int count = 1) {
    unsigned __int64 size = static_cast<unsigned __int64>(count) * 16;
    unsigned __int64 qwords = ((size + 7) >> 3) + 4;
    unsigned long long* cmd = d->m_command_list->Allocate(qwords, 16);
    if (count == 1) {
        cmd[0] = (CMD_VS_CONSTANT_FLOAT << 16) | qwords;
        cmd[1] = reg;
    } else {
        cmd[0] = ((CMD_VS_CONSTANT_FLOAT - 1) << 16) | qwords;
        cmd[1] = (reg << 16) | static_cast<unsigned long long>(count);
    }
    memcpy(&cmd[4], value, size);
}

inline void setPsConst(GE::DeviceBase* d, unsigned int reg, const void* value, unsigned int count = 1) {
    unsigned __int64 size = static_cast<unsigned __int64>(count) * 16;
    unsigned __int64 qwords = ((size + 7) >> 3) + 4;
    unsigned long long* cmd = d->m_command_list->Allocate(qwords, 16);
    if (count == 1) {
        cmd[0] = (CMD_PS_CONSTANT_FLOAT << 16) | qwords;
        cmd[1] = reg;
    } else {
        cmd[0] = ((CMD_PS_CONSTANT_FLOAT - 1) << 16) | qwords;
        cmd[1] = (reg << 16) | static_cast<unsigned long long>(count);
    }
    memcpy(&cmd[4], value, size);
}

// GE::DeviceBase::SetPixelShaderConstantBool for one register.
inline void setPsBool(GE::DeviceBase* d, unsigned int reg, int value) {
    unsigned long long* cmd = d->m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_PS_CONSTANT_BOOL << 16) | 4;
    cmd[1] = (reg << 16) | 1;
    *reinterpret_cast<int*>(&cmd[3]) = value;
}

inline EmVector rotate(EmVector v, const EmMatrix& m) {
    EmVector r;
    r.v = _mm_mul_ps(_mm_set1_ps(v.x), m.r[0]);
    r.v = _mm_add_ps(r.v, _mm_mul_ps(_mm_set1_ps(v.y), m.r[1]));
    r.v = _mm_add_ps(r.v, _mm_mul_ps(_mm_set1_ps(v.z), m.r[2]));
    return r;
}

inline void normalize(EmVector& v) {
    float length = sqrtf(v.y * v.y + v.x * v.x + v.z * v.z);
    if (length != 0.0f) v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / length));
}

inline EmVector negated(const EmVector& v) {
    EmVector r;
    r.v = _mm_setr_ps(-v.x, -v.y, -v.z, -v.w);
    return r;
}

inline EmMatrix inverted(const EmMatrix& m) {
    EmMatrix r = m;
    MatrixInverse(&r, &r);  // sub_180041aa0
    return r;
}

inline EmVector rowOf(const EmMatrix& m, int i) {
    EmVector r;
    r.v = _mm_loadu_ps(m.m[i]);
    return r;
}

inline void setVsMatrix(GE::DeviceBase* d, unsigned int reg, const EmMatrix& m) {
    EmMatrix t;
    Transpose(t, m);
    d->SetVertexShaderConstantFloat(reg, t.m[0], 4);
}

// Colour scaled by its own alpha.
inline EmVector premultiplied(const EmVector& c) {
    EmVector r = c;
    r.v = _mm_mul_ps(_mm_set1_ps(r.w), r.v);
    return r;
}

inline EmVector splat(float f) {
    EmVector r;
    r.v = _mm_set1_ps(f);
    return r;
}

}  // namespace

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

// Construction ------------------------------------------------------------------

EmShaderContext::EmShaderContext() {
    ResetContext(1280, 720);
    m_ge_device_context = nullptr;
    m_device = nullptr;
}

EmShaderContext::~EmShaderContext() {}

void EmShaderContext::ResetContext(unsigned int width, unsigned int height) {
    m_world = EmMathConst::mIdentity;
    LookAtMatrix(&m_view, &vec(s_camera_eye), &vec(s_origin), &vec(s_axis_y));
    // 45 degree vertical field of view, 16:9, near 0.1, far 1000.
    m_projection = EmMathConst::mIdentity;
    m_projection.m[3][2] = -0.10001f;
    m_projection.m[3][3] = 0.0f;
    m_projection.m[0][0] = 1.35799515f;
    m_projection.m[1][1] = 2.41421366f;
    m_projection.m[2][2] = 1.00010002f;
    m_projection.m[2][3] = 1.0f;
    m_projection_default = m_projection;
    m_world_prev = m_world;
    m_view_prev = m_view;
    m_projection_prev = m_projection;

    // Light space: looking up from the origin, 45 degrees, square, near 1, far 20.
    LookAtMatrix(&m_light_view_pm, &vec(s_origin), &vec(s_light_target), &vec(s_axis_z));
    m_light_projection_pm = EmMathConst::mIdentity;
    m_light_projection_pm.m[0][0] = 2.41421342f;
    m_light_projection_pm.m[1][1] = 2.41421342f;
    m_light_projection_pm.m[2][2] = 1.05263162f;
    m_light_projection_pm.m[2][3] = 1.0f;
    m_light_projection_pm.m[3][2] = -1.05263162f;
    m_light_projection_pm.m[3][3] = 0.0f;
    SetLightScaleBiasMatrix_PM(1024.0f, 1024.0f);
    LookAtMatrix(&m_light_view_sm, &vec(s_origin), &vec(s_light_target), &vec(s_axis_z));
    m_light_projection_sm = EmMathConst::mIdentity;
    m_light_projection_sm.m[0][0] = 2.41421342f;
    m_light_projection_sm.m[1][1] = 2.41421342f;
    m_light_projection_sm.m[2][2] = 1.05263162f;
    m_light_projection_sm.m[2][3] = 1.0f;
    m_light_projection_sm.m[3][2] = -1.05263162f;
    m_light_projection_sm.m[3][3] = 0.0f;
    SetLightScaleBiasMatrix_SM(1024.0f, 1024.0f);

    EmVector one(1.0f, 1.0f, 1.0f, 1.0f);
    m_light_direction[0] = EmVector(0.0f, -1.0f, 0.0f, 0.0f);
    m_light_diffuse[0] = one;
    m_light_specular[0] = one;
    for (int i = 1; i < 4; ++i) {
        m_light_direction[i] = EmVector(0.0f, -1.0f, 0.0f, 0.0f);
        m_light_diffuse[i] = vec(s_origin);
        m_light_specular[i] = vec(s_origin);
    }
    m_hemisphere_upper = vec(s_hemisphere_upper);
    m_hemisphere_middle = vec(s_hemisphere_middle);
    m_hemisphere_lower = vec(s_hemisphere_lower);
    GetHemiSphereCoeffA(m_hemisphere_coeff[0]);
    m_hemisphere_coeff[0] = EmVector(m_hemisphere_coeff[0].x, m_hemisphere_coeff[0].y, m_hemisphere_coeff[0].z, 1.0f);
    GetHemiSphereCoeffB(m_hemisphere_coeff[1]);
    m_hemisphere_coeff[1] = EmVector(m_hemisphere_coeff[1].x, m_hemisphere_coeff[1].y, m_hemisphere_coeff[1].z, 1.0f);
    GetHemiSphereCoeffC(m_hemisphere_coeff[2]);
    m_hemisphere_coeff[2] = EmVector(m_hemisphere_coeff[2].x, m_hemisphere_coeff[2].y, m_hemisphere_coeff[2].z, 1.0f);

    m_rim_color = one;
    m_rim_param[0] = 0.0f;
    m_rim_param[1] = 1.0f;
    m_edge_type = 0;
    m_edge_width = 0.0f;
    m_edge_color = one;
    m_brush_type = 0;
    m_brush_param = 0.0f;
    m_brush_color = EmVector(6.0f, 3.0f, 6.0f, 3.0f);
    m_fog_enable = 0;
    m_fog_near = 10.0f;
    m_fog_far = 200.0f;
    m_fog_color = EmVector(0.7f, 0.6f, 0.5f, 1.0f);
    m_fog_param = EmVector(0.5f, 0.6f, 0.7f, 1.0f);
    m_height_fog[2] = 10.0f;
    m_height_fog[3] = 200.0f;
    m_height_fog[0] = -999.0f;
    m_height_fog[1] = -1000.0f;
    m_elapsed_time.v = _mm_setzero_ps();
    for (int i = 0; i < 4; ++i) {
        m_user_flag_vs[i] = 0;
        m_material_anim_color[i].Set(0.0f, 0.0f, 0.0f, 0.0f);
    }
    for (int i = 0; i < 4; ++i) m_material_anim_uv[i].v = _mm_setzero_ps();

    SetShadowMapParameter(1024.0f, 0.001f, 1.0f, 0);
    m_shadow_map_color.Set(0.5f, 0.5f, 0.5f, 0.0f);
    m_layer_shadow_param[0] = 5.0f;
    m_layer_shadow_param[1] = 10.0f;
    m_layer_shadow_param[2] = 20.0f;
    m_layer_shadow_param[3] = 1000.0f;
    m_layer_shadow_color.Set(0.5f, 0.5f, 0.5f, 1.0f);
    m_fix_proj_x_center = vec(s_origin);
    m_skinning_enable = 0;
    m_near_blur_enable = 0;
    m_amb_ocl_enable = 0;
    m_fix_proj_x_enable = 0;
    m_lod_viewport_enable = 0;
    m_mrt_glare_enable = 0;
    m_mrt_depth_enable = 0;
    m_mrt_glare_param = one;
    m_mrt_depth_near = 0.1f;
    m_mrt_depth_far = 10.0f;
    m_screen_width = 0;
    m_screen_height = 0;
    m_fade_color[0] = EmVector(1.0f, 1.0f, 1.0f, 0.0f);
    m_fade_color[1] = vec(s_origin);
    m_fade_color[2] = vec(s_origin);
    m_amb_ocl_color = vec(s_origin);
    m_lod_viewport = one;
    SetScreenSize2D(width, height);
    m_matrix_dirty = DIRTY_WORLD_VIEW | DIRTY_WVP | DIRTY_LIGHT_PM | DIRTY_LIGHT_SM | DIRTY_PROJECTION;
    m_light_dirty = 7;
    m_matrix_stack.clear();
    m_wv = EmMathConst::mIdentity;
    m_wvp = EmMathConst::mIdentity;
    m_light_vp_pm = EmMathConst::mIdentity;
    m_light_vp_sm = EmMathConst::mIdentity;
    m_near = 1.0f;
    m_far = 1000.0f;
}

void EmShaderContext::CopyContext(const EmShaderContext& other) {
    GE::DeviceBase* device = m_device;
    EmGeDeviceContext* context = m_ge_device_context;
    *this = other;
    m_ge_device_context = context;
    m_device = device;
}

void EmShaderContext::ApplyInitialShaderParameter() {
    m_skinning_enable = 0;
    ApplySkinningEnable();
    m_amb_ocl_enable = 0;
    ApplyAmbOclEnable();
    m_fix_proj_x_enable = 0;
    ApplyFixProjXEnable();
    m_fog_enable = 0;
    ApplyFogParameter();
    m_lod_viewport_enable = 0;
    ApplyLodViewportEnable();
    m_mrt_glare_enable = 0;
    ApplyMrtGlare(0);
    m_mrt_depth_enable = 0;
    ApplyMrtDepth(0);
    ApplyShadowMapParameter();
    ApplyShadowMapColor();
    ApplyLayerShadowParameter();
    ApplyFadeColor();

    float v[4];
    v[0] = v[1] = v[2] = v[3] = 1.0f;
    setVsConst(m_device, VS_ONE_A, v);
    setVsConst(m_device, VS_ONE_B, v);
    v[0] = v[1] = v[2] = v[3] = 1.0f;
    setPsConst(m_device, PS_ONE, v);
    v[0] = v[1] = v[2] = v[3] = 0.0f;
    setPsConst(m_device, PS_ZERO, v);
}

// Lights ---------------------------------------------------------------------

void EmShaderContext::ApplyLightVectorParameter() {
    EmVector d0(m_light_direction[0].x, m_light_direction[0].y, m_light_direction[0].z, 0.0f);
    EmVector d1(m_light_direction[1].x, m_light_direction[1].y, m_light_direction[1].z, 0.0f);
    EmVector d2(m_light_direction[2].x, m_light_direction[2].y, m_light_direction[2].z, 0.0f);
    EmVector d3(m_light_direction[3].x, m_light_direction[3].y, m_light_direction[3].z, 0.0f);
    {
        EmMatrix inverse = m_world;
        inverse.m[3][0] = 0.0f;
        inverse.m[3][1] = 0.0f;
        inverse.m[3][2] = 0.0f;
        MatrixInverse(&inverse, &inverse);
        d0 = rotate(d0, inverse);
        normalize(d0);
        d0 = negated(d0);
        d1 = rotate(d1, inverse);
        normalize(d1);
        d1 = negated(d1);
        d2 = rotate(d2, inverse);
        normalize(d2);
        d2 = negated(d2);
        d3 = rotate(d3, inverse);
        normalize(d3);
        d3 = negated(d3);
    }
    setVsConst(m_device, VS_LIGHT_DIRECTION + 0, &d0);
    setVsConst(m_device, VS_LIGHT_DIRECTION + 3, &d1);
    setVsConst(m_device, VS_LIGHT_DIRECTION + 6, &d2);
    setVsConst(m_device, VS_LIGHT_DIRECTION + 9, &d3);
    setPsConst(m_device, PS_LIGHT_DIRECTION + 0, &d0);
    setPsConst(m_device, PS_LIGHT_DIRECTION + 3, &d1);

    // Camera position in object space.
    EmVector eye = rowOf(inverted(m_world * m_view), 3);
    setVsConst(m_device, VS_CAMERA_POSITION, &eye);
}

void EmShaderContext::ApplyLightColorParameter() {
    for (unsigned int i = 0; i < 4; ++i) {
        setVsConst(m_device, s_vs_light_diffuse[i], &m_light_diffuse[i]);
        setPsConst(m_device, s_ps_light_diffuse[i], &m_light_diffuse[i]);
    }
    for (unsigned int i = 0; i < 4; ++i) {
        setVsConst(m_device, s_vs_light_specular[i], &m_light_specular[i]);
        setPsConst(m_device, s_ps_light_specular[i], &m_light_specular[i]);
    }
    setVsConst(m_device, VS_HEMISPHERE_MIDDLE, &m_hemisphere_middle);
    setPsConst(m_device, PS_HEMISPHERE_MIDDLE, &m_hemisphere_middle);
    setVsConst(m_device, VS_HEMISPHERE_COEFF + 0, &m_hemisphere_coeff[0]);
    setVsConst(m_device, VS_HEMISPHERE_COEFF + 1, &m_hemisphere_coeff[1]);
    setVsConst(m_device, VS_HEMISPHERE_COEFF + 2, &m_hemisphere_coeff[2]);
    setPsConst(m_device, PS_HEMISPHERE_COEFF + 0, &m_hemisphere_coeff[0]);
    setPsConst(m_device, PS_HEMISPHERE_COEFF + 1, &m_hemisphere_coeff[1]);
    setPsConst(m_device, PS_HEMISPHERE_COEFF + 2, &m_hemisphere_coeff[2]);
    setVsConst(m_device, VS_RIM_COLOR, &m_rim_color);
    setPsConst(m_device, PS_RIM_COLOR, &m_rim_color);
}

void EmShaderContext::GetLightSpecularColor(EmVector& v, int index) const {
    if (static_cast<unsigned int>(index) <= 3) {
        v = m_light_specular[index];
        return;
    }
    v.v = _mm_setr_ps(1.0f, 0.0f, 0.0f, 1.0f);
}

// Hemisphere lighting coefficients, recomputed when a colour changed.
void EmShaderContext::GetHemiSphereCoeffA(EmVector& v) {
    if (m_light_dirty & 1) {
        EmVector c;
        c.v = _mm_mul_ps(_mm_sub_ps(_mm_add_ps(premultiplied(m_hemisphere_lower).v, premultiplied(m_hemisphere_upper).v), _mm_mul_ps(premultiplied(m_hemisphere_middle).v, _mm_set1_ps(2.0f))), _mm_set1_ps(0.25f));
        m_hemisphere_coeff[0].v = _mm_setr_ps(c.x, c.y, c.z, 1.0f);
        m_light_dirty &= ~1;
    }
    v = m_hemisphere_coeff[0];
}

void EmShaderContext::GetHemiSphereCoeffB(EmVector& v) const {
    if (m_light_dirty & 2) {
        EmVector c;
        c.v = _mm_mul_ps(_mm_sub_ps(premultiplied(m_hemisphere_upper).v, premultiplied(m_hemisphere_lower).v), _mm_set1_ps(0.5f));
        m_hemisphere_coeff[1].v = _mm_setr_ps(c.x, c.y, c.z, 1.0f);
        m_light_dirty &= ~2;
    }
    v = m_hemisphere_coeff[1];
}

void EmShaderContext::GetHemiSphereCoeffC(EmVector& v) const {
    if (m_light_dirty & 4) {
        EmVector c;
        c.v = _mm_mul_ps(_mm_add_ps(_mm_mul_ps(premultiplied(m_hemisphere_middle).v, _mm_set1_ps(2.0f)),
                                    _mm_add_ps(premultiplied(m_hemisphere_lower).v, premultiplied(m_hemisphere_upper).v)),
                         _mm_set1_ps(0.25f));
        m_hemisphere_coeff[2].v = _mm_setr_ps(c.x, c.y, c.z, 1.0f);
        m_light_dirty &= ~4;
    }
    v = m_hemisphere_coeff[2];
}

// Matrices ---------------------------------------------------------------------

void EmShaderContext::GetWorldMatrixTranspose(EmMatrix& m) const { TransposeDirect(m, m_world); }

void EmShaderContext::GetWV(EmMatrix& m) const {
    if (m_matrix_dirty & DIRTY_WORLD_VIEW) {
        m_wv = m_world * m_view;
        m_matrix_dirty &= ~DIRTY_WORLD_VIEW;
    }
    m = m_wv;
}

void EmShaderContext::GetWVTranspose(EmMatrix& m) const {
    if (m_matrix_dirty & DIRTY_WORLD_VIEW) {
        m_wv = m_world * m_view;
        m_matrix_dirty &= ~DIRTY_WORLD_VIEW;
    }
    TransposeDirect(m, m_wv);
}

void EmShaderContext::GetWVP(EmMatrix& m) const {
    if (m_matrix_dirty & DIRTY_WVP) {
        m_wvp = m_world * m_view * m_projection;
        m_matrix_dirty &= ~DIRTY_WVP;
    }
    m = m_wvp;
}

void EmShaderContext::GetWVPTranspose(EmMatrix& m) const {
    if (m_matrix_dirty & DIRTY_WVP) {
        m_wvp = m_world * m_view * m_projection;
        m_matrix_dirty &= ~DIRTY_WVP;
    }
    TransposeDirect(m, m_wvp);
}

void EmShaderContext::GetLightVP_PM(EmMatrix& m) const {
    if (m_matrix_dirty & DIRTY_LIGHT_PM) {
        m_light_vp_pm = m_light_view_pm * m_light_projection_pm;
        m_matrix_dirty &= ~DIRTY_LIGHT_PM;
    }
    m = m_light_vp_pm;
}

void EmShaderContext::GetLightVP_SM(EmMatrix& m) const {
    if (m_matrix_dirty & DIRTY_LIGHT_SM) {
        m_light_vp_sm = m_light_view_sm * m_light_projection_sm;
        m_matrix_dirty &= ~DIRTY_LIGHT_SM;
    }
    m = m_light_vp_sm;
}

void EmShaderContext::SetLightScaleBiasMatrix_PM(float width, float height) {
    m_light_scale_bias_pm.r[0] = _mm_setr_ps(0.5f, 0.0f, 0.0f, 0.0f);
    m_light_scale_bias_pm.r[1] = _mm_setr_ps(0.0f, -0.5f, 0.0f, 0.0f);
    m_light_scale_bias_pm.r[2] = _mm_load_ps(s_axis_z);
    m_light_scale_bias_pm.r[3] = _mm_setr_ps(0.5f / width + 0.5f, 0.5f / height + 0.5f, 0.0f, 1.0f);
}

void EmShaderContext::SetLightScaleBiasMatrix_SM(float width, float height) {
    m_light_scale_bias_sm.r[0] = _mm_setr_ps(0.5f, 0.0f, 0.0f, 0.0f);
    m_light_scale_bias_sm.r[1] = _mm_setr_ps(0.0f, -0.5f, 0.0f, 0.0f);
    m_light_scale_bias_sm.r[2] = _mm_load_ps(s_axis_z);
    m_light_scale_bias_sm.r[3] = _mm_setr_ps(0.5f / width + 0.5f, 0.5f / height + 0.5f, 0.0f, 1.0f);
}

void EmShaderContext::GetNearFar(float& near_clip, float& far_clip) const {
    if (m_matrix_dirty & DIRTY_PROJECTION) {
        float m22 = m_projection.m[2][2];
        float n = -(m_projection.m[3][2] / m22);
        m_matrix_dirty &= ~DIRTY_PROJECTION;
        m_near = n;
        m_far = -((n * m22) / (1.0f - m22));
    }
    near_clip = m_near;
    far_clip = m_far;
}

void EmShaderContext::ApplyMatrixVP() {
    EmMatrix projection = m_projection;
    EmMatrix m = m_view * projection;
    setVsMatrix(m_device, 0, m);
}

void EmShaderContext::ApplyMatrix2D() {
    EmMatrix m = m_matrix_2d;
    m_device->SetVertexShaderConstantFloat(0, m.m[0], 4);
}

int EmShaderContext::PushMatrix(const EmMatrix& m) {
    m_matrix_stack.push_back(EmMatrix(m));
    return 1;
}

int EmShaderContext::PopMatrix(EmMatrix& m) {
    if (m_matrix_stack.empty()) return 0;
    m = m_matrix_stack.back();
    m_matrix_stack.pop_back();
    if (m_matrix_stack.empty()) std::deque<EmMatrix>().swap(m_matrix_stack);
    return 1;
}

// Fog, shadows, fade -------------------------------------------------------------

void EmShaderContext::SetFogEnable(int enable, const float* near_dist, const float* far_dist, const EmVector* color,
                                   const EmVector* param, int apply) {
    m_fog_enable = enable;
    if (near_dist) m_fog_near = *near_dist;
    if (far_dist) m_fog_far = *far_dist;
    if (color) m_fog_color = *color;
    if (param) m_fog_param = *param;
    if (apply) ApplyFogParameter();
}

void EmShaderContext::ApplyFogParameter() {
    m_device->SetPixelShaderConstantBool(PSB_FOG, &m_fog_enable, 1);
    float fog[4];
    fog[0] = m_fog_near;
    fog[1] = m_fog_far;
    fog[2] = m_fog_far / (m_fog_far - m_fog_near);
    fog[3] = -1.0f / (m_fog_far - m_fog_near);
    setVsConst(m_device, VS_FOG, fog);
    fog[0] = m_height_fog[1] / (m_height_fog[1] - m_height_fog[0]);
    fog[1] = -1.0f / (m_height_fog[1] - m_height_fog[0]);
    fog[2] = m_height_fog[3] / (m_height_fog[3] - m_height_fog[2]);
    fog[3] = -1.0f / (m_height_fog[3] - m_height_fog[2]);
    setVsConst(m_device, VS_HEIGHT_FOG, fog);
    setPsConst(m_device, PS_FOG_COLOR, &m_fog_color);
    setPsConst(m_device, PS_FOG_PARAM, &m_fog_param);
}

void EmShaderContext::SetShadowMapParameter(float size, float bias, float c, int apply) {
    m_shadow_map_param[0] = size;
    m_shadow_map_param[1] = 1.0f / size;
    m_shadow_map_param[2] = bias;
    m_shadow_map_param[3] = c;
    if (apply) ApplyShadowMapParameter();
}

void EmShaderContext::ApplyShadowMapParameter() { setPsConst(m_device, PS_SHADOW_MAP, m_shadow_map_param); }

void EmShaderContext::SetShadowMapColor(const EmColor& color, int apply) {
    m_shadow_map_color = color;
    if (apply) ApplyShadowMapColor();
}

void EmShaderContext::ApplyShadowMapColor() { setPsConst(m_device, PS_SHADOW_MAP_COLOR, &m_shadow_map_color); }

void EmShaderContext::SetLayerShadowParameter(float a, float b, float c, float d, const EmColor& color, int apply) {
    m_layer_shadow_param[0] = a;
    m_layer_shadow_param[1] = b;
    m_layer_shadow_param[2] = c;
    m_layer_shadow_param[3] = d;
    m_layer_shadow_color.Set(color.r > 0.0f ? color.r : 0.0f, color.g > 0.0f ? color.g : 0.0f, color.b > 0.0f ? color.b : 0.0f, 1.0f);
    if (apply) ApplyLayerShadowParameter();
}

void EmShaderContext::ApplyLayerShadowParameter() {
    setVsConst(m_device, VS_LAYER_SHADOW, m_layer_shadow_param);
    float inv[4];
    inv[0] = 1.0f / m_layer_shadow_param[0];
    inv[1] = 1.0f / m_layer_shadow_param[1];
    inv[2] = 1.0f / m_layer_shadow_param[2];
    inv[3] = 1.0f / m_layer_shadow_param[3];
    setVsConst(m_device, VS_LAYER_SHADOW_INV, inv);
    float color[4];
    color[0] = m_layer_shadow_color.r;
    color[1] = m_layer_shadow_color.g;
    color[2] = m_layer_shadow_color.b;
    color[3] = m_layer_shadow_color.r;
    setVsConst(m_device, VS_LAYER_SHADOW_COLOR, color);
}

void EmShaderContext::ApplyFadeColor() {
    setPsConst(m_device, PS_FADE_COLOR + 0, &m_fade_color[0]);
    setPsConst(m_device, PS_FADE_COLOR + 1, &m_fade_color[1]);
    setPsConst(m_device, PS_FADE_COLOR + 2, &m_fade_color[2]);
}

// Feature switches ---------------------------------------------------------------

// Called, not inlined, by ApplyInitialShaderParameter (as are ApplyMrtGlare and
// ApplyMrtDepth below).
__declspec(noinline) void EmShaderContext::ApplyAmbOclEnable() {
    m_device->SetVertexShaderConstantBool(VSB_AMB_OCL, &m_amb_ocl_enable, 1);
    setVsConst(m_device, VS_AMB_OCL_COLOR, &m_amb_ocl_color);
}

void EmShaderContext::ApplyLodViewportEnable() {
    m_device->SetVertexShaderConstantBool(VSB_LOD_VIEWPORT, &m_lod_viewport_enable, 1);
    setVsConst(m_device, VS_LOD_VIEWPORT, &m_lod_viewport);
    setPsConst(m_device, PS_LOD_VIEWPORT, &m_lod_viewport);
}

void EmShaderContext::ApplyFixProjXEnable() {
    m_device->SetVertexShaderConstantBool(VSB_FIX_PROJ_X, &m_fix_proj_x_enable, 1);
    if (!m_fix_proj_x_enable) return;
    // Depth of the centre in view space.
    float w = m_fix_proj_x_center.w;
    m_fix_proj_x_center.w = 1.0f;
    const EmVector& c = m_fix_proj_x_center;
    __m128 p = _mm_mul_ps(_mm_set1_ps(c.y), m_view.r[1]);
    p = _mm_add_ps(p, _mm_mul_ps(_mm_set1_ps(c.x), m_view.r[0]));
    p = _mm_add_ps(p, _mm_mul_ps(_mm_set1_ps(c.z), m_view.r[2]));
    m_fix_proj_x_center.w = w;
    p = _mm_add_ps(p, m_view.r[3]);
    float z = _mm_cvtss_f32(_mm_shuffle_ps(p, p, _MM_SHUFFLE(2, 2, 2, 2)));
    if (z > 0.0f) {
        float s = 1.0f / z;
        float v[4];
        v[0] = s;
        v[1] = s;
        v[2] = 0.0f;
        v[3] = w;
        setVsConst(m_device, VS_FIX_PROJ_X, v);
    }
}

void EmShaderContext::SetMrtGlareEnable(int enable, const float* threshold, const EmColor* color, const float* scale,
                                        int apply) {
    if (threshold) m_mrt_glare_param.w = *threshold;
    if (color) {
        if (scale) {
            m_mrt_glare_param.x = color->r * *scale;
            m_mrt_glare_param.y = color->g * *scale;
            m_mrt_glare_param.z = color->b * *scale;
        } else {
            m_mrt_glare_param.x = color->r;
            m_mrt_glare_param.y = color->g;
            m_mrt_glare_param.z = color->b;
        }
    }
    m_mrt_glare_enable = enable;
    if (apply) ApplyMrtGlare(enable);
}

__declspec(noinline) void EmShaderContext::ApplyMrtGlare(int enable) {
    setPsBool(m_device, PSB_MRT_GLARE, enable);
    if (enable) setPsConst(m_device, PS_MRT_GLARE, &m_mrt_glare_param);
}

__declspec(noinline) void EmShaderContext::ApplyMrtDepth(int enable) {
    setPsBool(m_device, PSB_MRT_DEPTH, enable);
    if (!enable) return;
    float v[4];
    float near_dist = m_mrt_depth_near, far_dist = m_mrt_depth_far;
    float range = far_dist - near_dist;
    v[0] = near_dist;
    v[1] = range;
    v[2] = 1.0f / range * far_dist;
    v[3] = -(1.0f / range);
    setVsConst(m_device, VS_MRT_DEPTH, v);
}

void EmShaderContext::SetScreenSize2D(unsigned int width, unsigned int height) {
    m_screen_width = width;
    m_screen_height = height;
    float w = static_cast<float>(width);
    float h = static_cast<float>(height);
    if (!(w > 0.0f)) w = 1.0f;
    if (!(h > 0.0f)) h = 1.0f;
    m_matrix_2d = EmMathConst::mIdentity;
    m_matrix_2d.m[0][3] = -1.0f;
    m_matrix_2d.m[1][3] = 1.0f;
    m_matrix_2d.m[1][1] = -2.0f / h;
    m_matrix_2d.m[0][0] = 2.0f / w;
}

}  // namespace Eva
}  // namespace XG
