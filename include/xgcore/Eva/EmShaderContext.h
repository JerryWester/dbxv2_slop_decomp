#pragma once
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

    void ResetContext(unsigned int a, unsigned int b);
    void SetGeDeviceContext(EmGeDeviceContext* context);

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
    void GetWVPTranspose(EmMatrix& m) const;
    void ApplyMatrixWVP();

    void SetLightViewMatrix_PM(const EmMatrix& m);
    void GetLightViewMatrix_PM(EmMatrix& m) const;
    void SetLightProjectionMatrix_PM(const EmMatrix& m);
    void GetLightProjectionMatrix_PM(EmMatrix& m) const;
    void GetLightScaleBiasMatrix_PM(EmMatrix& m) const;
    void SetLightViewMatrix_SM(const EmMatrix& m);
    void GetLightViewMatrix_SM(EmMatrix& m) const;
    void SetLightProjectionMatrix_SM(const EmMatrix& m);
    void GetLightProjectionMatrix_SM(EmMatrix& m) const;
    void GetLightScaleBiasMatrix_SM(EmMatrix& m) const;

    void SetLightDirection(int index, const EmVector& v);
    void GetLightDirection(EmVector& v, int index) const;
    void SetLightDiffuseColor(int index, const EmVector& v);
    void GetLightDiffuseColor(EmVector& v, int index) const;
    void SetLightSpecularColor(int index, const EmVector& v);
    void SetHemiSphereUpperColor(const EmVector& v);
    void GetHemiSphereUpperColor(EmVector& v) const;
    void SetHemiSphereMiddleColor(const EmVector& v);
    void GetHemiSphereMiddleColor(EmVector& v) const;
    void SetHemiSphereLowerColor(const EmVector& v);
    void GetHemiSphereLowerColor(EmVector& v) const;
    void SetLightRimColor(const EmVector& v);
    void GetLightRimColor(EmVector& v) const;
    void SetLightRimColorParam(float a, float b);
    void GetLightRimColorParam(float& a, float& b) const;
    void SetMaterialEdge(int type, float width, const EmVector& color);
    void GetMaterialEdge(int& type, float& width, EmVector& color) const;
    void SetBrushParam(int type, float param, const EmVector& color);
    void GetBrushParam(int& type, float& param, EmVector& color) const;

    void GetFogEnable(int& enable) const;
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
    void GetShadowMapParameter(float& a, float& b, float& c, float& d) const;
    void GetShadowMapColor(EmColor& c) const;
    void GetLayerShadowParameter(float& a, float& b, float& c, float& d, EmColor& color) const;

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
    int GetMrtGlareEnable() const;
    int GetMrtDepthEnable() const;
    void SetMrtDepthEnable(int enable, const float* near_dist, const float* far_dist, int apply);
    void ApplyMrtDepth(int enable);
    void SetScreenSize2D(unsigned int width, unsigned int height);
    void GetScreenSize2D(unsigned int& width, unsigned int& height) const;

    EmMatrix m_world;                    // 0x000
    EmMatrix m_view;                     // 0x040
    EmMatrix m_projection;               // 0x080
    EmMatrix m_unk0c0[2];
    EmMatrix m_world_prev;               // 0x140
    EmMatrix m_view_prev;                // 0x180
    EmMatrix m_projection_prev;          // 0x1c0
    EmVector m_light_direction[4];       // 0x200
    EmVector m_light_diffuse[4];         // 0x240
    EmVector m_light_specular[4];        // 0x280
    EmVector m_hemisphere_upper;         // 0x2c0
    EmVector m_hemisphere_middle;        // 0x2d0
    EmVector m_hemisphere_lower;         // 0x2e0
    EmVector m_unk2f0[3];
    EmVector m_rim_color;                // 0x320
    float m_rim_param[2];                // 0x330
    int m_edge_type;                     // 0x338
    float m_edge_width;                  // 0x33c
    EmVector m_edge_color;               // 0x340
    int m_brush_type;                    // 0x350
    float m_brush_param;                 // 0x354
    unsigned char m_unk358[8];
    EmVector m_brush_color;              // 0x360
    int m_fog_enable;                    // 0x370
    float m_fog_near;                    // 0x374
    float m_fog_far;                     // 0x378
    unsigned char m_unk37c[4];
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
    unsigned char m_unk68c[0x14];
    float m_mrt_depth_near;              // 0x6a0
    float m_mrt_depth_far;               // 0x6a4
    unsigned int m_screen_width;         // 0x6a8
    unsigned int m_screen_height;        // 0x6ac
    GE::DeviceBase* m_device;            // 0x6b0
    EmGeDeviceContext* m_ge_device_context;  // 0x6b8
    unsigned int m_matrix_dirty;         // 0x6c0
    unsigned int m_light_dirty;          // 0x6c4
    unsigned char m_unk6c8[0x800 - 0x6c8];
};

}  // namespace Eva
}  // namespace XG
