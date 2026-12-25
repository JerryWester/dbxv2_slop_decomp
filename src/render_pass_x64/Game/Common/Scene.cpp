// XG::Game::Common::Scene: global render settings and two switchable
// parameter sets, including directional-light controls. Class recovery remains partial.
#include "Game/Common/Scene.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Common/LightingInterface.h"
#include "Game/Common/System/RenderSettings.h"
#include "PostFx/PostFxInterface.h"
#include "PostFx/PostFxState.h"
#include "Afx/IFramework.h"
#include "Eva/EmCamera.h"
#include "Eva/EmCanvas.h"
#include "Eva/EmDrawUtil.h"
#include "Eva/EmLight.h"
#include "Eva/EmTextureContainer.h"
#include "XG/Heap.h"
#include "XG/SingletonObj.h"
#include <cmath>

namespace XG {
namespace Game {
namespace Common {

void Scene::AssignCharaSubBufferDrawParam(unsigned int index, unsigned int param) {
    if (index < 32 && param < 32) m_chara_sub_buffer_assignments[index] = param;
}

void Scene::AssignEffectEdge(unsigned int index, unsigned int param) {
    if (index < 32 && param < 32) m_effect_edges[index].param = param;
}

void Scene::EnableCastReflectMap(int enable) { m_cast_reflect_map = enable; }
void Scene::EnableCastRefractMap(int enable) { m_cast_refract_map = enable; }
void Scene::EnableCastShadowMap(int enable) { m_cast_shadow_map = enable; }
void Scene::EnableCastVelocityMap(int enable) { m_cast_velocity_map = enable; }
void Scene::EnableDispLightDir(int index, int enable) { m_disp_light_dir[index] = enable; }

void Scene::EnableEffectEdge(unsigned int index, int enable) {
    if (index < 32) m_effect_edges[index].enabled = enable;
}

void Scene::EnableEnvToon(int enable) { m_env_toon_enabled = enable; }
void Scene::EnableFrustumCulling(int enable) { m_frustum_culling = enable; }
void Scene::EnableLargeSceneTexture(int enable) { m_large_scene_texture = enable; }
void Scene::EnableNotDrawFog(int enable) { m_not_draw_fog = enable; }
void Scene::EnablePrevCamera(int enable) { m_prev_camera_enabled = enable; }
void Scene::EnablePrevCameraManaging(int enable) { m_prev_camera_managed = enable; }
void Scene::EnableUpdateLightUI(int enable) { m_update_light_ui = enable; }

Eva::EmLight* Scene::GetBGLight() { return getSceneParameter().bg_light; }

void Scene::GetBGLightRotDir(Eva::EmVector& dir) const {
    dir = getSceneParameter().bg_light_dir.rot_dir;
}

unsigned int Scene::GetCharaSubBufferDrawAssignment(unsigned int index) const {
    if (index >= 32) return 0xffffffff;
    return m_chara_sub_buffer_assignments[index];
}

void Scene::GetCharaSubBufferDrawLegacy(CharaSubBufferDrawLegacyParam& param) const {
    param = m_chara_sub_buffer_legacy;
}

const Eva::EmVector& Scene::GetClearColor() const { return m_clear_color; }
const Eva::EmCamera* Scene::GetDevCamera() const { return getSceneParameter().dev_camera.camera; }
const Eva::EmCamera* Scene::GetDevPrevCamera() const { return getSceneParameter().dev_camera.prev_camera; }

void Scene::GetDfdAutoAdjustment(DfdAaParam& param) const {
    param = getSceneParameter().dfd_auto_adjustment;
}

void Scene::GetDiffuseVFX(Eva::EmVector& color) const { color = getSceneParameter().vfx_light.unk20; }

void Scene::GetEffectEdgeCommonParam(EffectEdgeCommonParam& param) const {
    param = m_effect_edge_common;
}

void Scene::GetEffectEdgeParam(unsigned int index, EffectEdgeParam& param) const {
    if (index < 32) param = m_effect_edge_params[index];
}

const Eva::EmTextureContainer* Scene::GetEnvMap() const { return m_env_map; }
void Scene::GetEnvToonTextureId(int& id) const { id = m_env_toon_texture_id; }
void Scene::GetFarBg(FarBgParam& param) const { param = m_far_bg; }
void Scene::GetFilter(FilterParam& param) const { param = getSceneParameter().filter; }
void Scene::GetFog(FogParam& param) const { param = getSceneParameter().fog; }
void Scene::GetGlare(GlareParam& param) const { param = getSceneParameter().glare; }
void Scene::GetGlareChara(Eva::EmColor& color) const { color = getSceneParameter().glare_chara; }
void Scene::GetGlareVFX(GlareParam& param) const { param = getSceneParameter().glare_vfx; }
GrassActionManager& Scene::GetGrassActionManager() { return m_grass_action; }
void Scene::GetHeightFog(HeightFogParam& param) const { param = getSceneParameter().height_fog; }
Scene::LargeSceneType Scene::GetLargeSceneType() const { return m_large_scene_type; }
Eva::EmLight* Scene::GetLight(int index) { return getSceneParameter().lights[index]; }

Eva::EmVector Scene::GetLightDirection(int index) {
    return getSceneParameter().light_dirs[index].direction;
}

Eva::EmVector Scene::GetLightRotDir(int index) {
    return getSceneParameter().light_dirs[index].rot_dir;
}

const Eva::EmCamera* Scene::GetMainCamera() const { return getSceneParameter().main_camera.camera; }
const Eva::EmCamera* Scene::GetMainPrevCamera() const { return getSceneParameter().main_camera.prev_camera; }

void Scene::GetProjectionOffset(float& x, float& y) const {
    x = m_projection_offset_x;
    y = m_projection_offset_y;
}

unsigned int Scene::GetSceneParameterId() const { return m_scene_parameter_id; }
void Scene::GetScreenDivision(ScreenDivisionParam& param) const { param = m_screen_division; }
void Scene::GetShimmerDof(ShimmerDOFParam& param) const { param = getSceneParameter().shimmer_dof; }
Scene::SmallSceneType Scene::GetSmallSceneType() const { return m_small_scene_type; }
void Scene::GetSoftParticle(SoftParticleParam& param) const { param = getSceneParameter().soft_particle; }
Eva::EmVector Scene::GetVFXLightDir() const { return getSceneParameter().vfx_light.direction; }
Eva::EmVector Scene::GetVFXLightRotDir() const { return getSceneParameter().vfx_light.rot_dir; }

void Scene::Initialize() {
    InitConfig config;
    config.flags = 0;
    Initialize(config);
}

int Scene::IsBgFillEnabled() const { return getSceneParameter().bg_fill.enable; }
int Scene::IsBgFillPeEnabled(unsigned int screen) const {
    if (screen >= 2) return 0;
    BgFillParam param;
    GetBgFillPe(param, screen);
    return param.enable;
}
int Scene::IsBgTransparentEnabled() const { return m_bg_transparent; }
int Scene::IsCastReflectMap() const { return m_cast_reflect_map; }
int Scene::IsCastRefractMap() const { return m_cast_refract_map; }
int Scene::IsCastShadowMap() const { return m_cast_shadow_map; }
int Scene::IsCastVelocityMap() const { return m_cast_velocity_map; }
int Scene::IsDispLightDir(int index) const { return m_disp_light_dir[index]; }

int Scene::IsEffectEdgeEnabled(unsigned int index) {
    if (index < 32) return m_effect_edges[index].enabled;
    return 0;
}

int Scene::IsEffectEdgeEnabled() {
    for (unsigned int i = 0; i < 32; ++i) {
        if (m_effect_edges[i].enabled) return 1;
    }
    return 0;
}

int Scene::IsEnvToonEnabled() const { return m_env_toon_enabled; }
int Scene::IsFarBgEnabled() const { return m_far_bg.enable; }
int Scene::IsFrustumCulling() const { return m_frustum_culling; }
int Scene::IsLargeSceneEnabled() const { return m_large_scene_type != 0; }
int Scene::IsLargeSceneTextureEnabled() const { return m_large_scene_texture; }
int Scene::IsPrevCameraEnabled() const { return m_prev_camera_enabled; }
int Scene::IsPrevCameraManaged() const { return m_prev_camera_managed; }
int Scene::IsSmallSceneEnabled() const { return m_small_scene_type != 0; }
int Scene::IsUpdateLightUI() const { return m_update_light_ui; }
int Scene::IsValidEnvToonTextureId(const int& id) const { return m_env_toon.IsValidId(id); }
int Scene::IsValidNoiseTextureId(const int& id) const { return m_noise.IsValidId(id); }

void Scene::OverrideDfdAutoAdjustment(Eva::EmDrawContext* context, const DfdAaParam& param) {
    applyDfdAutoAdjustment(context, param);
}

void Scene::ReleaseResource() {
    LightingInterface* lighting = LightingInterface::GetInstancePtr();
    if (lighting) lighting->ReleaseResource();
}

void Scene::Render(Eva::EmDrawContext* context, unsigned int pass) {
    if (m_rendering_functor) m_rendering_functor->Render(context, pass);
}

Scene::Scene()
    : m_rendering_functor(nullptr), m_rendering_functor_owned(0), m_init_flags(0),
      m_clear_color(Eva::EmMathConst::vZero), m_light_index(0), m_update_light_ui(0), m_env_map(nullptr),
      m_system_time(0.0f), m_prev_camera_enabled(0), m_prev_camera_managed(0), m_chara_sub_buffer_assignments(),
      m_bg_transparent(0), m_unk1ad8(1), m_small_scene_type(static_cast<SmallSceneType>(0)),
      m_large_scene_type(static_cast<LargeSceneType>(0)), m_large_scene_texture(0), m_unk1ae8(1), m_cast_shadow_map(1),
      m_cast_reflect_map(1), m_cast_refract_map(0), m_cast_velocity_map(0), m_frustum_culling(1), m_disp_axes(0),
      m_disp_grid(0), m_grid_num(10), m_projection_offset_x(0.0f), m_projection_offset_y(0.0f), m_not_draw_fog(0),
      m_env_toon_enabled(0), m_env_toon_texture_id(-1), m_unlit_env_toon_created(0), m_noise_texture_id(-1),
      m_scene_parameter_id(0), m_singletons(nullptr) {}

Scene::~Scene() {
    Finalize();
    ResetRenderingFunctor();
}

inline void Scene::ResetRenderingFunctor() {
    if (m_rendering_functor) {
        if (m_rendering_functor_owned) delete m_rendering_functor;
        m_rendering_functor = nullptr;
    }
}

// Working game-helper declaration; original name/scope and unused return type are unknown.
void sub_18003e920(Eva::EmMatrix* matrix, float pitch, float yaw, float roll) {
    const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
    matrix->Row(0) = identity.Row(0);
    matrix->Row(1) = identity.Row(1);
    matrix->Row(2) = identity.Row(2);
    matrix->Row(3) = identity.Row(3);
    float sp = std::sin(pitch), cp = std::cos(pitch);
    float sy = std::sin(yaw), cy = std::cos(yaw);
    float sr = std::sin(roll), cr = std::cos(roll);
    matrix->m[0][0] = sy * sp * sr + cr * cy;
    matrix->m[0][1] = sr * cp;
    matrix->m[0][2] = sr * sp * cy - cr * sy;
    matrix->m[1][0] = cr * sp * sy - sr * cy;
    matrix->m[1][1] = cr * cp;
    matrix->m[1][2] = cy * sp * cr + sr * sy;
    matrix->m[2][0] = sy * cp;
    matrix->m[2][1] = -sp;
    matrix->m[2][2] = cy * cp;
}

namespace {
inline void normalizeScene(Eva::EmVector& v) {
    float len = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    if (len != 0.0f) {
        v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / len));
    }
}
inline Eva::EmVector normalizedSceneDirection(float x, float y, float z) {
    Eva::EmVector direction(x, y, z, 0.0f);
    normalizeScene(direction);
    return direction;
}
}  // namespace

void Scene::SetLightDir(int index, float x, float y, float z) {
    if (static_cast<unsigned int>(index) <= 1)
        getSceneParameter().light_dirs[index].direction = normalizedSceneDirection(x, y, z);
}

void Scene::SetBGLightDir(float x, float y, float z) {
    Eva::EmLight* light = getSceneParameter().bg_light;
    if (light)
        light->m_direction = normalizedSceneDirection(x, y, z);
}

namespace {
inline Eva::EmVector rotateScene(const Eva::EmVector& v, const Eva::EmMatrix& m) {
    __m128 vx = _mm_set1_ps(v.x);
    __m128 vy = _mm_set1_ps(v.y);
    __m128 vz = _mm_set1_ps(v.z);
    Eva::EmVector out;
    out.v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(vx, m.r[0]), _mm_mul_ps(vy, m.r[1])), _mm_mul_ps(vz, m.r[2]));
    return out;
}
inline Eva::EmVector transformPoint(const Eva::EmVector& v, const Eva::EmMatrix& m) {
    Eva::EmVector out = rotateScene(v, m);
    out.v = _mm_add_ps(out.v, m.r[3]);
    return out;
}
inline Eva::EmVector rotatedSceneLightDirection(const Eva::EmMatrix& rotation) {
    return rotateScene(Eva::EmVector(0.0f, -1.0f, 0.0f, 0.0f), rotation);
}
}  // namespace

void Scene::SetLightRotDir(int index, float pitch, float yaw) {
    if (static_cast<unsigned int>(index) > 1)
        return;
    Eva::EmLight* light = getSceneParameter().lights[index];
    if (light) {
        Eva::EmMatrix rotation;
        sub_18003e920(&rotation, pitch * 0.017453292f, yaw * 0.017453292f, 0.0f);
        light->m_direction = rotatedSceneLightDirection(rotation);
        getSceneParameter().light_dirs[index].rot_dir.Set(pitch, yaw, 0.0f, 0.0f);
    }
}

void Scene::SetBGLightRotDir(float pitch, float yaw) {
    Eva::EmLight* light = getSceneParameter().bg_light;
    if (light) {
        Eva::EmMatrix rotation;
        sub_18003e920(&rotation, pitch * 0.017453292f, yaw * 0.017453292f, 0.0f);
        light->m_direction = rotatedSceneLightDirection(rotation);
        getSceneParameter().bg_light_dir.rot_dir.Set(pitch, yaw, 0.0f, 0.0f);
    }
}

void Scene::SetAmbOclColor(const Eva::EmVector& color) { getSceneParameter().amb_ocl_color = color; }
void Scene::SetBgTransparent(int enable) { m_bg_transparent = enable; }

void Scene::SetCharaSubBufferDrawLegacy(const CharaSubBufferDrawLegacyParam& param) {
    m_chara_sub_buffer_legacy = param;
}

void Scene::SetDevCamera(const Eva::EmCamera* camera) {
    if (camera) {
        SceneCamera& cam = getSceneParameter().dev_camera;
        cam.copy(cam.camera, camera);
    }
}

void Scene::SetDevPrevCamera(const Eva::EmCamera* camera) {
    if (camera && !m_prev_camera_managed) {
        SceneCamera& cam = getSceneParameter().dev_camera;
        cam.copy(cam.prev_camera, camera);
    }
}

void Scene::SetDfdAutoAdjustment(const DfdAaParam& param) {
    getSceneParameter().dfd_auto_adjustment = param;
}

void Scene::SetDiffuseVFX(const Eva::EmVector& color) { getSceneParameter().vfx_light.unk20 = color; }

void Scene::SetEffectEdgeCommonParam(const EffectEdgeCommonParam& param) {
    m_effect_edge_common = param;
}

void Scene::SetEffectEdgeParam(unsigned int index, const EffectEdgeParam& param) {
    if (index < 32) m_effect_edge_params[index] = param;
}

void Scene::SetEnvMap(Eva::EmTextureContainer* env_map) { m_env_map = env_map; }

int Scene::SetEnvToonTextureId(const int& id) {
    int valid = m_env_toon.IsValidId(id);
    if (valid) m_env_toon_texture_id = id;
    return valid;
}

void Scene::SetFarBg(const FarBgParam& param) { m_far_bg = param; }
void Scene::SetFilter(const FilterParam& param) { getSceneParameter().filter = param; }
void Scene::SetFog(const FogParam& param) { getSceneParameter().fog = param; }
void Scene::SetGlare(const GlareParam& param) { getSceneParameter().glare = param; }
void Scene::SetGlareChara(const Eva::EmColor& color) { getSceneParameter().glare_chara = color; }
void Scene::SetGlareVFX(const GlareParam& param) { getSceneParameter().glare_vfx = param; }
void Scene::SetHeightFog(const HeightFogParam& param) { getSceneParameter().height_fog = param; }
void Scene::SetLargeSceneType(LargeSceneType type) { m_large_scene_type = type; }
void Scene::SetLightIndex(int index) { m_light_index = index; }

void Scene::SetMainCamera(const Eva::EmCamera* camera) {
    if (camera) {
        SceneCamera& cam = getSceneParameter().main_camera;
        cam.copy(cam.camera, camera);
    }
}

void Scene::SetMainPrevCamera(const Eva::EmCamera* camera) {
    if (camera && !m_prev_camera_managed) {
        SceneCamera& cam = getSceneParameter().main_camera;
        cam.copy(cam.prev_camera, camera);
    }
}

void Scene::SetProjectionOffset(float x, float y) {
    m_projection_offset_x = x;
    m_projection_offset_y = y;
}

void Scene::SetRenderingFunctor(RenderPass::IRenderingFunctor* functor, int owned) {
    m_rendering_functor = functor;
    m_rendering_functor_owned = owned;
}

int Scene::SetResourceGrassAction(const void** resources, unsigned int num) {
    GrassActionManager* grass = &m_grass_action;
    if (grass) return grass->SetResource(resources, num);
    return 0;
}

int Scene::SetResourceLighting(const void* resource, unsigned int size) {
    LightingInterface* lighting = LightingInterface::GetInstancePtr();
    if (lighting) return lighting->SetLightingResource(resource, size);
    return 0;
}

void Scene::SetScreenDivision(const ScreenDivisionParam& param) {
    if (m_screen_division.num < param.num) {
        for (unsigned int i = m_screen_division.num; i < param.num; ++i) {
            m_scene_parameters[i].screen_division_dirty = 1;
        }
    }
    m_screen_division = param;
}

void Scene::SetShimmerDof(const ShimmerDOFParam& param) { getSceneParameter().shimmer_dof = param; }
void Scene::SetSmallSceneType(SmallSceneType type) { m_small_scene_type = type; }
void Scene::SetSoftParticle(const SoftParticleParam& param) { getSceneParameter().soft_particle = param; }

void Scene::SetUniqueCameraWorldPositionVS(Eva::EmDrawContext* context, Eva::EmVshConst reg,
                                           const Eva::EmVector& position) const {
    context->GetGDC()->SetVertexShaderConstantF(reg, &position.x, 1);
}

void Scene::Start() { LightingInterface::GetInstancePtr()->Start(); }

void Scene::UpdateInteractionViewMatrix() { m_grass_action.UpdateMapProjectionMatrix(nullptr); }

void Scene::UpdateSystemTime(float delta) {
    m_system_time += delta;
    if (m_system_time > 7200.0f) m_system_time = 0.0f;
}

void SceneCamera::copy(Eva::EmCamera* dst, const Eva::EmCamera* src) {
    if (!src) return;
    if (!dst) return;
    dst->SetPosition(src->GetPosition());
    dst->SetInterest(src->GetInterest());
    dst->SetUpVector(src->GetUpVector());
    dst->SetFovY(src->GetFovY());
    dst->SetRoll(src->GetRoll());
    dst->SetAspect(src->GetAspect());
    dst->SetNearClip(src->GetNearClip());
    dst->SetFarClip(src->GetFarClip());
    dst->Calculate();
}

// GUESS: name.
static void (*s_proc_add_shadow_object)(void*);

void SetProcAddShadowObject(void (*proc)(void*)) { s_proc_add_shadow_object = proc; }

void* GetProcAddShadowObject() { return s_proc_add_shadow_object; }

void ResetProcAddShadowObject() { s_proc_add_shadow_object = nullptr; }

void CallProcAddShadowObject(void* object) {
    if (s_proc_add_shadow_object) s_proc_add_shadow_object(object);
}

int Scene::ApplyEnvToonTexture(Eva::EmDrawContext* context) {
    SceneEnvToonManager& env_toon = m_env_toon;
    if (m_env_toon_enabled) {
        const int& id = m_env_toon_texture_id;
        if (env_toon.IsValidId(id)) return env_toon.SetEnvToonTexture(context, id);
        return env_toon.SetUnlitEnvToonTexture(context);
    }
    return env_toon.SetUnlitEnvToonTexture(context);
}

// Switches to scene parameter set id: every set's lights go off, then the
// chosen set's lights come on and its first light becomes the main one.
void Scene::ChangeSceneParameter(const unsigned int& id) {
    if (id >= 2) return;
    LightingInterface* lighting = LightingInterface::GetInstancePtr();
    if (!lighting) return;
    m_scene_parameter_id = id;
    for (unsigned int i = 0; i < 2; ++i) {
        for (unsigned int j = 0; j < 2; ++j) lighting->DisableLight(m_scene_parameters[i].lights[j], 0);
        lighting->DisableLight(m_scene_parameters[i].bg_light, 1);
    }
    for (unsigned int j = 0; j < 2; ++j) lighting->EnableLight(getSceneParameter().lights[j], 0);
    lighting->EnableLight(getSceneParameter().bg_light, 1);
    lighting->SetMainCharaLight(getSceneParameter().lights[0]);
}

void Scene::applyCharaSubBufferDrawStatueParam(
    const CharaSubBufferDrawParam::Statue& param, Eva::EmDrawContext* context) {
    if (!context) return;
    Eva::EmGeDeviceContext* gdc = context->GetGeDeviceContext();
    gdc->SetPixelShaderConstantF(0x63, &param.unk10.r, 1);
    gdc->SetPixelShaderConstantF(0x64, &param.unk00.r, 1);
}

void Scene::SetMainCameraWorldPositionVS(Eva::EmDrawContext* context, Eva::EmVshConst reg) const {
    const Eva::EmCamera* cam = getSceneParameter().main_camera.camera;
    if (cam) {
        const Eva::EmVector& pos = cam->GetPosition();
        context->GetGDC()->SetVertexShaderConstantF(reg, &pos.x, 1);
    }
}

void Scene::ApplySystemTimeShaderConstant(Eva::EmDrawContext* context) {
    Eva::EmGeDeviceContext* gdc = context->GetGeDeviceContext();
    float value[4] = { m_system_time, 0.0f, 0.0f, 0.0f };
    gdc->SetVertexShaderConstantF(0x34, value, 1);
}

void Scene::SetShadowParameter(int index) {
    ShadowParam& param = getSceneParameter().shadow_param;
    switch (index) {
    case 0:
        param.unk44 = 0.001f;
        param.unk48 = 1.0f;
        break;
    case 1:
        param.unk44 = 0.00006f;
        param.unk48 = 1.0f;
        break;
    }
}

int Scene::IsInitCompleted() const {
    LightingInterface* lighting = LightingInterface::GetInstancePtr();
    if (!lighting || !lighting->IsInitCompleted()) return 0;
    if (m_env_toon_texture_id == -1) return 0;
    if (!m_unlit_env_toon_created) return 0;
    if (m_noise_texture_id == -1) return 0;
    return 1;
}

int Scene::SetResourceEnvToon(int& out_id, const void* data, unsigned int) {
    if (!m_env_toon.IsInitialized()) return 0;
    int id = m_env_toon.CreateEnvToonTexture(data);
    if (m_env_toon_texture_id == -1) m_env_toon_texture_id = id;
    out_id = id;
    return id != -1;
}

int Scene::SetResourceOffEnvToon(const void* data, unsigned int) {
    if (!m_env_toon.IsInitialized()) return 0;
    m_unlit_env_toon_created = m_env_toon.CreateUnlitEnvToonTexture(data);
    return m_unlit_env_toon_created;
}

int Scene::SetResrouceNoise(int& out_id, const void* data, unsigned int) {
    if (!m_noise.IsInitialized()) return 0;
    m_noise_texture_id = m_noise.CreateNoiseTexture(data);
    out_id = m_noise_texture_id;
    return m_noise_texture_id != -1;
}

void Scene::ApplyCharaSubBufferDrawFigureDefaultParam(Eva::EmDrawContext* context) {
    CharaSubBufferDrawParam::Figure param;
    param.SetDefault();
    applyCharaSubBufferDrawFigureParam(param, context);
}

inline void Scene::GetCharaSubBufferDraw(unsigned int index, CharaSubBufferDrawParam& param) const {
    if (index < 32) {
        unsigned int assign = m_chara_sub_buffer_assignments[index];
        if (assign < 32) param = m_chara_sub_buffer_params[assign];
    }
}

inline void Scene::SetCharaSubBufferDraw(unsigned int index, const CharaSubBufferDrawParam& param) {
    if (index < 32) {
        unsigned int assign = m_chara_sub_buffer_assignments[index];
        if (assign < 32) m_chara_sub_buffer_params[assign] = param;
    }
}

inline int Scene::IsCharaSubBufferDrawBack(unsigned int index, CharaSubBufferDrawParam::BackType type) const {
    CharaSubBufferDrawParam param;
    GetCharaSubBufferDraw(index, param);
    return param.back_type == type;
}

int Scene::IsCharaSubBufferDrawBack(CharaSubBufferDrawParam::BackType type) const {
    int result = 0;
    for (unsigned int i = 0; i < 32; ++i) {
        if (IsCharaSubBufferDrawBack(i, type)) {
            result = 1;
            break;
        }
    }
    return result;
}

inline int Scene::IsCharaSubBufferDrawType(unsigned int index, CharaSubBufferDrawParam::DrawType type) const {
    CharaSubBufferDrawParam param;
    GetCharaSubBufferDraw(index, param);
    if (type == 0) return param.draw_type == 0;
    return param.draw_type & type;
}

int Scene::IsCharaSubBufferDrawType(CharaSubBufferDrawParam::DrawType type) const {
    int result = 0;
    for (unsigned int i = 0; i < 32; ++i) {
        if (IsCharaSubBufferDrawType(i, type)) {
            result = 1;
            break;
        }
    }
    return result;
}

int Scene::IsCharaSubBufferDraw() const {
    int result = 0;
    CharaSubBufferDrawParam param;
    for (unsigned int i = 0; i < 32; ++i) {
        GetCharaSubBufferDraw(i, param);
        if (param.draw_type != 0 || param.back_type != CharaSubBufferDrawParam::BACK_TYPE_NONE) {
            result = 1;
            break;
        }
    }
    return result;
}

inline void Scene::GetCharaSubBufferDrawType(const CharaSubBufferDrawParam& param, CharaSubBufferDrawType& type) const {
    switch (param.draw_type) {
    case 0:
        if (param.back_type == 0) {
            type = static_cast<CharaSubBufferDrawType>(0);
        } else if (param.back_type == 2) {
            type = static_cast<CharaSubBufferDrawType>(4);
        }
        break;
    case 1:
        type = static_cast<CharaSubBufferDrawType>(1);
        break;
    case 2:
        type = static_cast<CharaSubBufferDrawType>(2);
        break;
    case 6:
        type = static_cast<CharaSubBufferDrawType>(3);
        break;
    case 8:
        type = static_cast<CharaSubBufferDrawType>(5);
        break;
    case 0x10:
        type = static_cast<CharaSubBufferDrawType>(6);
        break;
    default:
        type = static_cast<CharaSubBufferDrawType>(0);
        break;
    }
}

inline void Scene::SetCharaSubBufferDrawType(CharaSubBufferDrawParam& param, CharaSubBufferDrawType type) const {
    switch (type) {
    case 0:
        param.draw_type = 0;
        param.back_type = CharaSubBufferDrawParam::BACK_TYPE_NONE;
        break;
    case 1:
        param.draw_type = 1;
        param.back_type = static_cast<CharaSubBufferDrawParam::BackType>(1);
        break;
    case 2:
        param.draw_type = 2;
        param.back_type = CharaSubBufferDrawParam::BACK_TYPE_NONE;
        break;
    case 3:
        param.draw_type = 6;
        param.back_type = CharaSubBufferDrawParam::BACK_TYPE_NONE;
        break;
    case 4:
        param.draw_type = 0;
        param.back_type = static_cast<CharaSubBufferDrawParam::BackType>(2);
        break;
    case 5:
        param.draw_type = 8;
        param.back_type = CharaSubBufferDrawParam::BACK_TYPE_NONE;
        break;
    case 6:
        param.draw_type = 0x10;
        param.back_type = CharaSubBufferDrawParam::BACK_TYPE_NONE;
        break;
    }
}

void Scene::ApplyCharaSubBufferDrawParam(unsigned int index, Eva::EmDrawContext* context) {
    if (!context || index >= 32) return;
    Eva::EmGeDeviceContext* gdc = context->GetGeDeviceContext();
    if (!IsCharaSubBufferDraw()) return;
    const CharaSubBufferDrawParam& param =
        m_chara_sub_buffer_params[m_chara_sub_buffer_assignments[index]];
    if ((param.draw_type & 3) || param.back_type == 2) {
        float c62[4] = { param.unk10.r, param.unk10.g, param.unk10.b, param.unk10.a };
        gdc->SetPixelShaderConstantF(0x62, c62, 1);
        float c76[4] = { param.unk20.x, param.unk20.y, param.unk20.z, 1.0f };
        gdc->SetPixelShaderConstantF(0x76, c76, 1);
    }
    if (param.draw_type & 6) {
        float c77[8] = {
            param.unk30.r, param.unk30.g, param.unk30.b, param.unk30.a,
            param.unk40.r, param.unk40.g, param.unk40.b, param.unk40.a,
        };
        gdc->SetPixelShaderConstantF(0x77, c77, 2);
    }
    if (param.draw_type & 8) {
        applyCharaSubBufferDrawFigureParam(param.figure, context);
    }
    if (param.draw_type & 0x10) {
        applyCharaSubBufferDrawStatueParam(param.statue, context);
    }
}

namespace {
inline PostFx::PostFxStateMgrYebis* getPostFxStateMgr() {
    GameRenderPass* grp = GameRenderPass::GetInstancePtr();
    if (grp && grp->IsPostFxInitialized()) {
        PostFx::PostFxInterface* postfx = PostFx::PostFxInterface::GetInstancePtr();
        if (postfx) return postfx->GetYebisPostFxStateMgr();
    }
    return nullptr;
}
}  // namespace

inline int Scene::getPostFxState(PostFx::PostFxState_Yebis& state, unsigned int screen) const {
    PostFx::PostFxStateMgrYebis* mgr = getPostFxStateMgr();
    if (!mgr) return 0;
    mgr->GetState(state, screen);
    return 1;
}

inline int Scene::updatePostFxState(const PostFx::PostFxState_Yebis& state, unsigned int screen) {
    PostFx::PostFxStateMgrYebis* mgr = getPostFxStateMgr();
    if (!mgr) return 0;
    mgr->UpdateState(state, screen);
    return 1;
}

void Scene::GetLightShaftSourcePosition(Eva::EmVector& pos) const {
    PostFx::PostFxState_Yebis state;
    if (getPostFxState(state, 0)) {
        pos = state.light_shaft_source_pos;
    }
}

void Scene::SetFullScreenBlur(const FullScreenBlurParam& param, unsigned int screen) {
    PostFx::PostFxState_Yebis state;
    if (getPostFxState(state, screen)) {
        state.full_screen_blur_enable = (param.enable != 0);
        state.full_screen_blur_strength = param.strength;
        updatePostFxState(state, screen);
    }
}

void Scene::SetLightShaftSourcePosition(const Eva::EmVector& pos) {
    PostFx::PostFxState_Yebis state;
    PostFx::PostFxStateMgrYebis* mgr = getPostFxStateMgr();
    if (!mgr) return;
    for (unsigned int i = 0; i < mgr->m_screen_num; ++i) {
        if (getPostFxState(state, i)) {
            state.light_shaft_source_pos = pos;
            updatePostFxState(state, i);
        }
    }
}

extern int sub_18003c250(const Eva::EmVector* dir);

void Scene::MakeLightMatrix(Eva::EmMatrix& out_view, Eva::EmMatrix& out_proj) {
    SceneParameters& sp = getSceneParameter();
    Eva::EmVector dir = sp.bg_light->m_direction;
    if (sub_18003c250(&dir)) return;
    ApplyShadowParam(sp.shadow_param);
    m_shadow.calcBegin(sp.main_camera.camera, dir);
    if (s_proc_add_shadow_object) s_proc_add_shadow_object(nullptr);
    m_shadow.calcEnd();
    out_view = m_shadow.getViewMatrix();
    out_proj = m_shadow.getProjectionMatrix();
}

HUDCharaEdgeParam& HUDCharaEdgeParam::operator=(const HUDCharaEdgeParam& rhs) {
    enable = rhs.enable;
    mode = rhs.mode;
    unk08 = rhs.unk08;
    unk0c = rhs.unk0c;
    unk10 = rhs.unk10;
    unk14 = rhs.unk14;
    color = rhs.color;
    for (int i = 0; i < 32; ++i) flags[i] = rhs.flags[i];
    return *this;
}

void Scene::SetHUDCharaEdge(const HUDCharaEdgeParam& param) {
    getSceneParameter().hud_chara_edge = param;
}

void Scene::GetHUDCharaEdge(HUDCharaEdgeParam& param) const {
    param = getSceneParameter().hud_chara_edge;
}

int Scene::IsHUDCharaEdge() const {
    HUDCharaEdgeParam param;
    param = getSceneParameter().hud_chara_edge;
    return param.enable;
}

void Scene::applyDfdAutoAdjustment(Eva::EmDrawContext* context, const DfdAaParam& param) {
    Eva::EmShaderContext* sc = context->GetShaderContext();
    DfdAaParam local;
    if (param.enable) local = param;
    float c[4] = { local.v0, local.v1, local.v2, local.v3 };
    sc->SetPixelShaderConstantF(static_cast<Eva::EmPshConst>(0x75), c, 1);
}

void Scene::GetFullScreenBlur(FullScreenBlurParam& param, unsigned int screen) const {
    PostFx::PostFxState_Yebis state;
    if (getPostFxState(state, screen)) {
        param.enable = state.full_screen_blur_enable;
        param.strength = state.full_screen_blur_strength;
    }
}

void Scene::GetShadowParam(ShadowParam& param) const {
    param = getSceneParameter().shadow_param;
}

void Scene::SetShadowParam(const ShadowParam& param) {
    getSceneParameter().shadow_param = param;
}

void Scene::ApplyShadowParam(const ShadowParam& param) {
    m_shadow.setShadowFar(param.shadow_near, param.shadow_far, param.shadow_fade);
    m_shadow.setShadowHeight(param.shadow_height, param.shadow_height_offset);
    m_shadow.setPerspective(param.perspective);
    m_shadow.setLiSPSM(param.lispsm);
    m_shadow.setMovingAABB(param.moving_aabb);
    m_shadow.setOrthoProjScale(param.ortho_proj_scale);
    m_shadow.setAdjustNearClipCoeff(param.adjust_near_clip_coeff);
    m_shadow.setAdjustNearClipThreshold(param.adjust_near_clip_threshold);
    m_shadow.setForce_sceneMin_Y(param.force_scene_min_y, param.scene_min_y);
    m_shadow.setSceneAABB(param.scene_aabb_enable, param.scene_aabb_min, param.scene_aabb_max);
    m_shadow.setAABBFloorHeight(param.aabb_floor_height);
    m_shadow.setAABBCeilingHeight(param.aabb_ceiling_height);
}

void Scene::ApplyBgFillPeParam(Eva::EmDrawContext* context, unsigned int screen) const {
    BgFillParam param;
    GetBgFillPe(param, screen);
    applyBgFillParam(context, param);
}

void Scene::ApplyBgFillParam(Eva::EmDrawContext* context) const {
    BgFillParam param = getSceneParameter().bg_fill;
    applyBgFillParam(context, param);
}

void Scene::GetBgFill(BgFillParam& param) const {
    param = getSceneParameter().bg_fill;
}

void Scene::SetBgFill(const BgFillParam& param) {
    getSceneParameter().bg_fill = param;
}

void Scene::GetBgFillPe(BgFillParam& param, unsigned int screen) const {
    if (screen < 2) param = m_scene_parameters[screen].bg_fill_pe;
}

void Scene::SetBgFillPe(const BgFillParam& param, unsigned int screen) {
    if (screen < 2) m_scene_parameters[screen].bg_fill_pe = param;
}

// Scale and offset that map [near_z, far_z] to a fill weight.
static inline void calcBgFillRange(float* out, float near_z, float far_z) {
    float inv = 1.0f / (far_z - near_z);
    out[0] = inv * far_z;
    out[1] = -inv;
}

void Scene::applyBgFillParam(Eva::EmDrawContext* context, const BgFillParam& param) const {
    Eva::EmGeDeviceContext* gdc = context->GetGeDeviceContext();
    Eva::EmTechniqueContainer* tech = Eva::EmTechniqueContainer::GetInstance();
    int is_sub = 0;
    GE::Blend blend;
    blend.value = 0x01220122;
    switch (param.blend_mode) {
    case 0: blend.value = 0x01220122; break;
    case 1: blend.value = 0x06250625; break;
    case 2: blend.value = 0x02250225; break;
    case 3: blend.value = 0x02650265; break;
    case 4: blend.value = 0x02210129; break;
    case 5: blend.value = 0x0221012a; is_sub = 1; break;
    case 6: blend.value = 0x0221042a; is_sub = 1; break;
    case 7: blend.value = 0x0221022a; is_sub = 1; break;
    case 8: blend.value = 0x0221026a; is_sub = 1; break;
    case 9: blend.value = 0x02210a21; is_sub = 1; break;
    default: break;
    }
    gdc->SetBlendState(0, blend);
    gdc->SetBlendState(1, blend);
    if (param.mode == 1) {
        tech->ApplyTechnique(context, RenderPass::GetTechIndex(static_cast<RenderPass::RenderTechniqueId>(0xc6)));
        float c[8];
        c[0] = param.f28;
        c[1] = param.f2c;
        calcBgFillRange(&c[2], param.f20, param.f24);
        calcBgFillRange(&c[4], param.f18, param.f1c);
        calcBgFillRange(&c[6], param.f10, param.f14);
        gdc->SetPixelShaderConstantF(0x6e, c, 2);

        const float scale = 1.0f / 255.0f;
        float cf[16];
        cf[0] = static_cast<float>(static_cast<int>(param.color0.GetR())) * scale;
        cf[1] = static_cast<float>(static_cast<int>(param.color0.GetG())) * scale;
        cf[2] = static_cast<float>(param.color0.GetB()) * scale;
        cf[3] = static_cast<float>(static_cast<int>(param.color0.GetA())) * scale;
        cf[4] = static_cast<float>(static_cast<int>(param.color1.GetR())) * scale;
        cf[5] = static_cast<float>(static_cast<int>(param.color1.GetG())) * scale;
        cf[6] = static_cast<float>(param.color1.GetB()) * scale;
        cf[7] = static_cast<float>(static_cast<int>(param.color1.GetA())) * scale;
        cf[8] = static_cast<float>(static_cast<int>(param.color2.GetR())) * scale;
        cf[9] = static_cast<float>(static_cast<int>(param.color2.GetG())) * scale;
        cf[10] = static_cast<float>(param.color2.GetB()) * scale;
        cf[11] = static_cast<float>(static_cast<int>(param.color2.GetA())) * scale;
        cf[12] = static_cast<float>(static_cast<int>(param.color3.GetR())) * scale;
        cf[13] = static_cast<float>(static_cast<int>(param.color3.GetG())) * scale;
        cf[14] = static_cast<float>(param.color3.GetB()) * scale;
        cf[15] = static_cast<float>(static_cast<int>(param.color3.GetA())) * scale;
        gdc->SetPixelShaderConstantF(0x5e, cf, 4);
    } else {
        if (is_sub) tech->ApplyTechnique(context, 0x0d);
        else tech->ApplyTechnique(context, 0x32);
    }
}

void Scene::PostRenderMain() {
    Eva::EmDrawContext* ctx = Eva::EmDraw::GetInstance()->GetContext(0);
    Eva::EmShaderContext* sc = ctx->GetShaderContext();
    sc->SetMrtGlareEnable(0, nullptr, nullptr, nullptr, 0);
    sc->SetMrtDepthEnable(0, nullptr, nullptr, 0);
    GameRenderPass* grp = GameRenderPass::GetInstancePtr();
    if (grp) grp->DisposableBufferMgr().EndRegisteringRequest(ctx);
}

void Scene::FinalizeLight() {
    LightingInterface* lighting = LightingInterface::GetInstancePtr();
    for (unsigned int i = 0; i < 2; ++i) {
        if (lighting) {
            lighting->RemoveLight(m_scene_parameters[i].bg_light);
            m_scene_parameters[i].bg_light = nullptr;
            for (unsigned int j = 0; j < 2; ++j) {
                lighting->RemoveLight(m_scene_parameters[i].lights[j]);
                // Retail clears lights[0] rather than lights[j] inside the loop; keep as-is.
                m_scene_parameters[i].lights[0] = nullptr;
            }
            lighting->Finalize();
        }
    }
}

void Scene::SetUniqueCameraWorldPositionVS(Eva::EmDrawContext* context, Eva::EmVshConst reg, const Eva::EmMatrix& view) const {
    Eva::EmVector pos(0.0f, 0.0f, 0.0f, 1.0f);
    Eva::EmMatrix inv = Eva::EmMathConst::mIdentity;
    inv.Inverse(view);
    pos = transformPoint(Eva::EmVector(0.0f, 0.0f, 0.0f, 1.0f), inv);
    context->GetGDC()->SetVertexShaderConstantF(reg, &pos.x, 1);
}

void Scene::applyCharaSubBufferDrawFigureParam(const CharaSubBufferDrawParam::Figure& param, Eva::EmDrawContext* context) {
    if (!context) return;
    Eva::EmGeDeviceContext* gdc = context->GetGeDeviceContext();
    float c[12];
    c[0] = param.f0;
    c[1] = param.f1;
    c[2] = param.f2;
    c[3] = param.f3;
    Eva::EmVector dir = getSceneParameter().bg_light->m_direction;
    c[4] = -dir.x;
    c[5] = -dir.y;
    c[6] = -dir.z;
    c[7] = param.f6;
    c[8] = param.f4;
    c[9] = param.f5;
    c[10] = 0.0f;
    c[11] = 0.0f;
    gdc->SetPixelShaderConstantF(0x79, c, 3);
}

void Scene::ResetCharaSubBufferDraw() {
    for (unsigned int i = 0; i < 32; ++i) {
        m_chara_sub_buffer_params[i] = CharaSubBufferDrawParam();
    }
}

void Scene::GetCharaSubBufferDrawType(unsigned int index, CharaSubBufferDrawType& type) const {
    CharaSubBufferDrawParam param;
    GetCharaSubBufferDraw(index, param);
    GetCharaSubBufferDrawType(param, type);
}

void Scene::SetCharaSubBufferDrawType(unsigned int index, CharaSubBufferDrawType type) {
    CharaSubBufferDrawParam param;
    GetCharaSubBufferDraw(index, param);
    SetCharaSubBufferDrawType(param, type);
    SetCharaSubBufferDraw(index, param);
}

void Scene::UpdateLightMatrix(const Eva::EmMatrix& view, const Eva::EmMatrix& proj) {
    {
        SceneParameters& sp = getSceneParameter();
        Eva::EmMatrix inv_view;
        inv_view.Inverse(sp.main_camera.camera->GetViewMatrix());
        for (int i = 0; i < 2; ++i) {
            if (sp.lights[i]) {
                Eva::EmVector d = sp.light_dirs[i].direction;
                Eva::EmVector out = rotateScene(d, inv_view);
                sp.lights[i]->m_direction = out;
            }
        }
    }
    Eva::EmShaderContext* sc = Eva::EmDraw::GetInstance()->GetContext(0)->GetShaderContext();
    sc->SetLightProjectionMatrix_SM(proj);
    sc->SetLightViewMatrix_SM(view);
    {
        System::RenderSettingDesc desc;
        System::RenderSettings::GetDesc(desc);
        float sm_size = static_cast<float>(1 << desc.unk0c) * 1024.0f;
        sc->SetLightScaleBiasMatrix_SM(sm_size, sm_size);
        sc->SetLightProjectionMatrix_PM(proj);
        sc->SetLightViewMatrix_PM(view);
        sc->SetLightScaleBiasMatrix_PM(512.0f, 512.0f);
    }
}

void Scene::ApplyCharaEdgeParam(Eva::EmDrawContext* context, unsigned int a, unsigned int b, unsigned int c) {
    if (!context) return;
    unsigned int edge_type = 0;
    unsigned int hud_id = 0;
    float f2 = 1.0f;
    float f3 = 0.0f;
    float f0 = 10.0f;
    float f1 = 1000.0f;
    float f4 = 1.0f;
    if (a < 32 && b < 32 && c < 32) {
        const EffectEdgeParam& edge = m_effect_edge_params[m_effect_edges[a].param];
        if (m_effect_edges[a].enabled) {
            edge_type = static_cast<unsigned int>(edge.type);
            f2 = edge.v[2];
            f3 = edge.v[3];
            f0 = edge.v[0];
            f1 = edge.v[1];
        }
        HUDCharaEdgeParam hud;
        hud = getSceneParameter().hud_chara_edge;
        if (hud.mode == 1 && hud.flags[b]) {
            hud_id = b + 33;
        }
        if (IsCharaSubBufferDrawType(c, static_cast<CharaSubBufferDrawParam::DrawType>(8))) {
            CharaSubBufferDrawParam sub;
            GetCharaSubBufferDraw(c, sub);
            f4 = sub.figure.f7;
        }
    }
    float ps[8];
    ps[0] = static_cast<float>(edge_type) * (1.0f / 256.0f);
    ps[1] = static_cast<float>(hud_id) * (1.0f / 256.0f);
    ps[2] = f4;
    ps[3] = 0.0f;
    ps[4] = f0;
    ps[5] = f1 + 1e-5f;
    ps[6] = f2;
    ps[7] = f3;
    context->GetGeDeviceContext()->SetPixelShaderConstantF(0x70, ps, 2);
}

static inline unsigned int floatToByte(float v) {
    float scaled = v * 255.0f;
    if (scaled < 0.0f) scaled = 0.0f;
    unsigned int u = static_cast<unsigned int>(scaled);
    return u < 255 ? u : 255;
}

void Scene::ClearMainScene() {
    Eva::EmDrawContext* ctx = Eva::EmDraw::GetInstance()->GetContext(0);
    Eva::EmGeDeviceContext* gdc = ctx->GetGeDeviceContext();
    Scene* scene = Scene::GetInstancePtr();
    Afx::IFramework::GetInstance();
    gdc->SetZBufferState(0, 0);
    gdc->SetColorBufferMask(0xf);
    gdc->SetColorBufferMaskMrt(0xf, 1);
    gdc->ClearBuffer(0x3f, 0, 1.0f, 0);
    gdc->SetColorBufferMask(7);
    gdc->SetColorBufferMaskMrt(7, 1);
    unsigned int r = floatToByte(scene->m_clear_color.x);
    unsigned int g = floatToByte(scene->m_clear_color.y);
    unsigned int b = floatToByte(scene->m_clear_color.z);
    unsigned int a = floatToByte(scene->m_clear_color.w);
    unsigned int col = (a << 24) | (((((r << 8) | g) << 8) | b) & 0xffffff);
    if (col & 0xffffff) {
        Eva::EmDrawUtil::DrawFullScreenRect2D(ctx, col, 0.0f);
    }
    gdc->SetZBufferState(1, 1);
    if (scene->m_disp_grid) {
        Eva::EmDrawUtil::DrawGrid(ctx, Eva::EmMathConst::mIdentity, scene->m_grid_num, 1.0f, 0xff606060, 0x00202020);
    }
    gdc->SetAlphaTestState(0);
    gdc->SetAlphaTestFunc(static_cast<Eva::EmCmpType>(8), 0);
    if (scene->m_disp_axes) {
        Eva::EmDrawUtil::DrawAxes(ctx, Eva::EmMathConst::mIdentity, 10.0f);
    }
    gdc->SetColorBufferMask(0xf);
    gdc->SetColorBufferMaskMrt(0xf, 1);
    gdc->SetZBufferState(0, 0);
}

// Binds a canvas of the render pass to a texture slot when it exists.
static __forceinline void setCanvasTexture(Eva::EmDrawContext* context, const SamplerManager& sampler,
                                           unsigned int handle, unsigned int slot, unsigned int mode) {
    if (handle != 0xffffffff) {
        Eva::EmCanvasPortfolio::GetInstance()->SetTexture(context, slot, handle);
        sampler.SetSampler(context, slot, mode, static_cast<GE::ShaderStage>(4));
    }
}

// Sets up the state that all passes of the frame share: the screen size, the
// cameras, the canvases that shaders read, the shadow map, the lights and the fog.
void Scene::PreRender() {
    Afx::IFramework* framework = Afx::IFramework::GetInstance();
    unsigned int width = framework->GetClientWidth();
    unsigned int height = framework->GetClientHeight();
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    Eva::EmDrawContext* ctx = draw->GetContext(0);
    Eva::EmShaderContext* sc = ctx->GetShaderContext();
    Eva::EmGeDeviceContext* gdc = ctx->GetGeDeviceContext();
    SceneParameters& sp = getSceneParameter();
    const unsigned int id = m_scene_parameter_id;
    draw->SetFullScreenSize(width, height);
    Eva::EmDrawUtil::SetScreenSize(ctx, width, height);
    unsigned int blend = 0x1220122;
    gdc->SetBlendState(0, reinterpret_cast<const GE::Blend&>(blend));
    gdc->SetBlendState(1, reinterpret_cast<const GE::Blend&>(blend));
    SceneCamera& main_camera = sp.main_camera;
    {
        const Eva::EmFrustum& frustum = main_camera.camera->GetFrustum();
        Eva::EmMatrix view = main_camera.camera->GetViewMatrix();
        Eva::EmMatrix proj = main_camera.camera->GetProjectionMatrix();
        if (m_prev_camera_managed) {
            SceneCamera& dev_camera = sp.dev_camera;
            // The previous cameras take the state of the last frame, or the
            // current one after a change of the screen division.
            if (m_scene_parameters[id].screen_division_dirty) {
                main_camera.copy(main_camera.prev_camera, main_camera.camera);
                dev_camera.copy(dev_camera.prev_camera, dev_camera.camera);
            } else {
                main_camera.copy(main_camera.prev_camera, m_scene_parameters[id].main_camera.unk10);
                dev_camera.copy(dev_camera.prev_camera, m_scene_parameters[id].dev_camera.unk10);
            }
            main_camera.copy(main_camera.unk10, main_camera.camera);
            dev_camera.copy(dev_camera.unk10, dev_camera.camera);
            m_scene_parameters[id].screen_division_dirty = 0;
        }
        if (m_projection_offset_x != 0.0f || m_projection_offset_y != 0.0f) {
            // Move the projection centre by an offset in pixels of 1280 x 720.
            float n = frustum.near_clip;
            float half_height = tanf(frustum.fov_y * 0.5f) * n;
            float half_width = half_height * frustum.aspect;
            float f = frustum.far_clip;
            float x = m_projection_offset_x * (1.0f / 1280.0f) * half_width * 2.0f;
            float y = m_projection_offset_y * (1.0f / 720.0f) * half_height * 2.0f;
            float top = half_height - y;
            float bottom = -half_height - y;
            float right = half_width - x;
            float left = -half_width - x;
            const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
            proj.Row(0) = identity.Row(0);
            proj.Row(1) = identity.Row(1);
            proj.Row(2) = identity.Row(2);
            proj.Row(3) = identity.Row(3);
            proj.m[0][0] = (n + n) / (right - left);
            proj.m[1][1] = (n + n) / (top - bottom);
            proj.m[2][0] = (left + right) / (left - right);
            proj.m[2][1] = (top + bottom) / (bottom - top);
            proj.m[2][2] = f / (f - n);
            proj.m[2][3] = 1.0f;
            proj.m[3][2] = n * f / (n - f);
            proj.m[3][3] = 0.0f;
        }
        if (m_prev_camera_enabled) {
            Eva::EmMatrix prev_view = m_scene_parameters[id].main_camera.prev_camera->GetViewMatrix();
            Eva::EmMatrix prev_proj = m_scene_parameters[id].main_camera.prev_camera->GetProjectionMatrix();
            sc->SetViewMatrixPrev(prev_view);
            sc->SetProjectionMatrixPrev(prev_proj);
        } else {
            sc->SetViewMatrixPrev(view);
            sc->SetProjectionMatrixPrev(proj);
        }
        sc->SetWorldMatrix(Eva::EmMathConst::mIdentity);
        sc->SetViewMatrix(view);
        sc->SetProjectionMatrix(proj);
    }
    gdc->SetAlphaTestState(0);
    gdc->SetAlphaTestFunc(static_cast<Eva::EmCmpType>(8), 0);
    gdc->SetColorBufferMask(0xf);
    gdc->SetColorBufferMaskMrt(0xf, 1);
    gdc->SetZBufferState(0, 0);
    ApplySystemTimeShaderConstant(ctx);
    {
        float near_clip, far_clip;
        sc->GetNearFar(near_clip, far_clip);
        float screen[4] = { static_cast<float>(width), static_cast<float>(height), near_clip, far_clip };
        gdc->SetVertexShaderConstantF(0x2b, screen, 1);
    }

    GameRenderPass* render_pass = GameRenderPass::GetInstancePtr();
    if (m_cast_reflect_map == 1) {
        setCanvasTexture(ctx, m_sampler, render_pass->GetTextureHandle(static_cast<CanvasId>(4)), 8, 0);
    }
    if (m_cast_refract_map == 1) {
        setCanvasTexture(ctx, m_sampler, render_pass->GetTextureHandle(static_cast<CanvasId>(1)), 6, 1);
    }
    {
        unsigned int handle = render_pass->GetTextureHandle(static_cast<CanvasId>(5));
        if (m_large_scene_texture) handle = render_pass->GetTextureHandle(static_cast<CanvasId>(6));
        if (handle != 0xffffffff) {
            Eva::EmCanvasPortfolio::GetInstance()->SetTexture(ctx, 12, handle);
            m_sampler.SetSampler(ctx, 12, 2, static_cast<GE::ShaderStage>(4));
        }
    }
    {
        unsigned int handle = render_pass->GetTextureHandle(static_cast<CanvasId>(0));
        Eva::EmCanvasPortfolio::GetInstance()->SetTexture(ctx, 7, handle);
        m_sampler.SetSampler(ctx, 7, 3, static_cast<GE::ShaderStage>(4));
    }
    {
        // Raise the shadow bias while the camera is close to its target.
        float bias = m_scene_parameters[id].shadow_param.unk44;
        const Eva::EmVector& position = main_camera.camera->GetPosition();
        Eva::EmVector d = main_camera.camera->GetInterest() - position;
        float distance = d.x * d.x + d.y * d.y + d.z * d.z;
        if (distance < 9.0f) {
            m_scene_parameters[id].shadow_param.unk44 += (9.0f - distance) * 0.0004f;
        }
        System::RenderSettingDesc desc;
        System::RenderSettings::GetDesc(desc);
        float size = static_cast<float>(1024 << desc.unk0c);
        sc->SetShadowMapParameter(size > 1.0f ? size : 1.0f, m_scene_parameters[id].shadow_param.unk44, m_scene_parameters[id].shadow_param.unk48, 1);
        m_scene_parameters[id].shadow_param.unk44 = bias;
    }
    setCanvasTexture(ctx, m_sampler, render_pass->GetTextureHandle(static_cast<CanvasId>(2)), 10, 1);
    m_sampler.SetSampler(ctx, 5, 1, static_cast<GE::ShaderStage>(4));
    LightingInterface::GetInstancePtr()->Apply(ctx, 1, Eva::EmMathConst::vW, 0, 0);
    ApplyEnvToonTexture(ctx);
    m_noise.SetNoiseTexture(ctx, m_noise_texture_id);

    if (m_scene_parameters[id].fog.enable && !m_not_draw_fog) {
        sc->SetFogEnable(m_scene_parameters[id].fog.enable, &m_scene_parameters[id].fog.near_z, &m_scene_parameters[id].fog.far_z, &m_scene_parameters[id].fog.color, &m_scene_parameters[id].fog.unk20, 0);
    } else {
        float near_z = 1000.0f;
        float far_z = 2000.0f;
        sc->SetFogEnable(m_scene_parameters[id].fog.enable, &near_z, &far_z, &Eva::EmMathConst::vOne, &Eva::EmMathConst::vZero, 0);
    }
    if (m_scene_parameters[id].height_fog.enable && !m_not_draw_fog) {
        float base = 0.0f;
        if (m_scene_parameters[id].height_fog.unk04) base = m_scene_parameters[id].main_camera.camera->GetPosition().y;
        sc->SetHeightFog(base + m_scene_parameters[id].height_fog.range[0], base + m_scene_parameters[id].height_fog.range[1], m_scene_parameters[id].height_fog.range[2],
                         m_scene_parameters[id].height_fog.range[3]);
        float colors[8] = { m_scene_parameters[id].height_fog.color.x, m_scene_parameters[id].height_fog.color.y, m_scene_parameters[id].height_fog.color.z, 1.0f,
                            m_scene_parameters[id].height_fog.unk30.x, m_scene_parameters[id].height_fog.unk30.y, m_scene_parameters[id].height_fog.unk30.z, 1.0f };
        gdc->SetPixelShaderConstantF(0x6c, colors, 2);
    } else {
        sc->SetHeightFog(-900.0f, -1000.0f, m_scene_parameters[id].height_fog.range[2], m_scene_parameters[id].height_fog.range[3]);
    }
    sc->ApplyFogParameter();

    if (m_frustum_culling) {
        Eva::EmMatrix view, proj;
        sc->GetViewMatrix(view);
        sc->GetProjectionMatrix(proj);
        Eva::EmFrustum frustum;
        frustum.SetPerspectiveLH(proj);
        ctx->SetFrustumCullingEnable(1, &frustum, &view);
    } else {
        ctx->SetFrustumCullingEnable(0, nullptr, nullptr);
    }
    ctx->GetShaderContext()->SetMrtGlareEnable(0, nullptr, nullptr, nullptr, 0);
    sc->ApplyMrtGlare(0);
    sc->SetMrtDepthEnable(0, nullptr, nullptr, 1);
    if (GameRenderPass::GetInstancePtr()) {
        GameRenderPass::GetInstancePtr()->DisposableBufferMgr().BeginRegisteringRequest();
    }
    GameRenderPass::GetInstancePtr()->MirrorDrawContext();
}

void Scene::PreRenderMain() {
    Eva::EmDrawContext* ctx = Eva::EmDraw::GetInstance()->GetContext(0);
    Eva::EmShaderContext* sc = ctx->GetShaderContext();
    Eva::EmGeDeviceContext* gdc = ctx->GetGeDeviceContext();
    SceneParameters& sp = getSceneParameter();
    applyDfdAutoAdjustment(ctx, sp.dfd_auto_adjustment);
    applyShimmerDofParameter(ctx, sp.shimmer_dof);
    {
        Eva::EmVector scale(1.0f, 1.0f, 1.0f, 1.0f);
        Eva::EmVector offset(0.0f, 0.0f, 0.0f, 1.0f);
        Eva::EmVector color(0.0f, 0.0f, 0.0f, 1.0f);
        sc->SetFadeColor(scale, offset, color, 0.0f, 0);
    }
    if (m_env_map) {
        m_env_map->SetTexture(ctx, 5, 0);
        m_sampler.SetSampler(ctx, 5, 0, static_cast<GE::ShaderStage>(4));
    }
    System::RenderSettingDesc desc;
    System::RenderSettings::GetDesc(desc);
    if (desc.unk0c <= 0) {
        sp.shadow_param.unk10.r = 1.0f;
        sp.shadow_param.unk10.g = 1.0f;
        sp.shadow_param.unk10.b = 1.0f;
    }
    gdc->SetVertexShaderConstantF(0x31, &sp.shadow_param.unk10.r, 1);
    {
        float shadow_far = m_shadow.getShadowFar();
        float sf[4] = { shadow_far * sp.shadow_param.unk40, shadow_far, 0.0f, 0.0f };
        ctx->GetGDC()->SetPixelShaderConstantF(0x82, sf, 1);
    }
    sc->SetShadowMapColor(*reinterpret_cast<const Eva::EmColor*>(&sp.shadow_param.unk10), 0);
    m_grass_action.PreRenderMain(ctx);
    {
        Eva::EmShaderContext* sc2 = ctx->GetShaderContext();
        const GlareParam* g = &getSceneParameter().glare;
        if (g) {
            sc2->SetMrtGlareEnable(1, &g->unk00, &g->color, &g->unk20, 0);
        } else {
            sc2->SetMrtGlareEnable(0, nullptr, nullptr, nullptr, 0);
        }
    }
    sc->ApplyMrtGlare(0);
    sc->SetMrtDepthEnable(0, nullptr, nullptr, 1);
    gdc->SetPixelShaderConstantF(0x6a, &sp.glare_chara.r, 1);
    GameRenderPass::GetInstancePtr()->MirrorDrawContext();
}

void Scene::Finalize() {
    ResetCharaSubBufferDraw();
    ResetEffectEdgeParam();
    m_small_scene_type = static_cast<SmallSceneType>(0);
    m_large_scene_type = static_cast<LargeSceneType>(0);
    m_bg_transparent = 0;
    m_cast_reflect_map = 1;
    m_cast_shadow_map = 1;
    m_not_draw_fog = 0;
    for (int i = 0; i < 2; ++i) {
        m_scene_parameters[i].bg_fill = BgFillParam();
        m_scene_parameters[i].bg_fill_pe = BgFillParam();
    }
    FinalizeLight();
    m_grass_action.Finalize();
    m_env_toon.Finalize();
    m_noise.Finalize();
    m_sampler.Finalize();
    if (SingletonObjList* singletons = m_singletons) {
        delete singletons;
        m_singletons = nullptr;
    }
}

void Scene::Initialize(const InitConfig& config) {
    Eva::EmShaderContext* sc = Eva::EmDraw::GetInstance()->GetContext(0)->GetShaderContext();
    m_init_flags = config.flags;
    SingletonObjList* singletons = XG_NEW SingletonObjList(8);
    m_singletons = singletons;
    singletons->push_back(XG_NEW SingletonObj<LightingInterface>(XG_NEW LightingInterface()));
    LightingInterface::InitConfig light_cfg;
    light_cfg.value = config.flags;
    LightingInterface::GetInstancePtr()->Initialize(light_cfg);
    LightingInterface* lighting = LightingInterface::GetInstancePtr();
    Eva::EmVector one = Eva::EmMathConst::vOne;
    lighting->SetHemiSphere(0, one, one, one);
    lighting->SetRimColor(one, 0.0f, 1.0f);
    lighting->SetHemiSphere(1, one, one, one);
    Eva::EmVector sky(0.5f, 0.65f, 0.75f, 0.6f);
    Eva::EmVector side(0.826f, 0.697f, 0.573f, 0.6f);
    Eva::EmVector ground(1.0f, 0.789f, 0.642f, 1.2f);
    lighting->SetHemiSphere(2, sky, side, ground);
    m_grass_action.Initialize();
    m_env_toon.Initialize();
    m_env_toon_enabled = 1;
    m_noise.Initialize();
    m_sampler.Initialize(4);
    m_sampler.CreateSampler(0, static_cast<Eva::EmTextureAddress>(3), static_cast<Eva::EmTextureAddress>(3),
                            static_cast<Eva::EmTextureFilter>(2), static_cast<Eva::EmTextureFilter>(2),
                            static_cast<Eva::EmTextureFilter>(2));
    m_sampler.CreateSampler(1, static_cast<Eva::EmTextureAddress>(3), static_cast<Eva::EmTextureAddress>(3),
                            static_cast<Eva::EmTextureFilter>(1), static_cast<Eva::EmTextureFilter>(1),
                            static_cast<Eva::EmTextureFilter>(1));
    m_sampler.CreateSampler(2, static_cast<Eva::EmTextureAddress>(1), static_cast<Eva::EmTextureAddress>(1),
                            static_cast<Eva::EmTextureFilter>(2), static_cast<Eva::EmTextureFilter>(2),
                            static_cast<Eva::EmTextureFilter>(2));
    m_sampler.CreateSampler(3, static_cast<Eva::EmTextureAddress>(4), static_cast<Eva::EmTextureAddress>(4),
                            static_cast<Eva::EmTextureFilter>(2), static_cast<Eva::EmTextureFilter>(2),
                            static_cast<Eva::EmTextureFilter>(2), static_cast<Eva::EmTexCmpType>(4),
                            Eva::EmColor32(0xffffffff));
    m_clear_color = one;
    m_prev_camera_enabled = 0;
    m_prev_camera_managed = 0;
    m_cast_shadow_map = 1;
    m_cast_reflect_map = 1;
    m_cast_refract_map = 1;
    m_cast_velocity_map = 0;
    m_frustum_culling = 1;
    m_disp_axes = 0;
    m_disp_grid = 0;
    m_grid_num = 10;
    m_env_toon_texture_id = -1;
    m_noise_texture_id = -1;
    m_bg_transparent = 0;
    m_unk1ad8 = 1;
    m_small_scene_type = static_cast<SmallSceneType>(0);
    m_unk1ae8 = 1;
    m_light_index = 0;
    m_env_map = nullptr;
    m_large_scene_type = static_cast<LargeSceneType>(0);
    m_effect_edge_common.unk00 = m_unk1ad8;
    for (unsigned int i = 0; i < 32; ++i) {
        m_effect_edges[i].enabled = 0;
        m_effect_edges[i].param = i;
    }
    for (unsigned int i = 0; i < 32; ++i) {
        m_chara_sub_buffer_assignments[i] = i;
    }
    sc->SetElapsedTime(reinterpret_cast<const Eva::EmTuple&>(Eva::EmMathConst::vZero));
    for (int i = 0; i < 2; ++i) {
        SceneParameters& sp = m_scene_parameters[i];
        sp.amb_ocl_color = one;
        Eva::EmVector dir = Eva::EmMathConst::vOne;
        Eva::EmLight* l0 = lighting->AddLight(0, 0, 0);
        sp.lights[0] = l0;
        sp.lights[1] = nullptr;
        lighting->SetMainCharaLight(l0);
        sp.bg_light = lighting->AddLight(1, 0, 0);
        Eva::EmColor white;
        white.r = 1.0f; white.g = 1.0f; white.b = 1.0f; white.a = 1.0f;
        for (int j = 0; j < 2; ++j) {
            if (sp.lights[j]) {
                sp.lights[j]->m_direction = dir;
                sp.lights[j]->m_diffuse = white;
                sp.lights[j]->m_specular = white;
                sp.light_dirs[j].direction = dir;
            }
        }
        sp.bg_light->m_direction = dir;
        sp.bg_light->m_diffuse = white;
        sp.bg_light->m_specular = white;
        sp.fog.enable = 1;
        sp.fog.color = one;
        sp.fog.unk20 = one;
        sp.fog.near_z = 10.0f;
        sp.fog.far_z = 20.0f;
        sp.height_fog.enable = 1;
        sp.height_fog.unk04 = 1;
        sp.height_fog.range[0] = 10.0f;
        sp.height_fog.range[1] = 0.0f;
        sp.height_fog.range[2] = 10.0f;
        sp.height_fog.range[3] = 20.0f;
        sp.shadow_param.unk44 = 0.00006f;
        sp.shadow_param.perspective = 1;
        sp.shadow_param.lispsm = 0;
        sp.shadow_param.unk48 = 1.0f;
        sp.shadow_param.shadow_far = 60.0f;
        sp.shadow_param.unk40 = 0.9f;
        sp.shadow_param.ortho_proj_scale = 20.0f;
        sp.shadow_param.adjust_near_clip_coeff = 0.0f;
        sp.shadow_param.adjust_near_clip_threshold = 0.85f;
        sp.shadow_param.scene_aabb_enable = 0;
        sp.shadow_param.scene_aabb_min.Set(10000.0f, 10000.0f, 10000.0f, 1.0f);
        sp.shadow_param.scene_aabb_max.Set(-10000.0f, -10000.0f, -10000.0f, 1.0f);
        sp.shadow_param.force_scene_min_y = 0;
        sp.shadow_param.scene_min_y = -10000.0f;
        Eva::EmVector z = Eva::EmMathConst::vZero;
        sp.glare_chara = *reinterpret_cast<const Eva::EmColor*>(&z);
        sp.dfd_auto_adjustment.enable = 0;
        sp.dfd_auto_adjustment.v0 = 0.0f;
        sp.dfd_auto_adjustment.v1 = 0.0f;
        sp.dfd_auto_adjustment.v2 = 0.0f;
        sp.dfd_auto_adjustment.v3 = 0.0f;
        sp.bg_fill = BgFillParam();
        sp.bg_fill_pe = BgFillParam();
        sp.hud_chara_edge.enable = 0;
        sp.hud_chara_edge.mode = 0;
        sp.hud_chara_edge.unk08 = 3.0f;
        sp.hud_chara_edge.unk0c = 6.0f;
        sp.hud_chara_edge.unk10 = 5.0f;
        sp.hud_chara_edge.unk14 = 50.0f;
        sp.hud_chara_edge.color.Set(0.698f, 1.0f, 0.292f, 1.0f);
        for (int j = 0; j < 32; ++j) sp.hud_chara_edge.flags[j] = 0;
        sp.shimmer_dof = ShimmerDOFParam();
        sp.filter.v[1] = 0.99945f;
        sp.filter.v[2] = 1.0f;
        sp.filter.v[3] = 1.0f;
        sp.filter.v[0] = 0.0f;
    }
    ScreenDivisionParam sdiv;
    sdiv.num = 1;
    sdiv.angle = 1.57079637f;
    m_screen_division = sdiv;
    unsigned int zero_id = 0;
    ChangeSceneParameter(zero_id);
}

int Scene::IsFullScreenBlurEnabled(unsigned int screen) const {
    PostFx::PostFxState_Yebis state;
    if (getPostFxState(state, screen)) {
        return state.full_screen_blur_enable;
    }
    return 0;
}

void Scene::SetMrtGlare(Eva::EmDrawContext* context, GlareTarget target) {
    Eva::EmShaderContext* sc = context->GetShaderContext();
    SceneParameters& sp = getSceneParameter();
    const GlareParam* g = nullptr;
    switch (target) {
    case 0: g = &sp.glare; break;
    case 1: g = &sp.glare_vfx; break;
    default: break;
    }
    if (g) {
        sc->SetMrtGlareEnable(1, &g->unk00, &g->color, &g->unk20, 0);
    } else {
        sc->SetMrtGlareEnable(0, nullptr, nullptr, nullptr, 0);
    }
}

void Scene::UpdateCamera() {
    Afx::IFramework* fw = Afx::IFramework::GetInstance();
    SceneParameters& sp = getSceneParameter();
    float aspect = static_cast<float>(fw->GetViewportWidth()) / static_cast<float>(fw->GetViewportHeight());
    sp.main_camera.camera->SetAspect(aspect);
    sp.main_camera.camera->Calculate();
}

void Scene::applyShimmerDofParameter(Eva::EmDrawContext* context, const ShimmerDOFParam& param) {
    Eva::EmShaderContext* sc = context->GetShaderContext();
    ShimmerDOFParam local;
    if (param.enable) local = param;
    float c[4] = { local.v, 0.0f, 0.0f, 0.0f };
    sc->SetPixelShaderConstantF(static_cast<Eva::EmPshConst>(4), c, 1);
}

void Scene::ResetEffectEdgeParam() {
    for (int i = 0; i < 32; ++i) {
        m_effect_edge_params[i] = EffectEdgeParam();
    }
}

void Scene::SetVFXLightDir(float x, float y, float z) {
    Eva::EmVector dir(x, y, z, 0.0f);
    normalizeScene(dir);
    getSceneParameter().vfx_light.direction.v = dir.v;
}

void Scene::SetVFXLightRotDir(float pitch, float yaw) {
    Eva::EmMatrix rotation;
    sub_18003e920(&rotation, pitch * 0.017453292f, yaw * 0.017453292f, 0.0f);
    getSceneParameter().vfx_light.direction.v = rotatedSceneLightDirection(rotation).v;
    getSceneParameter().vfx_light.rot_dir.Set(pitch, yaw, 0.0f, 0.0f);
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
