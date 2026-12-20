#pragma once
#include <stddef.h>
#include "XG/Api.h"
#include "XG/Singleton.h"
#include "Eva/EmMath.h"
#include "Eva/EmDrawContext.h"
#include "Game/Common/SceneParts.h"
#include "Game/Common/CommonSceneShadow.h"

namespace XG {
namespace RenderPass {
class IRenderingFunctor {
public:
    virtual ~IRenderingFunctor() {}
    virtual void Render(Eva::EmDrawContext* context, unsigned int pass) = 0;
};
}  // namespace RenderPass
namespace Game {
namespace Common {

struct ShadowParam;  // CommonSceneShadow.h

// Parameter structs. Sizes come from the copy code in Scene's accessors;
// member names are GUESSES unless noted.
struct FilterParam { float v[4]; };
struct ShimmerDOFParam { int enable; float v; };  // an int: copied with mov rax
struct SoftParticleParam { int enable; float v[2]; };
struct DfdAaParam {
    DfdAaParam() : enable(0), v0(0.0f), v1(0.0f), v2(0.0f), v3(0.0f) {}
    int enable;
    float v0, v1, v2, v3;  // GUESS: the depth-of-field auto adjustment values, not named yet
};
// GUESS: names. GameRenderPass asks for it with num 1 and a vertical line.
struct ScreenDivisionParam {
    unsigned int num;  // screens
    float angle;       // of the dividing line, in radians
};
struct CharaSubBufferDrawLegacyParam { int v[3]; };
struct CharaSubBufferDrawParam {
    // Offset evidence: applyCharaSubBufferDrawStatueParam (0x18003f5a0) uploads
    // +0x10 to PS const 0x63 and +0x00 to PS const 0x64.
    struct Statue {
        Eva::EmVector unk00;  // 0x00
        Eva::EmVector unk10;  // 0x10
    };
};
struct EffectEdgeCommonParam { float v[8]; };
struct EffectEdgeParam { int type; float v[5]; };
struct FarBgParam { int enable; float v[9]; };
// The edge drawn around characters on the HUD. GUESS: field names. The
// defaults are the ones the sub scene procedures construct it with before
// Scene::GetHUDCharaEdge overwrites it. 0xb0 bytes, as in the scene parameters.
struct HUDCharaEdgeParam {
    HUDCharaEdgeParam()
        : enable(0), mode(0), unk08(3.0f), unk0c(6.0f), unk10(5.0f), unk14(50.0f),
          color(0.698f, 1.0f, 0.292f, 1.0f) {
        for (int i = 0; i < 32; ++i) flags[i] = 0;
    }

    int enable;           // 0x00 mode 0: draw the edge when set
    int mode;             // 0x04
    float unk08;
    float unk0c;
    float unk10;
    float unk14;
    Eva::EmVector color;  // 0x20
    int flags[32];        // 0x30 mode 1: draw the edge when any is set
};

struct FogParam { Eva::EmVector v[4]; };
struct HeightFogParam { Eva::EmVector v[4]; };
struct GlareParam { Eva::EmVector v[3]; };

// Direction of one light, kept per parameter set. 0x30 bytes.
struct SceneLightDir {
    Eva::EmVector direction;  // 0x00
    Eva::EmVector rot_dir;    // 0x10
    Eva::EmVector unk20;
};

// Current and previous camera of one view (main or dev).
struct SceneCamera {
    Eva::EmCamera* camera;       // 0x00
    Eva::EmCamera* prev_camera;  // 0x08
    void* unk10;

    // Copies the view settings of src into dst. NAME GUESSED (unnamed in the
    // symbol map; sub_18003f700).
    void copy(Eva::EmCamera* dst, const Eva::EmCamera* src);
};

// One parameter set (the scene keeps two and switches with
// ChangeSceneParameter). 0x430 bytes.
struct SceneParameters {
    Eva::EmVector amb_ocl_color;            // 0x000
    SceneLightDir light_dirs[3];            // 0x010  [2] is the BG light
    Eva::EmVector vfx_light_dir;            // 0x0a0
    Eva::EmVector vfx_light_rot_dir;        // 0x0b0
    Eva::EmVector diffuse_vfx;              // 0x0c0
    Eva::EmLight* lights[3];                // 0x0d0  [2] is the BG light
    FogParam fog;                           // 0x0f0
    HeightFogParam height_fog;              // 0x130
    ShadowParam shadow_param;               // 0x170 (MakeLightMatrix 0x18003c290 -> ApplyShadowParam, SetShadowParameter 0x18003eb60 -> +0x1b4/+0x1b8)
    SceneCamera main_camera;                // 0x200
    SceneCamera dev_camera;                 // 0x218
    int screen_division_dirty;              // 0x230 GUESS
    unsigned char unk234[0xc];
    GlareParam glare;                       // 0x240
    GlareParam glare_vfx;                   // 0x270
    Eva::EmColor glare_chara;               // 0x2a0
    DfdAaParam dfd_auto_adjustment;         // 0x2b0
    int bg_fill_enabled;                    // 0x2c4
    unsigned char unk2c8[0x88];
    unsigned char hud_chara_edge[0xb0];     // 0x350 HUDCharaEdgeParam
    ShimmerDOFParam shimmer_dof;            // 0x400
    FilterParam filter;                     // 0x408
    SoftParticleParam soft_particle;        // 0x418
    unsigned char unk424[0xc];
};

// A callback the game installs to add an object to the shadow casters.
// GUESS: what the argument is (an opaque object pointer).
RENDERPASS_API void SetProcAddShadowObject(void (*proc)(void*));
RENDERPASS_API void* GetProcAddShadowObject();
RENDERPASS_API void ResetProcAddShadowObject();
RENDERPASS_API void CallProcAddShadowObject(void* object);

class RENDERPASS_API Scene : public Singleton<Scene> {
public:
    enum SmallSceneType { };
    enum LargeSceneType { };
    enum GlareTarget {
        GLARE_TARGET_NONE = 0,
        GLARE_TARGET_VFX = 1,
    };
    struct InitConfig { int flags; };

    void Initialize(const InitConfig& config);
    void Initialize();
    void Finalize();
    void Start();
    void ReleaseResource();
    void Render(Eva::EmDrawContext* context, unsigned int pass);
    void UpdateSystemTime(float delta);
    void UpdateInteractionViewMatrix();

    void SetRenderingFunctor(RenderPass::IRenderingFunctor* functor, int param);
    void SetLightIndex(int index);
    void EnableUpdateLightUI(int enable);
    int IsUpdateLightUI() const;
    void EnableDispLightDir(int index, int enable);
    int IsDispLightDir(int index) const;
    const Eva::EmVector& GetClearColor() const;

    void SetEnvMap(Eva::EmTextureContainer* env_map);
    const Eva::EmTextureContainer* GetEnvMap() const;
    void EnablePrevCamera(int enable);
    int IsPrevCameraEnabled() const;
    void EnablePrevCameraManaging(int enable);
    int IsPrevCameraManaged() const;

    void SetEffectEdgeCommonParam(const EffectEdgeCommonParam& param);
    void GetEffectEdgeCommonParam(EffectEdgeCommonParam& param) const;
    void SetEffectEdgeParam(unsigned int index, const EffectEdgeParam& param);
    void GetEffectEdgeParam(unsigned int index, EffectEdgeParam& param) const;
    void EnableEffectEdge(unsigned int index, int enable);
    int IsEffectEdgeEnabled(unsigned int index);
    int IsEffectEdgeEnabled();
    void AssignEffectEdge(unsigned int index, unsigned int param);

    void AssignCharaSubBufferDrawParam(unsigned int index, unsigned int param);
    unsigned int GetCharaSubBufferDrawAssignment(unsigned int index) const;
    void SetCharaSubBufferDrawLegacy(const CharaSubBufferDrawLegacyParam& param);
    void GetCharaSubBufferDrawLegacy(CharaSubBufferDrawLegacyParam& param) const;

    void SetBgTransparent(int enable);
    int IsBgTransparentEnabled() const;
    void SetFarBg(const FarBgParam& param);
    void GetFarBg(FarBgParam& param) const;
    int IsFarBgEnabled() const;
    void SetSmallSceneType(SmallSceneType type);
    SmallSceneType GetSmallSceneType() const;
    int IsSmallSceneEnabled() const;
    void SetLargeSceneType(LargeSceneType type);
    LargeSceneType GetLargeSceneType() const;
    int IsLargeSceneEnabled() const;
    void EnableLargeSceneTexture(int enable);
    int IsLargeSceneTextureEnabled() const;
    void EnableCastShadowMap(int enable);
    int IsCastShadowMap() const;
    int IsCharaSubBufferDraw() const;
    void GetHUDCharaEdge(HUDCharaEdgeParam& param) const;
    void EnableCastReflectMap(int enable);
    int IsCastReflectMap() const;
    void EnableCastRefractMap(int enable);
    int IsCastRefractMap() const;
    void EnableCastVelocityMap(int enable);
    int IsCastVelocityMap() const;
    void EnableFrustumCulling(int enable);
    int IsFrustumCulling() const;
    void SetProjectionOffset(float x, float y);
    void GetProjectionOffset(float& x, float& y) const;
    void EnableNotDrawFog(int enable);

    GrassActionManager& GetGrassActionManager();
    int SetResourceGrassAction(const void** resources, unsigned int num);
    int SetResourceLighting(const void* resource, unsigned int size);
    int IsValidEnvToonTextureId(const int& id) const;
    int ApplyEnvToonTexture(Eva::EmDrawContext* context);
    int IsValidNoiseTextureId(const int& id) const;
    void EnableEnvToon(int enable);
    int IsEnvToonEnabled() const;
    void GetEnvToonTextureId(int& id) const;
    void SetScreenDivision(const ScreenDivisionParam& param);
    void GetScreenDivision(ScreenDivisionParam& param) const;
    unsigned int GetSceneParameterId() const;
    void ChangeSceneParameter(const unsigned int& id);
    void ApplySystemTimeShaderConstant(Eva::EmDrawContext* context);
    void ApplyCharaEdgeParam(Eva::EmDrawContext* context, unsigned int a, unsigned int b, unsigned int c);

    void SetAmbOclColor(const Eva::EmVector& color);
    void GetBGLightRotDir(Eva::EmVector& dir) const;
    Eva::EmVector GetLightDirection(int index);
    Eva::EmVector GetLightRotDir(int index);
    Eva::EmVector GetVFXLightRotDir() const;
    void SetFog(const FogParam& param);
    void GetFog(FogParam& param) const;
    void SetHeightFog(const HeightFogParam& param);
    void GetHeightFog(HeightFogParam& param) const;
    void SetGlare(const GlareParam& param);
    void GetGlare(GlareParam& param) const;
    void SetGlareVFX(const GlareParam& param);
    void GetGlareVFX(GlareParam& param) const;
    void SetMainCamera(const Eva::EmCamera* camera);
    void UpdateCamera();
    void PreRender();
    void PreRenderMain();
    void GetShadowParam(ShadowParam& param) const;
    void SetMainPrevCamera(const Eva::EmCamera* camera);
    void SetDevCamera(const Eva::EmCamera* camera);
    void SetDevPrevCamera(const Eva::EmCamera* camera);
    void SetUniqueCameraWorldPositionVS(Eva::EmDrawContext* context, Eva::EmVshConst reg, const Eva::EmVector& position) const;
    void SetUniqueCameraWorldPositionVS(Eva::EmDrawContext* context, Eva::EmVshConst reg, const Eva::EmMatrix& view) const;
    void SetMainCameraWorldPositionVS(Eva::EmDrawContext* context, Eva::EmVshConst reg) const;
    void SetShadowParameter(int index);
    int IsInitCompleted() const;
    int SetResourceEnvToon(int& out_id, const void* data, unsigned int size);
    int SetResourceOffEnvToon(const void* data, unsigned int size);
    int SetResrouceNoise(int& out_id, const void* data, unsigned int size);
    void OverrideDfdAutoAdjustment(Eva::EmDrawContext* context, const DfdAaParam& param);
    void ResetRenderingFunctor();
    int SetEnvToonTextureId(const int& id);
    Eva::EmVector GetVFXLightDir() const;
    void SetDiffuseVFX(const Eva::EmVector& color);
    void GetDiffuseVFX(Eva::EmVector& color) const;
    void SetLightDir(int index, float x, float y, float z);
    void SetBGLightDir(float x, float y, float z);
    void SetLightRotDir(int index, float pitch, float yaw);
    void SetBGLightRotDir(float pitch, float yaw);
    Eva::EmLight* GetLight(int index);
    Eva::EmLight* GetBGLight();
    const Eva::EmCamera* GetMainCamera() const;
    const Eva::EmCamera* GetMainPrevCamera() const;
    const Eva::EmCamera* GetDevCamera() const;
    const Eva::EmCamera* GetDevPrevCamera() const;
    void SetGlareChara(const Eva::EmColor& color);
    void GetGlareChara(Eva::EmColor& color) const;
    void SetDfdAutoAdjustment(const DfdAaParam& param);
    void GetDfdAutoAdjustment(DfdAaParam& param) const;
    int IsBgFillEnabled() const;
    void SetShimmerDof(const ShimmerDOFParam& param);
    void GetShimmerDof(ShimmerDOFParam& param) const;
    void SetFilter(const FilterParam& param);
    void GetFilter(FilterParam& param) const;
    void SetSoftParticle(const SoftParticleParam& param);
    void GetSoftParticle(SoftParticleParam& param) const;
    void SetMrtGlare(Eva::EmDrawContext* context, GlareTarget target);

private:
    void applyCharaSubBufferDrawStatueParam(const CharaSubBufferDrawParam::Statue& param, Eva::EmDrawContext* context);
    void applyDfdAutoAdjustment(Eva::EmDrawContext* context, const DfdAaParam& param);
    SceneParameters& getSceneParameter() { return m_scene_parameters[m_scene_parameter_id]; }
    const SceneParameters& getSceneParameter() const { return m_scene_parameters[m_scene_parameter_id]; }

public:
    unsigned char m_unk008[0x8];
    RenderPass::IRenderingFunctor* m_rendering_functor;     // 0x010
    int m_rendering_functor_owned;                          // 0x018
    unsigned char m_unk01c[0x4];
    Eva::EmVector m_clear_color;                            // 0x020
    int m_light_index;                                      // 0x030
    int m_update_light_ui;                                  // 0x034
    int m_disp_light_dir[2];                                // 0x038
    unsigned char m_unk040[0x3a0];
    Eva::EmTextureContainer* m_env_map;                     // 0x3e0
    float m_system_time;                                    // 0x3e8
    int m_prev_camera_enabled;                              // 0x3ec
    int m_prev_camera_managed;                              // 0x3f0
    EffectEdgeCommonParam m_effect_edge_common;             // 0x3f4
    EffectEdgeParam m_effect_edge_params[32];               // 0x414
    struct EffectEdge {
        int enabled;
        unsigned int param;
    } m_effect_edges[32];                                   // 0x714
    unsigned char m_unk814[0x120c];
    unsigned int m_chara_sub_buffer_assignments[32];        // 0x1a20
    CharaSubBufferDrawLegacyParam m_chara_sub_buffer_legacy; // 0x1aa0
    int m_bg_transparent;                                   // 0x1aac
    FarBgParam m_far_bg;                                    // 0x1ab0
    unsigned char m_unk1ad8[0x4];
    SmallSceneType m_small_scene_type;                      // 0x1adc
    LargeSceneType m_large_scene_type;                      // 0x1ae0
    int m_large_scene_texture;                              // 0x1ae4
    unsigned char m_unk1ae8[0x4];
    int m_cast_shadow_map;                                  // 0x1aec
    int m_cast_reflect_map;                                 // 0x1af0
    int m_cast_refract_map;                                 // 0x1af4
    int m_cast_velocity_map;                                // 0x1af8
    int m_frustum_culling;                                  // 0x1afc
    unsigned char m_unk1b00[0xc];
    float m_projection_offset_x;                            // 0x1b0c
    float m_projection_offset_y;                            // 0x1b10
    int m_not_draw_fog;                                     // 0x1b14
    unsigned char m_unk1b18[0x8];
    GrassActionManager m_grass_action;                      // 0x1b20
    SceneEnvToonManager m_env_toon;                         // 0x2080
    int m_env_toon_enabled;                                 // 0x20f8
    int m_env_toon_texture_id;                              // 0x20fc
    int m_unlit_env_toon_created;                           // 0x2100 (SetResourceOffEnvToon 0x18003e850, IsInitCompleted 0x18003c180)
    unsigned char m_unk2104[0x4];
    SceneNoiseManager m_noise;                              // 0x2108
    int m_noise_texture_id;                                 // 0x2178
    ScreenDivisionParam m_screen_division;                  // 0x217c
    unsigned int m_scene_parameter_id;                      // 0x2184
    SceneParameters m_scene_parameters[2];                  // 0x2190
};

#define XG_CHECK_OFFSET(T, m, off) static_assert(offsetof(T, m) == off, #m)
XG_CHECK_OFFSET(SceneParameters, lights, 0xd0);
XG_CHECK_OFFSET(SceneParameters, fog, 0xf0);
XG_CHECK_OFFSET(SceneParameters, shadow_param, 0x170);
XG_CHECK_OFFSET(SceneParameters, main_camera, 0x200);
XG_CHECK_OFFSET(SceneParameters, dev_camera, 0x218);
XG_CHECK_OFFSET(SceneParameters, screen_division_dirty, 0x230);
XG_CHECK_OFFSET(SceneParameters, glare, 0x240);
XG_CHECK_OFFSET(SceneParameters, glare_chara, 0x2a0);
XG_CHECK_OFFSET(SceneParameters, bg_fill_enabled, 0x2c4);
XG_CHECK_OFFSET(SceneParameters, shimmer_dof, 0x400);
XG_CHECK_OFFSET(SceneParameters, soft_particle, 0x418);
static_assert(sizeof(SceneParameters) == 0x430, "SceneParameters");
XG_CHECK_OFFSET(Scene, m_rendering_functor, 0x10);
XG_CHECK_OFFSET(Scene, m_clear_color, 0x20);
XG_CHECK_OFFSET(Scene, m_env_map, 0x3e0);
XG_CHECK_OFFSET(Scene, m_effect_edge_params, 0x414);
XG_CHECK_OFFSET(Scene, m_effect_edges, 0x714);
XG_CHECK_OFFSET(Scene, m_chara_sub_buffer_assignments, 0x1a20);
XG_CHECK_OFFSET(Scene, m_far_bg, 0x1ab0);
XG_CHECK_OFFSET(Scene, m_small_scene_type, 0x1adc);
XG_CHECK_OFFSET(Scene, m_cast_shadow_map, 0x1aec);
XG_CHECK_OFFSET(Scene, m_projection_offset_x, 0x1b0c);
XG_CHECK_OFFSET(Scene, m_grass_action, 0x1b20);
XG_CHECK_OFFSET(Scene, m_env_toon, 0x2080);
XG_CHECK_OFFSET(Scene, m_noise, 0x2108);
XG_CHECK_OFFSET(Scene, m_screen_division, 0x217c);
XG_CHECK_OFFSET(Scene, m_scene_parameters, 0x2190);

}  // namespace Common
}  // namespace Game
}  // namespace XG
