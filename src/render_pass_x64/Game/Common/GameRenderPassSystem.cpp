// XG::Game::Common::GameRenderPass, second source file: the render pass
// system's lifetime (Start/Stop), per-frame rendering and the subsystems that
// render through it. GUESS: file name. The DLL keeps these functions apart
// from the rest of the class, and code inlined into both halves only matches
// when they are compiled separately.
#include "Game/Common/GameRenderPass.h"
#include "Afx/IFramework.h"
#include "Eva/EmCanvas.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmDrawUtil.h"
#include "Eva/EmShaderContext.h"
#include "Eva/EmTask.h"
#include "GE/Device.h"
#include "Game/Common/Scene.h"
#include "Game/Common/LightingInterface.h"
#include "Game/Common/System/RenderSettings.h"

namespace XG {
namespace Game {
namespace Common {

using DynToon::DynToonRendererInterface;
using Eva::EmDraw;
using Eva::EmDrawContext;
using Eva::EmGeDeviceContext;
using Eva::EmShaderContext;
using PostFx::PostFxInterface;
using RenderPass::GetColorBufferHandle;
using RenderPass::GetDepthBufferHandle;

namespace {

// The procedures CallRenderPassSubSceneProcedure runs a callback through, by
// sub scene. GUESS: name; the table is data next to the code.
typedef void (*SubSceneProcedure)(EmDrawContext* context, void (*proc)(EmDrawContext*, void*), void* user);

}  // namespace

extern const SubSceneProcedure g_sub_scene_procedures[23];

// The canvases GetTextureHandle hands out by CanvasId. GUESS: name.
static const unsigned int s_texture_canvases[] = {
    0xf1, 3, 5, 0xf2, 0xdc, 0xe6, 0xe7, 0xe8, 0xe9, 0xea, 0xeb, 0xec, 0xed, 0xee, 0xef, 0xf0,
};

// The camera callbacks of the post effect pass.
static const Eva::EmCamera* getMainCamera() { return Scene::GetInstancePtr()->GetMainCamera(); }
static const Eva::EmCamera* getMainPrevCamera() { return Scene::GetInstancePtr()->GetMainPrevCamera(); }

// The frame argument RenderPass::BeginFrame gets. GUESS.
static inline unsigned int getInitialFrameArg() {
    GameRenderPass* grp = GameRenderPass::GetInstancePtr();
    unsigned int arg = 0;
    if (grp->HasInitialGameRenderPassState()) {
        GameRenderPassState state;
        grp->GetInitialGameRenderPassState(state);
        arg = state.unk48;
    }
    return arg;
}

// The shadow map canvases follow the shadow map size of the render settings.
inline void GameRenderPass::SwapShadowMaps() {
    RenderPass::CanvasInfo* info = RenderPass::g_canvas_helper.m_list.GetColorBufferInfo(0xf1);
    unsigned int color = 0xffffffff;
    if (info) color = info->m_handle;
    info = RenderPass::g_canvas_helper.m_list.GetDepthBufferInfo(4);
    unsigned int depth = 0xffffffff;
    if (info) depth = info->m_handle;
    if (color == 0xffffffff || depth == 0xffffffff) return;

    System::RenderSettingDesc settings;
    System::RenderSettings::GetDesc(settings);

    Eva::EmCanvasDesc desc;
    desc.sample_type = (Eva::EmMultiSampleType)0;
    desc.sample_quality = 0;
    desc.usage = (Eva::EmCanvasUsageId)0;
    desc.format = (Eva::EmCanvasFormatId)1;
    desc.size_mode = 0;
    if (settings.unk0c) {
        desc.width = 0x400 << settings.unk0c;
        desc.height = 0x400 << settings.unk0c;
    } else {
        desc.width = 1;
        desc.height = 1;
    }
    Eva::EmResult result = (Eva::EmResult)0;
    Eva::EmCanvasPortfolio::GetInstance()->RecreateCanvas(color, &desc, result);

    desc.sample_type = (Eva::EmMultiSampleType)0;
    desc.sample_quality = 0;
    desc.usage = (Eva::EmCanvasUsageId)2;
    desc.format = (Eva::EmCanvasFormatId)7;
    desc.size_mode = 0;
    if (settings.unk0c) {
        desc.width = 0x400 << settings.unk0c;
        desc.height = 0x400 << settings.unk0c;
    } else {
        desc.width = 1;
        desc.height = 1;
    }
    result = (Eva::EmResult)0;
    Eva::EmCanvasPortfolio::GetInstance()->RecreateCanvas(depth, &desc, result);
}

void GameRenderPass::Start(unsigned int screen_num) {
    m_screen_num = screen_num;
    m_started = 1;
    m_state_mgr->GetCurrentState(m_initial_state);
    m_has_initial_state = 1;

    if (GameRenderPass* grp = GetInstancePtr()) {
        NGGDesc desc = grp->GetNGGDesc();
        if (!desc.enable) {
            desc.enable = true;
            desc.unk04 = 0;
            desc.unk08 = 1;
            desc.unk0c = 20.0f;
            desc.unk10 = 0;
            desc.unk14 = 0;
            desc.unk18 = 0;
            desc.unk1c = 0;
            desc.unk24 = 0xb4;
            desc.unk28 = 0.05f;
            desc.unk2c = 0.1f;
            desc.unk30 = 0.1f;
            desc.unk34 = 250.0f;
            desc.unk38 = 1.0f;
            desc.unk3c = 0.8f;
            desc.unk40 = 4.0f;
            desc.unk44 = 1.0f;
            desc.unk48 = 400.0f;
            grp->SetNGGDesc(desc);
        }
    }
    createSampler();
    make(screen_num);
    RenderPass::Start(m_task_system, 0x4000, 0x200, 0x7000000);
}

void GameRenderPass::Stop() {
    RenderPass::Stop(m_task_system);
    if (m_task_system) m_task_system->Flush();
    clear();
    destroySampler();
    m_has_initial_state = 0;
    m_screen_num = 0;
    m_started = 0;
}

void GameRenderPass::Execute() {
    if (!m_started) return;
    m_state_mgr->GetCurrentState(m_current_state);
    m_state_mgr->GetCurrentTargetState(m_current_target_state);
    PostFxInterface* postfx = PostFxInterface::GetInstancePtr();
    if (postfx && postfx->IsInitialized()) postfx->UpdateCurFramePostFxState();
    m_task_system->Flush();
    if (postfx && postfx->IsInitialized()) postfx->FeedbackCurFramePostFxState();
    MirrorDrawContext();
}

void GameRenderPass::BeginRender(int mirror) {
    EmDraw* draw = EmDraw::GetInstance();
    EmDrawContext* context = draw->GetContext(0);
    EmShaderContext* shader = context->GetShaderContext();
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    Afx::IFramework* framework = Afx::IFramework::GetInstance();
    unsigned int width = framework->GetClientWidth();
    unsigned int height = framework->GetClientHeight();
    unsigned int x = framework->GetViewportX();
    unsigned int y = framework->GetViewportY();
    unsigned int viewport_width = framework->GetViewportWidth();
    unsigned int viewport_height = framework->GetViewportHeight();
    draw->SetFullScreenSize(width, height);
    Eva::EmDrawUtil::SetScreenSize(context, width, height);
    device->BeginCommandBuffer();
    RenderPass::BeginFrame(context, getInitialFrameArg());
    device->ApplyPrioritySet((Eva::EmPriorityScene)0, 0, (Eva::EmPriorityPass)0, (Eva::EmPriorityUser)0);
    onRenderFirst(context);
    shader->ApplyInitialShaderParameter();
    device->SetZBufferState(1, 1);
    GE::Blend blend = {0x1220122};
    device->SetBlendState(0, blend);
    device->SetCullMode((Eva::EmCullMode)2);
    context->SetMaterialEnable(1);
    context->SetTextureEnable(1);
    shader->SetAmbOclEnable(1, nullptr, 0);
    Eva::EmViewportRange viewport;
    viewport.x = x;
    viewport.y = y;
    viewport.width = viewport_width;
    viewport.height = viewport_height;
    viewport.min_z = 0.0f;
    viewport.max_z = 1.0f;
    device->SetViewport(viewport);
    device->SetPrioritySubScene(device->GetSystemPrioritySubScene((Eva::EmSystemPrioritySubSceneId)0));

    unsigned int num = draw->GetContextNum();
    for (unsigned int i = 1; i < num; ++i) {
        EmDrawContext* sub = draw->GetContext(i);
        EmGeDeviceContext* sub_device = sub->GetGeDeviceContext();
        if (mirror) sub->CopyContext(*context);
        sub_device->BeginCommandBuffer();
    }
}

void GameRenderPass::EndRender() {
    EmDraw* draw = EmDraw::GetInstance();
    EmDrawContext* context = draw->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    RenderPass::EndFrame(context);
    device->EndCommandBuffer();
    unsigned int num = draw->GetContextNum();
    for (unsigned int i = 1; i < num; ++i) draw->GetContext(i)->GetGeDeviceContext()->EndCommandBuffer();
    SwapShadowMaps();
}

void GameRenderPass::MirrorDrawContext() {
    EmDraw* draw = EmDraw::GetInstance();
    EmDrawContext* context = draw->GetContext(0);
    unsigned int num = draw->GetContextNum();
    for (unsigned int i = 1; i < num; ++i) draw->GetContext(i)->CopyContext(*context);
}

void GameRenderPass::CallRenderPassSubSceneProcedure(EmDrawContext* context, RenderPassSubSceneId id,
                                                     void (*proc)(EmDrawContext*, void*), void* user) {
    if (!context || !proc) return;
    GameRenderPassState state;
    m_state_mgr->GetCurrentState(state);
    if (!state.unk50 && id < 23) g_sub_scene_procedures[id](context, proc, user);
}

void GameRenderPass::InitializeDynToonRenderer() {
    DynToonRendererInterface* renderer = DynToonRendererInterface::GetInstancePtr();
    if (!renderer) return;
    m_dyntoon_config.unchange_sampler_state_option = 1;
    m_dyntoon_config.unk00 = 0x10;
    renderer->Initialize(m_dyntoon_config);
    for (int i = 0xb; i <= 0xaa; ++i) {
        unsigned int canvas = GetColorBufferHandle(i);
        if (canvas != 0xffffffff) renderer->RegisterCanvas(canvas);
    }
    m_dyntoon_renderer_initialized = 1;
}

void GameRenderPass::FinalizeDynToonRenderer() {
    m_dyntoon_renderer_initialized = 0;
    DynToonRendererInterface* renderer = DynToonRendererInterface::GetInstancePtr();
    if (renderer && renderer->IsInitialized()) {
        renderer->FreeUsedCanvases();
        renderer->UnregisterAllCanvas();
        renderer->Finalize();
    }
    m_dyntoon_config = DynToonRendererInterface::InitConfig();
}

// GUESS: canvas lookup helpers with !info ? 0xffffffff : info->m_handle branch sense.
static inline unsigned int menuColorBuffer(unsigned int id) {
    RenderPass::CanvasInfo* info = RenderPass::g_canvas_helper.m_list.GetColorBufferInfo(id);
    return !info ? 0xffffffff : info->m_handle;
}
static inline unsigned int menuDepthBuffer(unsigned int id) {
    RenderPass::CanvasInfo* info = RenderPass::g_canvas_helper.m_list.GetDepthBufferInfo(id);
    return !info ? 0xffffffff : info->m_handle;
}

void GameRenderPass::InitializePostFx(float frame_rate, unsigned int flags) {
    PostFxInterface* postfx = PostFxInterface::GetInstancePtr();
    if (!postfx) return;
    if (Scene* scene = Scene::GetInstancePtr()) {
        scene->EnablePrevCamera(1);
        scene->EnablePrevCameraManaging(1);
    }
    m_postfx_config.color_canvas = menuColorBuffer(0);
    m_postfx_config.unk04 = menuColorBuffer(5);
    m_postfx_config.unk08 = menuColorBuffer(4);
    m_postfx_config.unk0c = menuColorBuffer(1);
    m_postfx_config.depth_canvas = menuDepthBuffer(0);
    m_postfx_config.flags = flags;
    m_postfx_config.has_result_buffer = 1;
    unsigned int c2 = menuColorBuffer(2);
    m_postfx_config.last_result_buffer = c2;
    m_postfx_config.last_result_texture = c2;
    GameRenderPassState state;
    m_state_mgr->GetCurrentState(state);
    m_postfx_config.output_to_system_flag0 = (flags == 1);
    m_postfx_config.output_to_system_flag1 = 1;
    for (unsigned int i = 0; i < 3; ++i) {
        if (i < PostFx::PostFxInitConfig::SCREEN_MAX) {
            unsigned int color = menuColorBuffer(0xf3 + i);
            m_postfx_config.screen_color[i] = color;
            m_postfx_config.screen_color2[i] = color;
            m_postfx_config.screen_depth[i] = menuDepthBuffer(0);
        }
    }
    m_postfx_config.output_to_temp_flag = 1;
    unsigned int canvas = menuColorBuffer(6);
    m_postfx_config.last_hud_chara_edge_line_buffer = canvas;
    m_postfx_config.last_hud_chara_edge_line_texture = canvas;
    m_postfx_config.get_camera = getMainCamera;
    m_postfx_config.get_prev_camera = getMainPrevCamera;
    m_postfx_config.frame_rate = frame_rate;
    m_postfx_config.unkbc = 1.0f;
    m_postfx_config.unkb0 = 1.0f;
    m_postfx_config.unkb8 = 1.0f;
    m_postfx_config.unkac = 0.5f;
    m_postfx_config.unkb4 = 0.5f;
    postfx->Initialize(m_postfx_config);
    m_postfx_initialized = 1;
}

void GameRenderPass::FinalizePostFx() {
    PostFxInterface* postfx = PostFxInterface::GetInstancePtr();
    if (postfx && postfx->IsInitialized()) {
        postfx->Finalize(0);
        m_postfx_initialized = 0;
    }
    m_postfx_config = PostFx::PostFxInitConfig();
    Scene::GetInstancePtr()->EnablePrevCamera(0);
}

void GameRenderPass::InitializePortrait() {
    PortraitManager* manager = PortraitManager::GetInstancePtr();
    if (!manager) return;
    std::vector<unsigned int> canvases0;
    std::vector<unsigned int> canvases1;
    std::vector<unsigned int> canvases2;

    PortraitTypeParams& type0 = m_portrait_config.types[0];
    unsigned int canvas = menuColorBuffer(0);
    type0.color_canvas = canvas;
    type0.union_source_canvas = canvas;
    canvas = menuColorBuffer(3);
    type0.normal_canvas = canvas;
    type0.edge_source_canvas = canvas;
    type0.depth_canvas = menuDepthBuffer(0);
    type0.unit_num = 0x20;
    type0.division_x = 1;
    type0.division_y = 1;
    type0.rotate = 0;
    type0.use_union_technique = 1;
    type0.union_technique = 0xc4;
    type0.union_offset = 0.5f;
    type0.union_unk = 0.5f;
    for (int i = 0xac; i < 0xcc; ++i) {
        canvas = menuColorBuffer(i);
        if (canvas != 0xffffffff) canvases0.push_back(canvas);
    }
    type0.canvases = &canvases0;

    PortraitTypeParams& type1 = m_portrait_config.types[1];
    canvas = menuColorBuffer(0);
    type1.color_canvas = canvas;
    type1.union_source_canvas = canvas;
    canvas = menuColorBuffer(3);
    type1.normal_canvas = canvas;
    type1.edge_source_canvas = canvas;
    type1.depth_canvas = menuDepthBuffer(0);
    type1.unit_num = 0x20;
    type1.division_x = 4;
    type1.division_y = 1;
    type1.rotate = 1;
    type1.flip_x = 1;
    type1.use_scale = 1;
    type1.scale = 2.0f;
    type1.use_union_technique = 1;
    type1.union_technique = 0xc4;
    type1.union_offset = 0.4f;
    type1.union_unk = 0.7f;
    for (int i = 0xcc; i < 0xd4; ++i) {
        canvas = menuColorBuffer(i);
        if (canvas != 0xffffffff) canvases1.push_back(canvas);
    }
    type1.canvases = &canvases1;

    PortraitTypeParams& type2 = m_portrait_config.types[2];
    canvas = menuColorBuffer(0);
    type2.color_canvas = canvas;
    type2.union_source_canvas = canvas;
    canvas = menuColorBuffer(3);
    type2.normal_canvas = canvas;
    type2.edge_source_canvas = canvas;
    type2.depth_canvas = menuDepthBuffer(0);
    type2.unit_num = 0x20;
    type2.division_x = 2;
    type2.division_y = 2;
    type2.rotate = 0;
    type2.fit = 0;
    type2.use_uv_rect = 1;
    type2.uv_left = -0.08f;
    type2.uv_top = 0.0f;
    type2.uv_right = 1.08f;
    type2.uv_bottom = 1.14f;
    type2.use_edge_color = 1;
    type2.edge_unk = 1.5f;
    type2.edge_r = 8.417f;
    type2.edge_g = 2.0f;
    type2.edge_b = 0.172f;
    type2.use_dfd = 1;
    type2.dfd_unk0 = 0.0f;
    type2.dfd_unk1 = 1e-5f;
    type2.dfd_unk2 = -0.03f;
    type2.dfd_unk3 = -0.03f;
    type2.use_union_technique = 1;
    type2.union_technique = 0xc4;
    type2.union_offset = 1.5f;
    type2.union_unk = 0.6f;
    type2.translate.Set(0.0f, 0.023f, 0.106f, 0.0f);
    type2.rotate_angle.Set(0.08f, 0.0f, 0.0f, 0.0f);
    type2.lerp = 0.45f;
    for (int i = 0xd4; i < 0xdc; ++i) {
        canvas = menuColorBuffer(i);
        if (canvas != 0xffffffff) canvases2.push_back(canvas);
    }
    type2.canvases = &canvases2;

    manager->Initialize(m_portrait_config);
    m_portrait_initialized = 1;
}

void GameRenderPass::FinalizePortrait() {
    m_portrait_initialized = 0;
    PortraitManager* manager = PortraitManager::GetInstancePtr();
    if (manager && manager->IsInitialized()) manager->Finalize();
    PortraitInitConfig config;
    m_portrait_config = config;
}

void GameRenderPass::InitializeMenuLoadVS() {
    MenuLoadVSConfig& canvases = m_menu_load_vs_config;
    canvases.color_a[0] = menuColorBuffer(0xf6);
    canvases.color_a[1] = menuColorBuffer(0xf6);
    canvases.color_a[2] = menuColorBuffer(0xf6);
    canvases.color_a[3] = canvases.color_a[0];
    canvases.color_a[4] = canvases.color_a[1];
    canvases.color_a[5] = canvases.color_a[2];
    canvases.color_b[0] = menuColorBuffer(0xf7);
    canvases.color_b[1] = menuColorBuffer(0xf7);
    canvases.color_b[2] = menuColorBuffer(0xf7);
    canvases.color_b[3] = canvases.color_b[0];
    canvases.color_b[4] = canvases.color_b[1];
    canvases.color_b[5] = canvases.color_b[2];
    canvases.depth = menuDepthBuffer(0);
    canvases.c13 = menuColorBuffer(6);
    canvases.c14 = canvases.c13;
    m_menu_load_vs_initialized = 1;
}

void GameRenderPass::FinalizeMenuLoadVS() {
    m_menu_load_vs_initialized = 0;
    m_menu_load_vs_config = MenuLoadVSConfig();
}

float GameRenderPass::GetElapsedTime() const {
    if (m_elapsed_time) return m_elapsed_time();
    return 0.0f;
}

unsigned int GameRenderPass::GetTextureHandle(CanvasId id) {
    RenderPass::CanvasInfoList& list = RenderPass::g_canvas_helper.m_list;
    RenderPass::CanvasInfo* info;
    if (id) {
        info = list.GetColorBufferInfo(s_texture_canvases[id]);
    } else if (GE::Engine::GetInstance()->GetDesc()->depth_texture == 1) {
        info = list.GetDepthBufferInfo(4);
    } else {
        info = list.GetColorBufferInfo(0xf1);
    }
    if (!info) return 0xffffffff;
    return info->m_handle;
}

void GameRenderPass::createCanvas(unsigned int, unsigned int) { RenderPass::CreateCanvases(m_init_config.canvas_config); }

void GameRenderPass::releaseCanvas(int) {
    RenderPass::CanvasHelperBase* helper = RenderPass::GetCanvasHelper();
    if (helper == &RenderPass::g_canvas_helper) {
        if (helper) helper->Release(false);
        RenderPass::SetCanvasHelper(nullptr);
    }
}

void GameRenderPass::createSampler() {
    RenderPass::ClearSamplerSettings();
    for (unsigned int i = 0; i < 4; ++i) {
        const RenderPass::SamplerSetting& setting = RenderPass::g_sampler_settings[i];
        RenderPass::AddSampler(RenderPass::SamplerDesc(setting.address_u, setting.address_v, setting.filter_min,
                                                      setting.filter_mag, setting.filter_mip));
    }
}

// The sub scene procedures. Each one sets the draw priority (sub scene and
// pass) and the state the sub scene needs, then runs the callback. GUESS:
// names; they are data in g_sub_scene_procedures only.
typedef void (*SubSceneCallback)(EmDrawContext* context, void* user);

// Builds the model matrix the sky is drawn with. GUESS: role (sub_180025b60).
extern "C" void sub_180025b60(Eva::EmMatrix& out, const Eva::EmVector& up);

void subSceneProc20(EmDrawContext* context, SubSceneCallback proc, void* user) {
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPrioritySubScene(0xd);
    device->SetPriorityPass((Eva::EmPriorityPass)2);
    device->ApplyPriority();
    proc(context, user);
    device->PopPriority();
}

#define CHARA_SUB_BUFFER_PROC(name, pass, tech)                                                  \
    void name(EmDrawContext* context, SubSceneCallback proc, void* user) {                       \
        EmGeDeviceContext* device = context->GetGeDeviceContext();                               \
        if (!Scene::GetInstancePtr()->IsCharaSubBufferDraw()) return;                            \
        device->PushPriority();                                                                  \
        device->SetPrioritySubScene(0xc);                                                        \
        device->SetPriorityPass((Eva::EmPriorityPass)pass);                                      \
        device->ApplyPriority();                                                                 \
        context->SetCommonMaterial(RenderPass::GetTechIndex((RenderPass::RenderTechniqueId)tech)); \
        EmShaderContext* shader = context->GetShaderContext();                                   \
        unsigned int width, height;                                                              \
        EmDraw::GetInstance()->GetFullScreenSize(width, height);                                 \
        float near_clip, far_clip;                                                               \
        shader->GetNearFar(near_clip, far_clip);                                                 \
        float constant[4] = {(float)width, (float)height, near_clip, far_clip};                  \
        context->GetGeDeviceContext()->SetVertexShaderConstantF(0x2b, constant, 1);              \
        proc(context, user);                                                                     \
        device->PopPriority();                                                                   \
    }

CHARA_SUB_BUFFER_PROC(subSceneProc22, 3, 0x46)
CHARA_SUB_BUFFER_PROC(subSceneProc21, 2, 0x3a)

#undef CHARA_SUB_BUFFER_PROC

static inline bool hasHUDCharaEdge(const HUDCharaEdgeParam& param) {
    switch (param.mode) {
    case 0:
        return param.enable != 0;
    case 1:
        for (int flag : param.flags) {
            if (flag) return true;
        }
        break;
    }
    return false;
}

#define HUD_CHARA_EDGE_PROC(name, pass, touch_tech_container, edge_on, edge_off, plain_on, plain_off)           \
    void name(EmDrawContext* context, SubSceneCallback proc, void* user) {                                      \
        EmGeDeviceContext* device = context->GetGeDeviceContext();                                              \
        device->PushPriority();                                                                                 \
        device->SetPrioritySubScene(0x15);                                                                      \
        device->SetPriorityPass((Eva::EmPriorityPass)pass);                                                     \
        device->ApplyPriority();                                                                                \
        GameRenderPassTargetState target_state = GameRenderPass::GetInstancePtr()->GetCurrentTargetStateCopy(); \
        HUDCharaEdgeParam param;                                                                                \
        Scene::GetInstancePtr()->GetHUDCharaEdge(param);                                                        \
        if (touch_tech_container) Eva::EmTechniqueContainer::GetInstance();                                     \
        int enable = *reinterpret_cast<const int*>(&target_state.unk10);                                        \
        if (hasHUDCharaEdge(param)) {                                                                           \
            if (enable)                                                                                         \
                context->SetCommonMaterial(RenderPass::GetTechIndex((RenderPass::RenderTechniqueId)edge_on));   \
            else                                                                                                \
                context->SetCommonMaterial(RenderPass::GetTechIndex((RenderPass::RenderTechniqueId)edge_off));  \
        } else {                                                                                                \
            if (enable)                                                                                         \
                context->SetCommonMaterial(RenderPass::GetTechIndex((RenderPass::RenderTechniqueId)plain_on));  \
            else                                                                                                \
                context->SetCommonMaterial(RenderPass::GetTechIndex((RenderPass::RenderTechniqueId)plain_off)); \
        }                                                                                                       \
        proc(context, user);                                                                                    \
        device->PopPriority();                                                                                  \
    }

HUD_CHARA_EDGE_PROC(subSceneProc02, 3, true, 0x47, 0x48, 0x49, 0x4a)
HUD_CHARA_EDGE_PROC(subSceneProc00, 1, false, 0x3b, 0x3c, 0x3d, 0x3e)
HUD_CHARA_EDGE_PROC(subSceneProc01, 1, false, 0x3f, 0x40, 0x41, 0x42)

#undef HUD_CHARA_EDGE_PROC

static inline __m128 splatX(__m128 v) { return _mm_set1_ps(_mm_cvtss_f32(v)); }
static inline __m128 splatY(__m128 v) { return _mm_set1_ps(_mm_cvtss_f32(_mm_shuffle_ps(v, v, 0x55))); }
static inline __m128 splatZ(__m128 v) { return _mm_set1_ps(_mm_cvtss_f32(_mm_shuffle_ps(v, v, 0xaa))); }
static inline __m128 splatW(__m128 v) { return _mm_set1_ps(_mm_cvtss_f32(_mm_shuffle_ps(v, v, 0xff))); }

static inline __m128 mulRow(__m128 row, const Eva::EmMatrix& m) {
    return _mm_add_ps(_mm_add_ps(_mm_mul_ps(splatX(row), m.r[0]), _mm_mul_ps(splatY(row), m.r[1])),
                      _mm_add_ps(_mm_mul_ps(splatZ(row), m.r[2]), _mm_mul_ps(splatW(row), m.r[3])));
}

static inline Eva::EmMatrix operator*(const Eva::EmMatrix& a, const Eva::EmMatrix& b) {
    __m128 r0 = a.r[0];
    __m128 r1 = a.r[1];
    __m128 r2 = a.r[2];
    __m128 r3 = a.r[3];
    Eva::EmMatrix r;
    r.r[0] = mulRow(r0, b);
    r.r[1] = mulRow(r1, b);
    r.r[2] = mulRow(r2, b);
    r.r[3] = mulRow(r3, b);
    return r;
}

// Draws the sky: no fog, the view matrix without translation, no culling.
void drawSky(EmDrawContext* context, SubSceneCallback proc, void* user) {
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    EmShaderContext* shader = context->GetShaderContext();
    Scene* scene = Scene::GetInstancePtr();
    Eva::EmMatrix view;
    shader->GetViewMatrix(view);
    float sky_near = 1000.0f;
    float sky_far = 2000.0f;
    int fog_enable;
    shader->GetFogEnable(fog_enable);
    float fog_near, fog_far;
    Eva::EmVector fog_color, fog_param;
    shader->GetFogInfo(fog_near, fog_far, fog_color, fog_param);
    float height_a, height_b, height_c, height_d;
    shader->GetHeightFogInfo(height_a, height_b, height_c, height_d);
    int material_enable = context->GetMaterialEnable();
    int texture_enable = context->GetTextureEnable();
    int prev_palette = context->GetPrevPaletteMatrixEnable();
    shader->SetFogEnable(0, &sky_near, &sky_far, &Eva::EmMathConst::vOne, &Eva::EmMathConst::vZero, 0);
    shader->SetHeightFog(-900.0f, -1000.0f, 0.0f, 10000000.0f);
    shader->ApplyFogParameter();
    GameRenderPass::SSPLConfig config = GameRenderPass::GetInstancePtr()->GetCurrentState10();
    if (!config.unk0c) {
        Eva::EmVector up(0.0f, 1.0f, 0.0f, 0.0f);
        Eva::EmMatrix model;
        sub_180025b60(model, up);
        model = model * view;
        shader->SetViewMatrix(model);
    }
    scene->ApplySystemTimeShaderConstant(context);
    device->SetCullMode((Eva::EmCullMode)1);
    device->ApplyCullMode();
    device->SetZBufferState(1, 1);
    device->ApplyZBufferState();
    proc(context, user);
    device->SetCullMode((Eva::EmCullMode)2);
    device->ApplyCullMode();
    shader->SetViewMatrix(view);
    shader->SetFogEnable(fog_enable, &fog_near, &fog_far, &fog_color, &fog_param, 0);
    shader->SetHeightFog(height_a, height_b, height_c, height_d);
    shader->ApplyFogParameter();
    context->SetMaterialEnable(material_enable);
    context->SetTextureEnable(texture_enable);
    device->SetClipPlaneFlag(0);
    context->SetPrevPaletteMatrixEnable(prev_palette);
}

void subSceneProc16(EmDrawContext* context, SubSceneCallback proc, void* user) {
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    context->GetShaderContext();
    device->PushPriority();
    device->SetPrioritySubScene(9);
    device->SetPriorityPass((Eva::EmPriorityPass)1);
    device->ApplyPriority();
    drawSky(context, proc, user);
    device->PopPriority();
}

void subSceneProc17(EmDrawContext* context, SubSceneCallback proc, void* user) {
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    context->GetShaderContext();
    device->PushPriority();
    device->SetPrioritySubScene(8);
    device->SetPriorityPass((Eva::EmPriorityPass)2);
    device->ApplyPriority();
    device->SetStencilBufferState(1);
    context->SetMaterialEnable(0);
    context->SetCommonMaterial(5);
    device->SetColorBufferMaskMrt(0, 0);
    device->SetColorBufferMaskMrt(0, 1);
    proc(context, user);
    device->SetColorBufferMaskMrt(0xf, 0);
    device->SetColorBufferMaskMrt(0xf, 1);
    context->SetMaterialEnable(1);
    device->SetStencilBufferState(0);
    device->PopPriority();
}

// What a shadow map sub scene draws with. GUESS: names.
struct ShadowSubSceneParam {
    int alpha_test;
    RenderPass::RenderTechniqueId tech;
    int unk08;
    unsigned int sub_scene;
    int pass;
};

void drawShadowSubScene(EmDrawContext* context, SubSceneCallback proc, void* user,
                               const ShadowSubSceneParam& param) {
    System::RenderSettingDesc settings;
    System::RenderSettings::GetDesc(settings);
    if (settings.unk0c <= 0 || !Scene::GetInstancePtr()->IsCastShadowMap()) return;
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPrioritySubScene(param.sub_scene);
    device->SetPriorityPass((Eva::EmPriorityPass)param.pass);
    device->ApplyPriority();
    if (param.alpha_test) {
        device->SetAlphaTestFunc((Eva::EmCmpType)7, 0x80);
        device->SetAlphaTestState(1);
    }
    context->SetCommonMaterial(RenderPass::GetTechIndex(param.tech));
    int material_enable = context->GetMaterialEnable();
    int texture_enable = context->GetTextureEnable();
    context->SetMaterialEnable(0);
    if (!param.alpha_test) context->SetTextureEnable(0);
    proc(context, user);
    context->SetMaterialEnable(material_enable);
    if (!param.alpha_test) context->SetTextureEnable(texture_enable);
    if (param.alpha_test) {
        device->SetAlphaTestFunc((Eva::EmCmpType)8, 0);
        device->SetAlphaTestState(0);
    }
    device->PopPriority();
}

#define SHADOW_SUB_SCENE_PROC(name, alpha_test, tech, sub_scene, pass)                          \
    void name(EmDrawContext* context, SubSceneCallback proc, void* user) {               \
        ShadowSubSceneParam param = {alpha_test, (RenderPass::RenderTechniqueId)tech, 0, sub_scene, pass}; \
        drawShadowSubScene(context, proc, user, param);                                         \
    }

SHADOW_SUB_SCENE_PROC(subSceneProc14, 1, 0xc7, 0x1e, 1)
SHADOW_SUB_SCENE_PROC(subSceneProc15, 1, 0xc8, 0x1e, 1)
SHADOW_SUB_SCENE_PROC(subSceneProc08, 1, 0x26, 0xa, 5)
SHADOW_SUB_SCENE_PROC(subSceneProc13, 1, 0x2b, 0xa, 0xa)
SHADOW_SUB_SCENE_PROC(subSceneProc06, 0, 0x22, 0xa, 3)
SHADOW_SUB_SCENE_PROC(subSceneProc04, 1, 0x7e, 0xa, 1)
SHADOW_SUB_SCENE_PROC(subSceneProc09, 1, 0x7f, 0xa, 6)
SHADOW_SUB_SCENE_PROC(subSceneProc11, 0, 0x27, 0xa, 8)
SHADOW_SUB_SCENE_PROC(subSceneProc07, 0, 0x23, 0xa, 4)
SHADOW_SUB_SCENE_PROC(subSceneProc05, 1, 0x25, 0xa, 2)
SHADOW_SUB_SCENE_PROC(subSceneProc10, 1, 0x2a, 0xa, 7)
SHADOW_SUB_SCENE_PROC(subSceneProc12, 0, 0x28, 0xa, 9)

#undef SHADOW_SUB_SCENE_PROC

// The velocity pass: only when the post effects use velocity.
void subSceneProc03(EmDrawContext* context, SubSceneCallback proc, void* user) {
    PostFxInterface* postfx = PostFxInterface::GetInstancePtr();
    if (!postfx || !postfx->IsInitialized() || !postfx->UsesVelocity()) return;
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPrioritySubScene(0x16);
    device->SetPriorityPass((Eva::EmPriorityPass)1);
    device->ApplyPriority();
    Eva::EmTechniqueContainer::GetInstance();
    context->SetCommonMaterial(RenderPass::GetTechIndex((RenderPass::RenderTechniqueId)0x4b));
    int prev_palette = context->GetPrevPaletteMatrixEnable();
    context->SetPrevPaletteMatrixEnable(1);
    proc(context, user);
    context->SetPrevPaletteMatrixEnable(prev_palette);
    device->PopPriority();
}

void subSceneProc19(EmDrawContext* context, SubSceneCallback proc, void* user) {
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPrioritySubScene(0x2f);
    device->SetPriorityPass((Eva::EmPriorityPass)2);
    device->ApplyPriority();
    proc(context, user);
    device->PopPriority();
}

void subSceneProc18(EmDrawContext* context, SubSceneCallback proc, void* user) {
    EmDraw* draw = EmDraw::GetInstance();
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    EmShaderContext* shader = context->GetShaderContext();
    device->PushPriority();
    device->SetPrioritySubScene(0x26);
    device->SetPriorityPass((Eva::EmPriorityPass)1);
    device->ApplyPriority();
    device->SetZBufferState(1, 1);
    device->ApplyZBufferState();
    unsigned int width, height;
    draw->GetFullScreenSize(width, height);
    float near_clip, far_clip;
    shader->GetNearFar(near_clip, far_clip);
    float constant[4] = {0.5f, 0.5f, near_clip, far_clip};
    device->SetVertexShaderConstantF(0x2b, constant, 1);
    device->SetPixelShaderConstantF(0x6f, constant, 1);
    PostFxInterface* postfx = PostFxInterface::GetInstancePtr();
    if (postfx && postfx->IsInitialized() && postfx->UsesOptimizedDepthFactor()) {
        postfx->SetDepthMapDepthFactorShaderConstant(context, (Eva::EmPshConst)0x6e);
    }
    Eva::EmCullMode cull;
    device->GetCullMode(cull);
    device->SetCullMode((Eva::EmCullMode)2);
    device->ApplyCullMode();
    int glare = shader->GetMrtGlareEnable();
    shader->SetMrtGlareEnable(1, nullptr, nullptr, nullptr, 0);
    LightingInterface::GetInstancePtr()->Apply(context, 1, Eva::EmMathConst::vW, 0, 0);
    proc(context, user);
    shader->SetMrtGlareEnable(glare, nullptr, nullptr, nullptr, 0);
    device->SetCullMode(cull);
    device->ApplyCullMode();
    device->PopPriority();
}

const SubSceneProcedure g_sub_scene_procedures[23] = {
    subSceneProc00, subSceneProc01, subSceneProc02, subSceneProc03, subSceneProc04, subSceneProc05,
    subSceneProc06, subSceneProc07, subSceneProc08, subSceneProc09, subSceneProc10, subSceneProc11,
    subSceneProc12, subSceneProc13, subSceneProc14, subSceneProc15, subSceneProc16, subSceneProc17,
    subSceneProc18, subSceneProc19, subSceneProc20, subSceneProc21, subSceneProc22,
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
