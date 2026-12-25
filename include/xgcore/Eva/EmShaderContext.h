#pragma once
#include <deque>
#include "XG/Api.h"
#include "Eva/EmMath.h"
#include "GE/Device.h"

namespace XG {
namespace Eva {

class EmGeDeviceContext;

enum EmVshConst { };
enum EmVshBool { };
enum EmPshConst { };
enum EmPshBool { };

// Shader constants of one draw context. Member names are GUESSES from the
// exported accessors.
class XGCORE_API EmShaderContext {
public:
    // Bits in m_matrix_dirty.
    enum {
        DIRTY_WORLD_VIEW = 0x1,
        DIRTY_WVP = 0x2,
        DIRTY_LIGHT_PM = 0x4,
        DIRTY_LIGHT_SM = 0x8,
        DIRTY_PROJECTION = 0x10,
    };

    EmShaderContext();
    ~EmShaderContext();

    void ResetContext(unsigned int width, unsigned int height);
    void CopyContext(const EmShaderContext& other);
    void SetGeDeviceContext(EmGeDeviceContext* context);
    void ApplyInitialShaderParameter();

    void SetVertexShaderConstantF(EmVshConst reg, const float* data, unsigned int count);
    void SetVertexShaderConstantB(EmVshBool reg, const int* data, unsigned int count);
    void SetPixelShaderConstantF(EmPshConst reg, const float* data, unsigned int count);
    void SetPixelShaderConstantB(EmPshBool reg, const int* data, unsigned int count);

    void SetWorldMatrix(const EmMatrix& m);
    void GetWorldMatrix(EmMatrix& m) const;
    void SetViewMatrix(const EmMatrix& m);
    void GetViewMatrix(EmMatrix& m) const;
    void SetProjectionMatrix(const EmMatrix& m);
    void GetProjectionMatrix(EmMatrix& m) const;
    void SetWorldMatrixPrev(const EmMatrix& m);
    void GetWorldMatrixPrev(EmMatrix& m) const;
    void SetViewMatrixPrev(const EmMatrix& m);
    void GetViewMatrixPrev(EmMatrix& m) const;
    void SetProjectionMatrixPrev(const EmMatrix& m);
    void GetProjectionMatrixPrev(EmMatrix& m) const;
    void GetWorldMatrixTranspose(EmMatrix& m) const;
    void GetWV(EmMatrix& m) const;
    void GetWVTranspose(EmMatrix& m) const;
    void GetWVP(EmMatrix& m) const;
    void GetWVPTranspose(EmMatrix& m) const;
    void GetNearFar(float& near_clip, float& far_clip) const;
    void ApplyMatrixWVP();
    void ApplyMatrixVP();
    void ApplyMatrix2D();
    int PushMatrix(const EmMatrix& m);
    int PopMatrix(EmMatrix& m);

    void SetLightViewMatrix_PM(const EmMatrix& m);
    void GetLightViewMatrix_PM(EmMatrix& m) const;
    void SetLightProjectionMatrix_PM(const EmMatrix& m);
    void GetLightProjectionMatrix_PM(EmMatrix& m) const;
    void SetLightScaleBiasMatrix_PM(float width, float height);
    void GetLightScaleBiasMatrix_PM(EmMatrix& m) const;
    void GetLightVP_PM(EmMatrix& m) const;
    void SetLightViewMatrix_SM(const EmMatrix& m);
    void GetLightViewMatrix_SM(EmMatrix& m) const;
    void SetLightProjectionMatrix_SM(const EmMatrix& m);
    void GetLightProjectionMatrix_SM(EmMatrix& m) const;
    void SetLightScaleBiasMatrix_SM(float width, float height);
    void GetLightScaleBiasMatrix_SM(EmMatrix& m) const;
    void GetLightVP_SM(EmMatrix& m) const;

    void SetLightDirection(int index, const EmVector& v);
    void GetLightDirection(EmVector& v, int index) const;
    void SetLightDiffuseColor(int index, const EmVector& v);
    void GetLightDiffuseColor(EmVector& v, int index) const;
    void SetLightSpecularColor(int index, const EmVector& v);
    void GetLightSpecularColor(EmVector& v, int index) const;
    void SetHemiSphereUpperColor(const EmVector& v);
    void GetHemiSphereUpperColor(EmVector& v) const;
    void SetHemiSphereMiddleColor(const EmVector& v);
    void GetHemiSphereMiddleColor(EmVector& v) const;
    void SetHemiSphereLowerColor(const EmVector& v);
    void GetHemiSphereLowerColor(EmVector& v) const;
    void GetHemiSphereCoeffA(EmVector& v);
    void GetHemiSphereCoeffB(EmVector& v) const;
    void GetHemiSphereCoeffC(EmVector& v) const;
    void ApplyLightVectorParameter();
    void ApplyLightColorParameter();
    void SetLightRimColor(const EmVector& v);
    void GetLightRimColor(EmVector& v) const;
    void SetLightRimColorParam(float a, float b);
    void GetLightRimColorParam(float& a, float& b) const;
    void SetMaterialEdge(int type, float width, const EmVector& color);
    void GetMaterialEdge(int& type, float& width, EmVector& color) const;
    void SetBrushParam(int type, float param, const EmVector& color);
    void GetBrushParam(int& type, float& param, EmVector& color) const;

    void SetFogEnable(int enable, const float* near_dist, const float* far_dist, const EmVector* color,
                      const EmVector* param, int apply);
    void GetFogEnable(int& enable) const;
    void ApplyFogParameter();
    void GetFogInfo(float& near_dist, float& far_dist, EmVector& color, EmVector& param) const;
    void SetHeightFog(float a, float b, float c, float d);
    void GetHeightFogInfo(float& a, float& b, float& c, float& d) const;
    void SetElapsedTime(const EmTuple& t);
    void GetElapsedTime(EmTuple& t) const;
    void SetUserFlagVs(int value, int index);
    void GetUserFlagVs(int& value, int index) const;

    void SetMaterialAnimationColor(const EmColor& c, int index);
    void GetMaterialAnimationColor(EmColor& c, int index) const;
    void SetMaterialAnimationUvOffset(const EmVector& v, int index);
    void GetMaterialAnimationUvOffset(EmVector& v, int index) const;

    void SetFadeColor(const EmVector& a, const EmVector& b, const EmVector& c, float param, int apply);
    void GetFadeColor(EmVector* a, EmVector* b, EmVector* c, float* param) const;
    void ApplyFadeColor();
    void SetShadowMapParameter(float size, float bias, float c, int apply);
    void GetShadowMapParameter(float& a, float& b, float& c, float& d) const;
    void ApplyShadowMapParameter();
    void SetShadowMapColor(const EmColor& color, int apply);
    void GetShadowMapColor(EmColor& c) const;
    void ApplyShadowMapColor();
    void SetLayerShadowParameter(float a, float b, float c, float d, const EmColor& color, int apply);
    void GetLayerShadowParameter(float& a, float& b, float& c, float& d, EmColor& color) const;
    void ApplyLayerShadowParameter();

    int GetSkinningEnable() const;
    void SetSkinningEnable(int enable, int apply);
    void ApplySkinningEnable();
    void SetNearBlurEnable(int enable, int apply);
    void ApplyNearBlurEnable();
    int GetAmbOclEnable() const;
    void GetAmbOclColor(EmVector& v) const;
    void SetAmbOclEnable(int enable, const EmVector* color, int apply);
    void ApplyAmbOclEnable();
    int GetLodViewportEnable() const;
    void GetLodViewport(EmVector& v) const;
    void SetLodViewportEnable(int enable, const EmVector* viewport, int apply);
    void ApplyLodViewportEnable();
    int GetFixProjectionXEnable() const;
    void GetFixProjectionXCenter(EmVector& v) const;
    void SetFixProjectionXEnable(int enable, const EmVector* center, int apply);
    void ApplyFixProjXEnable();
    void SetMrtGlareEnable(int enable, const float* threshold, const EmColor* color, const float* scale, int apply);
    int GetMrtGlareEnable() const;
    void ApplyMrtGlare(int enable);
    int GetMrtDepthEnable() const;
    void SetMrtDepthEnable(int enable, const float* near_dist, const float* far_dist, int apply);
    void ApplyMrtDepth(int enable);
    void SetScreenSize2D(unsigned int width, unsigned int height);
    void GetScreenSize2D(unsigned int& width, unsigned int& height) const;

    EmMatrix m_world;                    // 0x000
    EmMatrix m_view;                     // 0x040
    EmMatrix m_projection;               // 0x080
    EmMatrix m_matrix_2d;                // 0x0c0  SetScreenSize2D
    EmMatrix m_projection_default;       // 0x100  GUESS
    EmMatrix m_world_prev;               // 0x140
    EmMatrix m_view_prev;                // 0x180
    EmMatrix m_projection_prev;          // 0x1c0
    EmVector m_light_direction[4];       // 0x200
    EmVector m_light_diffuse[4];         // 0x240
    EmVector m_light_specular[4];        // 0x280
    EmVector m_hemisphere_upper;         // 0x2c0
    EmVector m_hemisphere_middle;        // 0x2d0
    EmVector m_hemisphere_lower;         // 0x2e0
    mutable EmVector m_hemisphere_coeff[3];  // 0x2f0  GetHemiSphereCoeffA/B/C
    EmVector m_rim_color;                // 0x320
    float m_rim_param[2];                // 0x330
    int m_edge_type;                     // 0x338
    float m_edge_width;                  // 0x33c
    EmVector m_edge_color;               // 0x340
    int m_brush_type;                    // 0x350
    float m_brush_param;                 // 0x354
    EmVector m_brush_color;              // 0x360
    int m_fog_enable;                    // 0x370
    float m_fog_near;                    // 0x374
    float m_fog_far;                     // 0x378
    EmVector m_fog_color;                // 0x380
    EmVector m_fog_param;                // 0x390
    float m_height_fog[4];               // 0x3a0
    EmTuple m_elapsed_time;              // 0x3b0
    int m_user_flag_vs[4];               // 0x3c0
    EmColor m_material_anim_color[4];    // 0x3d0
    EmVector m_material_anim_uv[4];      // 0x410
    EmMatrix m_light_view_pm;            // 0x450
    EmMatrix m_light_projection_pm;      // 0x490
    EmMatrix m_light_scale_bias_pm;      // 0x4d0
    EmMatrix m_light_view_sm;            // 0x510
    EmMatrix m_light_projection_sm;      // 0x550
    EmMatrix m_light_scale_bias_sm;      // 0x590
    EmVector m_fade_color[3];            // 0x5d0  [0].w is the fade parameter
    EmVector m_amb_ocl_color;            // 0x600
    EmVector m_lod_viewport;             // 0x610
    float m_shadow_map_param[4];         // 0x620
    EmColor m_shadow_map_color;          // 0x630
    float m_layer_shadow_param[4];       // 0x640
    EmColor m_layer_shadow_color;        // 0x650
    EmVector m_fix_proj_x_center;        // 0x660
    int m_skinning_enable;               // 0x670
    int m_near_blur_enable;              // 0x674
    int m_amb_ocl_enable;                // 0x678
    int m_fix_proj_x_enable;             // 0x67c
    int m_lod_viewport_enable;           // 0x680
    int m_mrt_glare_enable;              // 0x684
    int m_mrt_depth_enable;              // 0x688
    EmVector m_mrt_glare_param;          // 0x690  colour, w the threshold
    float m_mrt_depth_near;              // 0x6a0
    float m_mrt_depth_far;               // 0x6a4
    unsigned int m_screen_width;         // 0x6a8
    unsigned int m_screen_height;        // 0x6ac
    GE::DeviceBase* m_device;            // 0x6b0
    EmGeDeviceContext* m_ge_device_context;  // 0x6b8
    mutable unsigned int m_matrix_dirty;  // 0x6c0
    mutable unsigned int m_light_dirty;   // 0x6c4
    std::deque<EmMatrix> m_matrix_stack;  // 0x6c8  PushMatrix/PopMatrix
    // Products cached by the getters (m_matrix_dirty).
    mutable EmMatrix m_wv;                // 0x6f0
    mutable EmMatrix m_wvp;               // 0x730
    mutable EmMatrix m_light_vp_pm;       // 0x770
    mutable EmMatrix m_light_vp_sm;       // 0x7b0
    mutable float m_near;                 // 0x7f0  GetNearFar
    mutable float m_far;                  // 0x7f4
};

#ifdef XGCORE_EXPORTS
// Takes over everything but the devices. The game has it on its own at
// 0x180061d20 and expands it in EmDrawContext::CopyContext at 0x18001ad20.
inline void EmShaderContext::CopyContext(const EmShaderContext& other) {
    GE::DeviceBase* device = m_device;
    EmGeDeviceContext* context = m_ge_device_context;
    *this = other;
    m_device = device;
    m_ge_device_context = context;
}
#endif

}  // namespace Eva
}  // namespace XG
