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

void GameRenderPass::InitializePostFx(float frame_rate, unsigned int flags) {
    PostFxInterface* postfx = PostFxInterface::GetInstancePtr();
    if (!postfx) return;
    if (Scene* scene = Scene::GetInstancePtr()) {
        scene->EnablePrevCamera(1);
        scene->EnablePrevCameraManaging(1);
    }
    m_postfx_config.color_canvas = GetColorBufferHandle(0);
    m_postfx_config.unk04 = GetColorBufferHandle(5);
    m_postfx_config.unk08 = GetColorBufferHandle(4);
    m_postfx_config.unk0c = GetColorBufferHandle(1);
    m_postfx_config.depth_canvas = GetDepthBufferHandle(0);
    m_postfx_config.flags = flags;
    m_postfx_config.unk18 = 1;
    m_postfx_config.unk1c = GetColorBufferHandle(2);
    GameRenderPassState state;
    m_state_mgr->GetCurrentState(state);
    m_postfx_config.unk20 = flags == 1;
    m_postfx_config.unk24 = 1;
    for (unsigned int i = 0; i < 3; ++i) {
        m_postfx_config.SetScreenCanvases(i, GetColorBufferHandle(0xf3 + i), GetDepthBufferHandle(0));
    }
    m_postfx_config.unk8c = 1;
    unsigned int canvas = GetColorBufferHandle(6);
    m_postfx_config.unk90 = canvas;
    m_postfx_config.unk94 = canvas;
    m_postfx_config.get_camera = getMainCamera;
    m_postfx_config.get_prev_camera = getMainPrevCamera;
    m_postfx_config.frame_rate = frame_rate;
    m_postfx_config.unkac = 0.5f;
    m_postfx_config.unkb0 = 1.0f;
    m_postfx_config.unkb4 = 0.5f;
    m_postfx_config.unkb8 = 1.0f;
    m_postfx_config.unkbc = 1.0f;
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
    unsigned int canvas = GetColorBufferHandle(0);
    type0.color_canvas = canvas;
    type0.union_source_canvas = canvas;
    canvas = GetColorBufferHandle(3);
    type0.normal_canvas = canvas;
    type0.edge_source_canvas = canvas;
    type0.depth_canvas = GetDepthBufferHandle(0);
    type0.unit_num = 0x20;
    type0.division_x = 1;
    type0.division_y = 1;
    type0.rotate = 0;
    type0.use_union_technique = 1;
    type0.union_technique = 0xc4;
    type0.union_offset = 0.5f;
    type0.union_unk = 0.5f;
    for (int i = 0xac; i < 0xcc; ++i) {
        canvas = GetColorBufferHandle(i);
        if (canvas != 0xffffffff) canvases0.push_back(canvas);
    }
    type0.canvases = &canvases0;

    PortraitTypeParams& type1 = m_portrait_config.types[1];
    canvas = GetColorBufferHandle(0);
    type1.color_canvas = canvas;
    type1.union_source_canvas = canvas;
    canvas = GetColorBufferHandle(3);
    type1.normal_canvas = canvas;
    type1.edge_source_canvas = canvas;
    type1.depth_canvas = GetDepthBufferHandle(0);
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
        canvas = GetColorBufferHandle(i);
        if (canvas != 0xffffffff) canvases1.push_back(canvas);
    }
    type1.canvases = &canvases1;

    PortraitTypeParams& type2 = m_portrait_config.types[2];
    canvas = GetColorBufferHandle(0);
    type2.color_canvas = canvas;
    type2.union_source_canvas = canvas;
    canvas = GetColorBufferHandle(3);
    type2.normal_canvas = canvas;
    type2.edge_source_canvas = canvas;
    type2.depth_canvas = GetDepthBufferHandle(0);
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
    type2.translate = Eva::EmVector(0.0f, 0.023f, 0.106f, 0.0f);
    type2.rotate_angle = Eva::EmVector(0.08f, 0.0f, 0.0f, 0.0f);
    type2.lerp = 0.45f;
    for (int i = 0xd4; i < 0xdc; ++i) {
        canvas = GetColorBufferHandle(i);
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
    m_portrait_config = PortraitInitConfig();
}

// GUESS: the menu loading screen looks its canvases up with its own helpers.
static inline unsigned int menuColorBuffer(unsigned int id) {
    RenderPass::CanvasInfo* info = RenderPass::g_canvas_helper.m_list.GetColorBufferInfo(id);
    return !info ? 0xffffffff : info->m_handle;
}
static inline unsigned int menuDepthBuffer(unsigned int id) {
    RenderPass::CanvasInfo* info = RenderPass::g_canvas_helper.m_list.GetDepthBufferInfo(id);
    return !info ? 0xffffffff : info->m_handle;
}

void GameRenderPass::InitializeMenuLoadVS() {
    MenuLoadVSConfig& canvases = m_menu_load_vs_config;
    canvases.c00 = menuColorBuffer(0xf6);
    canvases.c01 = menuColorBuffer(0xf6);
    canvases.c02 = menuColorBuffer(0xf6);
    canvases.c03 = canvases.c00;
    canvases.c04 = canvases.c01;
    canvases.c05 = canvases.c02;
    canvases.c06 = menuColorBuffer(0xf7);
    canvases.c07 = menuColorBuffer(0xf7);
    canvases.c08 = menuColorBuffer(0xf7);
    canvases.c09 = canvases.c06;
    canvases.c10 = canvases.c07;
    canvases.c11 = canvases.c08;
    canvases.c12 = menuDepthBuffer(0);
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
        if (helper) helper->~CanvasHelperBase();
        RenderPass::SetCanvasHelper(nullptr);
    }
}

void GameRenderPass::createSampler() {
    RenderPass::ClearSamplerSettings();
    for (int i = 0; i < 4; ++i) {
        const RenderPass::SamplerSetting& setting = RenderPass::g_sampler_settings[i];
        RenderPass::AddSampler(RenderPass::SamplerDesc(setting.address_u, setting.address_v, setting.filter_min,
                                                      setting.filter_mag, setting.filter_mip));
    }
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
