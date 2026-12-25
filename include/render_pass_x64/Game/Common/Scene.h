#pragma once
#include <stddef.h>
#include <string.h>
#include "XG/Api.h"
#include "XG/Singleton.h"
#include "Eva/EmMath.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmSprite.h"
#include "Eva/EmCamera.h"
#include "Game/Common/SceneParts.h"
#include "Game/Common/CommonSceneShadow.h"
#include "Game/Common/SamplerManager.h"

namespace XG {
class SingletonObjList;
namespace PostFx {
struct PostFxState_Yebis;
}  // namespace PostFx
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
struct FilterParam {
    FilterParam() {
        v[0] = 0.0f;
        v[1] = 0.0f;
        v[2] = 0.0f;
        v[3] = 1.0f;
    }
    float v[4];
};
// Offset evidence: SetFullScreenBlur (0x18003e150) reads int enable at +0x00 and float strength at +0x04.
struct FullScreenBlurParam {
    int enable;      // 0x00
    float strength;  // 0x04
};
struct ShimmerDOFParam {
    ShimmerDOFParam() : enable(0), v(0.0f) {}
    int enable;
    float v;
};  // an int: copied with mov rax
struct SoftParticleParam {
    SoftParticleParam() : enable(0), range(1.0f), unk08(0.0f) {}
    int enable;
    float range;  // GUESS
    float unk08;
};
struct DfdAaParam {
    DfdAaParam() : enable(0), v0(0.0f), v1(0.0f), v2(0.0f), v3(0.0f) {}
    int enable;
    float v0, v1, v2, v3;  // GUESS: the depth-of-field auto adjustment values, not named yet
};
// GUESS: names. GameRenderPass asks for it with num 1 and a vertical line.
struct ScreenDivisionParam {
    ScreenDivisionParam() : num(1), angle(1.57079637f) {}
    ScreenDivisionParam(unsigned int num_, float angle_) : num(num_), angle(angle_) {}
    unsigned int num;  // screens
    float angle;       // of the dividing line, in radians
};
struct CharaSubBufferDrawLegacyParam {
    CharaSubBufferDrawLegacyParam() : mode(0), blend(1.0f), unk08(0.0f) {}
    int mode;     // 0x00 GUESS: the edge line task draws with technique 0x76 (0) or 0x77 (1)
    float blend;  // 0x04 GUESS
    float unk08;
};
struct CharaSubBufferDrawParam {
    enum DrawType {
        DRAW_TYPE_NONE = 0,
    };
    enum BackType {
        BACK_TYPE_NONE = 0,
    };
    // Offset evidence: ApplyCharaSubBufferDrawFigureDefaultParam (0x180039bc0) initializes
    // 0x20 bytes from {1.1f, 0.2f, 0.8f, 0.1f} and {8.0f, 0.4f, 1.0f, 0.6f}.
    // The empty constructors show in DBXV2: a local parameter block has no stack
    // cookie there, which the compiler adds for plain structs without pointers.
    struct Figure {
        Figure() {}
        void SetDefault() {  // GUESS: name
            f0 = 1.1f;
            f1 = 0.2f;
            f2 = 0.8f;
            f3 = 0.1f;
            f4 = 8.0f;
            f5 = 0.4f;
            f6 = 1.0f;
            f7 = 0.6f;
        }
        float f0, f1, f2, f3;  // 0x00
        float f4, f5, f6, f7;  // 0x10
    };
    // Offset evidence: applyCharaSubBufferDrawStatueParam (0x18003f5a0) uploads
    // +0x10 to PS const 0x63 and +0x00 to PS const 0x64.
    struct Statue {
        Statue() {}
        // The clearing is inferred: its stores are overwritten and leave no
        // code, but without it the functions that read a sub buffer use other
        // registers than retail. GUESS: name.
        void SetDefault() {
            memset(this, 0, sizeof(*this));
            unk00.Set(0.0f, 0.0f, 0.0f, 0.0f);
            unk10.Set(0.0f, 0.0f, 0.0f, 0.0f);
        }
        Eva::EmColor unk00;  // 0x00
        Eva::EmColor unk10;  // 0x10
    };

    struct __declspec(align(16)) Float3 {
        Float3() {}
        Float3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
        float x, y, z;
    };

    // The stores of the constructor (0x180038130) show this order.
    CharaSubBufferDrawParam() : draw_type(0), back_type(BACK_TYPE_NONE), unk20(0.0f, 0.0f, 1.0f) {
        unk10.Set(1.0f, 1.0f, 1.0f, 1.0f);
        unk30.Set(1.0f, 1.0f, 1.0f, 1.0f);
        unk40.Set(1.0f, 0.0f, 0.0f, 1.0f);
        figure.SetDefault();
        statue.SetDefault();
    }

    // Offset evidence: Scene::m_chara_sub_buffer_params[32] at +0x820..0x1a20 (0x90 stride),
    // ApplyCharaSubBufferDrawParam (0x180039bf0), IsCharaSubBufferDrawBack (0x18003be60),
    // IsCharaSubBufferDrawType (0x18003bf40).
    unsigned int draw_type;   // 0x00
    BackType back_type;       // 0x04
    Eva::EmColor unk10;       // 0x10 (PS const 0x62)
    Float3 unk20;             // 0x20 (PS const 0x76 xyz, w=1.0f)
    Eva::EmColor unk30;       // 0x30 (PS const 0x77)
    Eva::EmColor unk40;       // 0x40 (PS const 0x78)
    Figure figure;            // 0x50
    Statue statue;            // 0x70
};
// GUESS: names. The defaults are the ones the low resolution edge task
// (0x180035820) constructs before GetEffectEdgeCommonParam.
struct EffectEdgeCommonParam {
    EffectEdgeCommonParam()
        : unk00(0), offset0_x(4.0f), offset0_y(4.0f), offset1_x(1.0f), offset1_y(1.0f), unk14(1.0f), unk18(0.0f),
          unk1c(10.0f) {}
    int unk00;
    float offset0_x;  // 0x04 in pixels
    float offset0_y;
    float offset1_x;
    float offset1_y;
    float unk14;
    float unk18;
    float unk1c;
};
struct EffectEdgeParam {
    EffectEdgeParam() : type(0), unk04(0) {
        v[0] = 10.0f;
        v[1] = 1000.0f;
        v[2] = 1.0f;
        v[3] = 0.0f;
    }
    int type;
    int unk04;
    union {
        float v[4];
        struct { float v0, v1, v2, v3; };
    };
};
// GUESS: names. The far background has its own projection; the defaults are
// the ones its tasks (0x18002f010, 0x180032750) construct it with.
struct FarBgParam {
    FarBgParam()
        : enable(0), projection_enable(0), fov_y(45.0f), aspect(1.7777999639511108f), near_clip(1000.0f),
          far_clip(40000.0f), merge_enable(0), unk1c(0.9999960064888f), unk20(1.0f), unk24(0.9583299160003662f) {}
    int enable;             // 0x00
    int projection_enable;  // 0x04
    float fov_y;            // 0x08
    float aspect;           // 0x0c
    float near_clip;        // 0x10
    float far_clip;         // 0x14
    int merge_enable;       // 0x18
    float unk1c;
    float unk20;
    float unk24;
};
// Offset evidence: GetBgFill/SetBgFill (0x18003a7c0/0x18003da90) copy 16 dwords at SceneParameters+0x2c4;
// GetBgFillPe/SetBgFillPe (0x18003a880/0x18003db50) copy 16 dwords at SceneParameters+0x304;
// ApplyBgFillPeParam (0x1800398a0) constructs default fields; applyBgFillParam (0x18003f130) reads
// blend_mode (+0x08), mode (+0x04), 8 floats (+0x10..+0x2c), and 4 BGRA32 colors (+0x30..+0x3c).
struct BgFillParam {
    // The order of the stores in the constructor of SceneParameters shows this order.
    BgFillParam() {
        enable = 0;
        mode = 0;
        blend_mode = 1;
        f10 = -1.0f;
        f14 = -1.0f;
        f18 = -9999.0f;
        f1c = -9999.0f;
        f20 = -1.0f;
        f24 = -1.0f;
        f28 = 1.0f;
        f2c = 1.0f;
        unk0c = 0;
        color0.value = 0xffffffff;
        color1.value = 0;
        color2.value = 0xffffffff;
        color3.value = 0;
    }
    int enable;           // 0x00
    int mode;             // 0x04
    int blend_mode;       // 0x08
    int unk0c;            // 0x0c
    float f10;            // 0x10
    float f14;            // 0x14
    float f18;            // 0x18
    float f1c;            // 0x1c
    float f20;            // 0x20
    float f24;            // 0x24
    float f28;            // 0x28
    float f2c;            // 0x2c
    Eva::EmColor32 color0;  // 0x30
    Eva::EmColor32 color1;  // 0x34
    Eva::EmColor32 color2;  // 0x38
    Eva::EmColor32 color3;  // 0x3c
};
// The edge drawn around characters on the HUD. GUESS: field names. The
// defaults are the ones the sub scene procedures construct it with before
// Scene::GetHUDCharaEdge overwrites it. 0xb0 bytes, as in the scene parameters.
struct HUDCharaEdgeParam {
    HUDCharaEdgeParam()
        : enable(0), mode(0), unk08(3.0f), unk0c(6.0f), unk10(5.0f), unk14(50.0f) {
        color.Set(0.698f, 1.0f, 0.292f, 1.0f);
        for (int i = 0; i < 32; ++i) flags[i] = 0;
    }
    HUDCharaEdgeParam& operator=(const HUDCharaEdgeParam& rhs);

    int enable;           // 0x00 mode 0: draw the edge when set
    int mode;             // 0x04
    float unk08;
    float unk0c;
    float unk10;
    float unk14;
    Eva::EmColor color;   // 0x20
    int flags[32];        // 0x30 mode 1: draw the edge when any is set
};

// GUESS: names. The defaults are those of the constructor of SceneParameters.
struct FogParam {
    FogParam() : enable(0), color(Eva::EmMathConst::vOne), unk20(Eva::EmMathConst::vZero), near_z(10.0f), far_z(1000.0f) {}
    int enable;           // 0x00
    Eva::EmVector color;  // 0x10
    Eva::EmVector unk20;
    float near_z;         // 0x30
    float far_z;          // 0x34
};
struct HeightFogParam {
    HeightFogParam()
        : enable(0), unk04(0), range{-999.0f, -1000.0f, 10.0f, 1000.0f},
          color(Eva::EmMathConst::vOne), unk30(Eva::EmMathConst::vZero) {}
    int enable;           // 0x00
    int unk04;
    // GUESS: an array, the stack frame of SceneShaderParam::Apply shows one in
    // its scoped locals. Two unnamed heights, near, far.
    float range[4];       // 0x08
    Eva::EmVector color;  // 0x20
    Eva::EmVector unk30;
};
// The three values SetMrtGlare hands to EmShaderContext::SetMrtGlareEnable.
struct GlareParam {
    GlareParam() : unk00(1.0f), unk20(1.0f) { color.Set(1.0f, 1.0f, 1.0f, 1.0f); }
    float unk00;         // 0x00
    Eva::EmColor color;  // 0x10
    float unk20;         // 0x20
};

// Direction of one light, kept per parameter set. 0x30 bytes.
struct SceneLightDir {
    SceneLightDir()
        : direction(-Eva::EmMathConst::vY), rot_dir(Eva::EmMathConst::vZero), unk20(Eva::EmMathConst::vOne) {}
    Eva::EmVector direction;  // 0x00
    Eva::EmVector rot_dir;    // 0x10
    Eva::EmVector unk20;
};

// The cameras of one view (main or dev). They belong to this object.
struct SceneCamera {
    SceneCamera() : camera(nullptr), prev_camera(nullptr), unk10(nullptr) {
        int flags = 1;
        camera = Eva::EmCamera::Instantiate(nullptr, -1, nullptr, &flags);
        prev_camera = Eva::EmCamera::Instantiate(nullptr, -1, nullptr, &flags);
        unk10 = Eva::EmCamera::Instantiate(nullptr, -1, nullptr, &flags);
    }
    ~SceneCamera() {
        if (camera) {
            camera->Uninstantiate();
            camera = nullptr;
        }
        if (prev_camera) {
            prev_camera->Uninstantiate();
            prev_camera = nullptr;
        }
        if (unk10) {
            unk10->Uninstantiate();
            unk10 = nullptr;
        }
    }

    Eva::EmCamera* camera;       // 0x00
    Eva::EmCamera* prev_camera;  // 0x08
    Eva::EmCamera* unk10;

    // Copies the view settings of src into dst. NAME GUESSED (unnamed in the
    // symbol map; sub_18003f700).
    void copy(Eva::EmCamera* dst, const Eva::EmCamera* src);
};

// One parameter set (the scene keeps two and switches with
// ChangeSceneParameter). 0x430 bytes.
struct SceneParameters {
    SceneParameters()
        : amb_ocl_color(Eva::EmMathConst::vOne), bg_light(nullptr),
          screen_division_dirty(0) {
        memset(lights, 0, sizeof(lights));
    }

    Eva::EmVector amb_ocl_color;            // 0x000
    SceneLightDir light_dirs[2];            // 0x010
    SceneLightDir bg_light_dir;             // 0x070
    SceneLightDir vfx_light;                // 0x0a0  unk20 is the diffuse colour
    Eva::EmLight* lights[2];                // 0x0d0
    Eva::EmLight* bg_light;                 // 0x0e0
    FogParam fog;                           // 0x0f0
    HeightFogParam height_fog;              // 0x130
    ShadowParam shadow_param;               // 0x170 (MakeLightMatrix 0x18003c290 -> ApplyShadowParam, SetShadowParameter 0x18003eb60 -> +0x1b4/+0x1b8)
    SceneCamera main_camera;                // 0x200
    SceneCamera dev_camera;                 // 0x218
    int screen_division_dirty;              // 0x230 GUESS
    GlareParam glare;                       // 0x240
    GlareParam glare_vfx;                   // 0x270
    Eva::EmColor glare_chara;               // 0x2a0
    DfdAaParam dfd_auto_adjustment;         // 0x2b0
    BgFillParam bg_fill;                    // 0x2c4 (Get/Set/ApplyBgFill 0x18003a7c0/0x18003da90/0x180039800)
    BgFillParam bg_fill_pe;                 // 0x304 (Get/SetBgFillPe 0x18003a880/0x18003db50)
    HUDCharaEdgeParam hud_chara_edge;       // 0x350 (Set/Get/IsHUDCharaEdge 0x18003e2b0/0x18003aee0/0x18003c120 -> 0x180039570)
    ShimmerDOFParam shimmer_dof;            // 0x400
    FilterParam filter;                     // 0x408
    SoftParticleParam soft_particle;        // 0x418
};

// A callback the game installs to add an object to the shadow casters.
// GUESS: what the argument is (an opaque object pointer).
RENDERPASS_API void SetProcAddShadowObject(void (*proc)(void*));
RENDERPASS_API void* GetProcAddShadowObject();
RENDERPASS_API void ResetProcAddShadowObject();
RENDERPASS_API void CallProcAddShadowObject(void* object);

class SceneLayoutFixer {
public:
    virtual ~SceneLayoutFixer() {}
};

class RENDERPASS_API Scene : public Singleton<Scene>, public SceneLayoutFixer {
public:
    Scene();
    virtual ~Scene();

    enum SmallSceneType { };
    enum LargeSceneType { };
    enum CharaSubBufferDrawType { };
    enum GlareTarget {
        GLARE_TARGET_NONE = 0,
        GLARE_TARGET_VFX = 1,
    };
    struct InitConfig { int flags; };

    void Initialize(const InitConfig& config);
    void Initialize();
    void Finalize();
    void FinalizeLight();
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
    void ResetEffectEdgeParam();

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
    void SetHUDCharaEdge(const HUDCharaEdgeParam& param);
    void GetHUDCharaEdge(HUDCharaEdgeParam& param) const;
    int IsHUDCharaEdge() const;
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
    void ApplyCharaSubBufferDrawFigureDefaultParam(Eva::EmDrawContext* context);
    void ApplyCharaSubBufferDrawParam(unsigned int index, Eva::EmDrawContext* context);
    void GetCharaSubBufferDraw(unsigned int index, CharaSubBufferDrawParam& param) const;
    void SetCharaSubBufferDraw(unsigned int index, const CharaSubBufferDrawParam& param);
    void ResetCharaSubBufferDraw();
    void GetCharaSubBufferDrawType(const CharaSubBufferDrawParam& param, CharaSubBufferDrawType& type) const;
    void GetCharaSubBufferDrawType(unsigned int index, CharaSubBufferDrawType& type) const;
    void SetCharaSubBufferDrawType(CharaSubBufferDrawParam& param, CharaSubBufferDrawType type) const;
    void SetCharaSubBufferDrawType(unsigned int index, CharaSubBufferDrawType type);
    int IsCharaSubBufferDrawBack(unsigned int index, CharaSubBufferDrawParam::BackType type) const;
    int IsCharaSubBufferDrawBack(CharaSubBufferDrawParam::BackType type) const;
    int IsCharaSubBufferDrawType(unsigned int index, CharaSubBufferDrawParam::DrawType type) const;
    int IsCharaSubBufferDrawType(CharaSubBufferDrawParam::DrawType type) const;

    void SetClearColor(const Eva::EmVector& color);  // from the import of DBXV2
    void SetAmbOclColor(const Eva::EmVector& color);
    void GetBGLightRotDir(Eva::EmVector& dir) const;
    Eva::EmVector GetLightDirection(int index);
    Eva::EmVector GetLightRotDir(int index);
    Eva::EmVector GetVFXLightRotDir() const;
    void SetVFXLightDir(float x, float y, float z);
    void SetVFXLightRotDir(float pitch, float yaw);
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
    void ClearMainScene();
    void PreRenderMain();
    void PostRenderMain();
    void ApplyBgFillParam(Eva::EmDrawContext* context) const;
    void ApplyBgFillPeParam(Eva::EmDrawContext* context, unsigned int screen) const;
    void GetBgFill(BgFillParam& param) const;
    void SetBgFill(const BgFillParam& param);
    void GetBgFillPe(BgFillParam& param, unsigned int screen) const;
    void SetBgFillPe(const BgFillParam& param, unsigned int screen);
    void GetShadowParam(ShadowParam& param) const;
    void SetShadowParam(const ShadowParam& param);
    void SetMainPrevCamera(const Eva::EmCamera* camera);
    void SetDevCamera(const Eva::EmCamera* camera);
    void SetDevPrevCamera(const Eva::EmCamera* camera);
    void SetUniqueCameraWorldPositionVS(Eva::EmDrawContext* context, Eva::EmVshConst reg, const Eva::EmVector& position) const;
    void SetUniqueCameraWorldPositionVS(Eva::EmDrawContext* context, Eva::EmVshConst reg, const Eva::EmMatrix& view) const;
    void SetMainCameraWorldPositionVS(Eva::EmDrawContext* context, Eva::EmVshConst reg) const;
    void SetShadowParameter(int index);
    void ApplyShadowParam(const ShadowParam& param);
    void MakeLightMatrix(Eva::EmMatrix& out_view, Eva::EmMatrix& out_proj);
    void UpdateLightMatrix(const Eva::EmMatrix& view, const Eva::EmMatrix& proj);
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
    CommonSceneShadow& GetSceneShadow();
    const Eva::EmCamera* GetMainCamera() const;
    const Eva::EmCamera* GetMainPrevCamera() const;
    const Eva::EmCamera* GetDevCamera() const;
    const Eva::EmCamera* GetDevPrevCamera() const;
    void SetGlareChara(const Eva::EmColor& color);
    void GetGlareChara(Eva::EmColor& color) const;
    void SetDfdAutoAdjustment(const DfdAaParam& param);
    void GetDfdAutoAdjustment(DfdAaParam& param) const;
    int IsBgFillEnabled() const;
    int IsBgFillPeEnabled(unsigned int screen) const;
    void SetShimmerDof(const ShimmerDOFParam& param);
    void GetShimmerDof(ShimmerDOFParam& param) const;
    void SetFilter(const FilterParam& param);
    void GetFilter(FilterParam& param) const;
    void SetFullScreenBlur(const FullScreenBlurParam& param, unsigned int screen);
    void GetFullScreenBlur(FullScreenBlurParam& param, unsigned int screen) const;
    int IsFullScreenBlurEnabled(unsigned int screen) const;
    void SetLightShaftSourcePosition(const Eva::EmVector& pos);
    void GetLightShaftSourcePosition(Eva::EmVector& pos) const;
    void SetSoftParticle(const SoftParticleParam& param);
    void GetSoftParticle(SoftParticleParam& param) const;
    void SetMrtGlare(Eva::EmDrawContext* context, GlareTarget target);

private:
    void applyCharaSubBufferDrawFigureParam(const CharaSubBufferDrawParam::Figure& param, Eva::EmDrawContext* context);
    void applyCharaSubBufferDrawStatueParam(const CharaSubBufferDrawParam::Statue& param, Eva::EmDrawContext* context);
    void applyDfdAutoAdjustment(Eva::EmDrawContext* context, const DfdAaParam& param);
    void applyShimmerDofParameter(Eva::EmDrawContext* context, const ShimmerDOFParam& param);
    void applyBgFillParam(Eva::EmDrawContext* context, const BgFillParam& param) const;
    int getPostFxState(PostFx::PostFxState_Yebis& state, unsigned int screen) const;
    int updatePostFxState(const PostFx::PostFxState_Yebis& state, unsigned int screen);
    // Not copyable: the DLL exports neither of these two for this class.
    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;

    SceneParameters& getSceneParameter() { return m_scene_parameters[m_scene_parameter_id]; }
    const SceneParameters& getSceneParameter() const { return m_scene_parameters[m_scene_parameter_id]; }

public:
    RenderPass::IRenderingFunctor* m_rendering_functor;     // 0x010
    int m_rendering_functor_owned;                          // 0x018
    int m_init_flags;                                       // 0x01c
    Eva::EmVector m_clear_color;                            // 0x020
    int m_light_index;                                      // 0x030
    int m_update_light_ui;                                  // 0x034
    int m_disp_light_dir[2];                                // 0x038
    CommonSceneShadow m_shadow;                             // 0x040 (MakeLightMatrix 0x18003c290: calcBegin/calcEnd, view +0xd0, proj +0x110)
    Eva::EmTextureContainer* m_env_map;                     // 0x3e0
    float m_system_time;                                    // 0x3e8
    int m_prev_camera_enabled;                              // 0x3ec
    int m_prev_camera_managed;                              // 0x3f0
    EffectEdgeCommonParam m_effect_edge_common;             // 0x3f4
    EffectEdgeParam m_effect_edge_params[32];               // 0x414
    struct EffectEdge {
        EffectEdge() : enabled(0), param(0) {}
        int enabled;
        unsigned int param;
    } m_effect_edges[32];                                   // 0x714
    unsigned char m_unk814[0xc];
    CharaSubBufferDrawParam m_chara_sub_buffer_params[32];  // 0x820 (0x90 * 32 = 0x1200)
    unsigned int m_chara_sub_buffer_assignments[32];        // 0x1a20
    CharaSubBufferDrawLegacyParam m_chara_sub_buffer_legacy; // 0x1aa0
    int m_bg_transparent;                                   // 0x1aac
    FarBgParam m_far_bg;                                    // 0x1ab0
    int m_unk1ad8;                                          // 0x1ad8
    SmallSceneType m_small_scene_type;                      // 0x1adc
    LargeSceneType m_large_scene_type;                      // 0x1ae0
    int m_large_scene_texture;                              // 0x1ae4
    int m_unk1ae8;                                          // 0x1ae8
    int m_cast_shadow_map;                                  // 0x1aec
    int m_cast_reflect_map;                                 // 0x1af0
    int m_cast_refract_map;                                 // 0x1af4
    int m_cast_velocity_map;                                // 0x1af8
    int m_frustum_culling;                                  // 0x1afc
    int m_disp_axes;                                        // 0x1b00
    int m_disp_grid;                                        // 0x1b04
    unsigned int m_grid_num;                                // 0x1b08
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
    SamplerManager m_sampler;                               // 0x29f0
    SingletonObjList* m_singletons;                         // 0x2a08
};

#define XG_CHECK_OFFSET(T, m, off) static_assert(offsetof(T, m) == off, #m)
XG_CHECK_OFFSET(SceneParameters, lights, 0xd0);
XG_CHECK_OFFSET(SceneParameters, bg_light, 0xe0);
XG_CHECK_OFFSET(SceneParameters, fog, 0xf0);
XG_CHECK_OFFSET(SceneParameters, shadow_param, 0x170);
XG_CHECK_OFFSET(SceneParameters, main_camera, 0x200);
XG_CHECK_OFFSET(SceneParameters, dev_camera, 0x218);
XG_CHECK_OFFSET(SceneParameters, screen_division_dirty, 0x230);
XG_CHECK_OFFSET(SceneParameters, glare, 0x240);
XG_CHECK_OFFSET(SceneParameters, glare_chara, 0x2a0);
static_assert(sizeof(BgFillParam) == 0x40, "BgFillParam");
XG_CHECK_OFFSET(SceneParameters, bg_fill, 0x2c4);
XG_CHECK_OFFSET(SceneParameters, bg_fill_pe, 0x304);
static_assert(sizeof(HUDCharaEdgeParam) == 0xb0, "HUDCharaEdgeParam");
XG_CHECK_OFFSET(SceneParameters, hud_chara_edge, 0x350);
XG_CHECK_OFFSET(SceneParameters, shimmer_dof, 0x400);
XG_CHECK_OFFSET(SceneParameters, soft_particle, 0x418);
static_assert(sizeof(SceneParameters) == 0x430, "SceneParameters");
XG_CHECK_OFFSET(Scene, m_rendering_functor, 0x10);
XG_CHECK_OFFSET(Scene, m_clear_color, 0x20);
XG_CHECK_OFFSET(Scene, m_env_map, 0x3e0);
XG_CHECK_OFFSET(Scene, m_effect_edge_params, 0x414);
XG_CHECK_OFFSET(Scene, m_effect_edges, 0x714);
static_assert(sizeof(CharaSubBufferDrawParam) == 0x90, "CharaSubBufferDrawParam");
XG_CHECK_OFFSET(Scene, m_chara_sub_buffer_params, 0x820);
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
XG_CHECK_OFFSET(Scene, m_sampler, 0x29f0);
XG_CHECK_OFFSET(Scene, m_singletons, 0x2a08);

}  // namespace Common
}  // namespace Game
}  // namespace XG
