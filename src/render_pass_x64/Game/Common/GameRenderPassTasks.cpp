// The tasks of the game's render pass: the procedures the task system runs
// and the functions that set up their states (Make*TaskStates). GUESS: file
// name. The procedures are unnamed in the DLL; each one is named here after
// the label its task state carries.
#include "Afx/IFramework.h"
#include "DynToon/DynToonRendererInterface.h"
#include "Eva/EmCamera.h"
#include "Eva/EmCanvas.h"
#include "Eva/EmCompute.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmDrawUtil.h"
#include "Eva/EmMatrixMath.h"
#include "Eva/EmShaderContext.h"
#include "Eva/EmTask.h"
#include "GE/Device.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Common/GrassActionManager.h"
#include "Game/Common/MatrixProduct.h"
#include "Game/Common/PortraitManager.h"
#include "Game/Common/Scene.h"
#include "Game/Common/SceneMaskStencilMCbFunctor.h"
#include "Game/Common/System/RenderSettings.h"
#include "MassPtcl/MassiveParticlesInterface.h"
#include "PostFx/PostFxInterface.h"
#include "RenderPass/CanvasHelper.h"
#include "RenderPass/RenderPass.h"
#include <cstring>

namespace XG {

namespace Game {
namespace Common {

void SceneMaskStencilApplyingMCbFunctor::Call(Eva::EmDrawContext* context, Eva::EmMaterial*,
                                              Eva::EmMaterialCallbackId) {
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    context->SetStencilObjectModeEnable(1);
    device->SetStencilBufferState(1);
    if (m_chara) {
        device->SetStencilTestFunc(0x80, (Eva::EmCmpType)8, 0x80, 0x80);
        device->SetStencilOperation((Eva::EmStencilOp)1, (Eva::EmStencilOp)1, (Eva::EmStencilOp)3);
    } else {
        device->SetStencilTestFunc(0, (Eva::EmCmpType)8, 0x80, 0x80);
        device->SetStencilOperation((Eva::EmStencilOp)1, (Eva::EmStencilOp)1, (Eva::EmStencilOp)2);
    }
}

}  // namespace Common
}  // namespace Game

namespace RenderPass {

using Afx::IFramework;
using Eva::EmCanvasPortfolio;
using Eva::EmDraw;
using Eva::EmDrawContext;
using Eva::EmGeDeviceContext;
using Eva::EmShaderContext;
using Eva::EmTask;
using Eva::EmTechniqueContainer;
using Game::Common::CharaSubBufferDrawLegacyParam;
using Game::Common::CharaSubBufferDrawParam;
using Game::Common::DecalManager;
using Game::Common::GameRenderPass;
using Game::Common::GameRenderPassState;
using Game::Common::GameRenderPassStateMgr;
using Game::Common::GameRenderPassTargetState;
using Game::Common::HUDCharaEdgeParam;
using Game::Common::MatrixProduct;
using Game::Common::RenderColorBufferId;
using Game::Common::RenderDepthBufferId;
using Game::Common::Scene;
using Game::Common::SceneMaskStencilApplyingMCbFunctor;
using Game::Common::SceneMaskStencilResetMCbFunctor;
using Game::Common::SceneSSPLManager;
using Game::Common::SSPLRenderPassDesc;
using MassPtcl::MassiveParticlesInterface;
using PostFx::PostFxInterface;

static const CharaSubBufferDrawParam::BackType BACK_TRANSPARENT = (CharaSubBufferDrawParam::BackType)1;  // GUESS
static const CharaSubBufferDrawParam::BackType BACK_FINAL = (CharaSubBufferDrawParam::BackType)2;        // GUESS

// The canvases the screens render into follow each other from here.
static const unsigned int SCREEN_CANVAS = 0xf3;
static const unsigned int SCREEN_CANVAS_END = 0xf8;

static inline RenderTaskWork* getWork(EmTask& task) { return static_cast<RenderTaskWork*>(task.GetWork()); }

static inline int techIndex(int id) { return GetTechIndex((RenderTechniqueId)id); }

static inline void setStencilTest(EmGeDeviceContext* device, int ref, int func, unsigned int read_mask,
                                  unsigned int write_mask) {
    device->SetStencilTestFunc(ref, (Eva::EmCmpType)func, read_mask, write_mask);
}

static inline void setStencilOperation(EmGeDeviceContext* device, int fail, int zfail, int pass) {
    device->SetStencilOperation((Eva::EmStencilOp)fail, (Eva::EmStencilOp)zfail, (Eva::EmStencilOp)pass);
}

// GUESS: both lookups; the branch sense differs from GetColorBufferHandle.
static inline unsigned int colorBuffer(unsigned int id) {
    CanvasInfo* info = g_canvas_helper.m_list.GetColorBufferInfo(id);
    return !info ? 0xffffffff : info->m_handle;
}

static inline unsigned int depthBuffer(unsigned int id) {
    CanvasInfo* info = g_canvas_helper.m_list.GetDepthBufferInfo(id);
    return !info ? 0xffffffff : info->m_handle;
}

static __forceinline unsigned int screenColorBuffer(unsigned int index) {
    if (index + SCREEN_CANVAS < SCREEN_CANVAS_END) return colorBuffer(index + SCREEN_CANVAS);
    return 0xffffffff;
}

static __forceinline unsigned int currentScreenCanvas() {
    if (GameRenderPass* grp = GameRenderPass::GetInstancePtr())
        return screenColorBuffer(grp->GetGRPStateMgr()->GetScreenCurrentRenderTargetIndex());
    return 0xffffffff;
}

// GUESS: packs the channels in this order (the shifts show it); EmColor32::Set
// clears and sets one channel after another instead.
static __forceinline unsigned int packChannel(float channel) {
    float value = channel * 255.0f;
    if (value < 0.0f) value = 0.0f;
    unsigned int byte = (unsigned int)value;
    return byte < 0xff ? byte : 0xff;
}

static __forceinline unsigned int packColor(const Eva::EmColor& color) {
    unsigned int r = packChannel(color.r);
    unsigned int g = packChannel(color.g);
    unsigned int b = packChannel(color.b);
    unsigned int a = packChannel(color.a);
    return (a << 24) | ((((((r << 8) | g) << 8)) | b) & 0xffffff);
}

static __forceinline bool hasHUDCharaEdge(const HUDCharaEdgeParam& param) {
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

// Screen size and depth range for the vertex shaders that write depth.
static __forceinline void setScreenAndDepthRange(EmDrawContext* context) {
    EmShaderContext* shader = context->GetShaderContext();
    unsigned int width, height;
    EmDraw::GetInstance()->GetFullScreenSize(width, height);
    float near_clip, far_clip;
    shader->GetNearFar(near_clip, far_clip);
    float constant[4] = {(float)width, (float)height, near_clip, far_clip};
    context->GetGeDeviceContext()->SetVertexShaderConstantF(0x2b, constant, 1);
}

void taskProcPreRenderPhotoMode(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    context->GetGeDeviceContext();
    EmCanvasPortfolio::GetInstance();
    BeginRender(context, work);
    EndRender(context, work);
}

void taskProcPreRenderShadow(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    if (!Scene::GetInstancePtr()->IsCastShadowMap()) return;
    BeginRender(context, work);
    context->GetGDC()->SetAlphaTestFunc((Eva::EmCmpType)7, 0x80);
    context->GetGDC()->SetAlphaTestState(1);
    Game::Common::GrassActionManager& grass = Scene::GetInstancePtr()->GetGrassActionManager();
    grass.PreRenderShadowGrass(context);
    EndRender(context, work);
}

void taskProcClearFarBg(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    context->GetGeDeviceContext();
    EmCanvasPortfolio::GetInstance();
    if (!Scene::GetInstancePtr()->IsFarBgEnabled()) return;
    BeginRender(context, work);
    EndRender(context, work);
}

void taskProcResetFarBg(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    EmCanvasPortfolio::GetInstance();
    if (!Scene::GetInstancePtr()->IsFarBgEnabled()) return;
    BeginRender(context, work);
    float screen_width, screen_height, width, height;
    GetScreenSizeByMode(screen_width, screen_height, width, height, &GetTaskState(work->state_index)->m_post);
    device->SetRenderTarget(2, nullptr);
    device->ApplyRenderTarget();
    device->SetColorBufferMaskMrt(0xf, 2);
    EmTechniqueContainer::GetInstance()->ApplyTechnique(context, 5);
    device->SetStencilBufferState(1);
    setStencilTest(device, 0, 3, 0xc0, 0);
    setStencilOperation(device, 1, 1, 1);
    int z_enable = 0;
    int z_write = 0;
    device->GetZBufferState(z_enable, z_write);
    device->SetZTestFunc((Eva::EmCmpType)8);
    DrawRectanglePositionDepth(context, screen_width, screen_height, width, height, 1.0f, z_enable, z_write);
    device->SetZTestFunc((Eva::EmCmpType)4);
    EndRender(context, work);
}

void taskProcBgTransparent(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    if (!Scene::GetInstancePtr()->IsBgTransparentEnabled()) return;
    GameRenderPassTargetState target_state = GameRenderPass::GetInstancePtr()->GetCurrentTargetStateCopy();
    BeginRender(context, work);
    device->ClearBuffer(0x3f, packColor(target_state.color), 1.0f, 0);
    Scene::GetInstancePtr()->Render(context, 0xc);
    EndRender(context, work);
}

void taskProcBgEdgeLineMask(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    BeginRender(context, work);
    {
        float screen_width, screen_height, width, height;
        GetScreenSizeByMode(screen_width, screen_height, width, height, &GetTaskState(work->state_index)->m_post);
        EmTechniqueContainer::GetInstance()->ApplyTechnique(context, 0x32);
        DrawRectangleColor(context, screen_width, screen_height, width, height, 0.0f, 0.0f, 0xff000000);
        setStencilTest(device, 0x80, 6, 0x80, 0x80);
        setStencilOperation(device, 1, 1, 1);
        DrawRectangleColor(context, screen_width, screen_height, width, height, 0.0f, 0.0f, 0);
    }
    EndRender(context, work);
}

// Techniques of the background edge line, by quality and depth fade.
static const int s_bg_edge_line_techniques[][2] = {
    {0x64, 0x65}, {0x67, 0x68}, {0x69, 0x6a}, {0x6b, 0x6c},
};

void taskProcBgEdgeLine(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    GameRenderPassState state = GameRenderPass::GetInstancePtr()->GetCurrentStateCopy();
    GameRenderPassTargetState target_state = GameRenderPass::GetInstancePtr()->GetCurrentTargetStateCopy();
    if (!state.unk14) return;
    BeginRender(context, work);
    float screen_width, screen_height, width, height;
    GetScreenSizeByMode(screen_width, screen_height, width, height, &GetTaskState(work->state_index)->m_post);
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    int technique = s_bg_edge_line_techniques[target_state.unk24][target_state.unk40 != 0];
    techniques->ApplyTechnique(context, techIndex(technique));
    float constant[2][4];
    constant[0][0] = target_state.color.r;
    constant[0][1] = target_state.color.g;
    constant[0][2] = target_state.color.b;
    constant[0][3] = target_state.unk2c;
    device->SetPixelShaderConstantF(1, constant[0], 1);
    constant[0][0] = target_state.unk44;
    constant[0][1] = target_state.unk48;
    constant[0][2] = target_state.unk4c;
    constant[0][3] = target_state.unk50;
    constant[1][0] = target_state.unk54;
    constant[1][1] = 0.0f;
    constant[1][2] = 0.0f;
    constant[1][3] = 0.0f;
    device->SetPixelShaderConstantF(0x6e, constant[0], 2);
    if (target_state.unk64) {
        constant[0][0] = 0.0f;
        constant[0][1] = target_state.unk70;
        constant[0][2] = target_state.unk6c / (target_state.unk6c - target_state.unk68);
        constant[0][3] = -(1.0f / (target_state.unk6c - target_state.unk68));
        device->SetPixelShaderConstantF(0x70, constant[0], 1);
    } else {
        constant[0][0] = 0.0f;
        constant[0][1] = 0.0f;
        constant[0][2] = 0.0f;
        constant[0][3] = 0.0f;
        device->SetPixelShaderConstantF(0x70, constant[0], 1);
    }
    if (target_state.unk58) {
        constant[0][0] = 0.0f;
        constant[0][1] = 0.0f;
        constant[0][2] = target_state.unk60 / (target_state.unk60 - target_state.unk5c);
        constant[0][3] = -(1.0f / (target_state.unk60 - target_state.unk5c));
        device->SetPixelShaderConstantF(0x71, constant[0], 1);
    } else {
        constant[0][0] = 0.0f;
        constant[0][1] = 0.0f;
        constant[0][2] = 1.0f;
        constant[0][3] = 0.0f;
        device->SetPixelShaderConstantF(0x71, constant[0], 1);
    }
    SetSampler(context, 0, 0, 4);
    DrawRectangleOffsetUVEdge(context, screen_width, screen_height, width, height, target_state.unk28,
                              target_state.unk28, 0.0f, 0.0f);
    EndRender(context, work);
}

static __forceinline void drawBgFill(EmDrawContext* context, float screen_width, float screen_height, float width,
                              float height, const Game::Common::BgFillParam& param) {
    if (param.mode == 1)
        GameRenderPass::DrawRectangleScreenViewPos(context, screen_width, screen_height, width, height, 0.0f, 0.0f);
    else
        DrawRectangleColor(context, screen_width, screen_height, width, height, 0.0f, 0.0f, param.unk0c);
}

void taskProcBgFill(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    GameRenderPassStateMgr* state_mgr = GameRenderPass::GetInstancePtr()->GetGRPStateMgr();
    Scene* scene = Scene::GetInstancePtr();
    PostFxInterface* postfx = PostFxInterface::GetInstancePtr();
    Game::Common::BgFillParam fill;
    Game::Common::BgFillParam fill_pe;
    scene->GetBgFill(fill);
    scene->GetBgFillPe(fill_pe, state_mgr->GetScreenCurrentScreenIndex());
    if (!fill.enable && !fill_pe.enable) return;
    BeginRender(context, work);
    float screen_width, screen_height, width, height;
    GetScreenSizeByMode(screen_width, screen_height, width, height, &GetTaskState(work->state_index)->m_post);
    if (fill.enable) {
        scene->ApplyBgFillParam(context);
        postfx->SetDepthMapDepthFactorShaderConstant(context, (Eva::EmPshConst)0x70);
        drawBgFill(context, screen_width, screen_height, width, height, fill);
    }
    if (fill_pe.enable) {
        scene->ApplyBgFillPeParam(context, state_mgr->GetScreenCurrentScreenIndex());
        postfx->SetDepthMapDepthFactorShaderConstant(context, (Eva::EmPshConst)0x70);
        drawBgFill(context, screen_width, screen_height, width, height, fill_pe);
    }
    GE::Blend blend;
    blend.value = 0x1220122;
    device->SetBlendState(0, blend);
    device->SetBlendState(1, blend);
    EndRender(context, work);
}

void taskProcCharaSubBufferColor(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    EmCanvasPortfolio* portfolio = EmCanvasPortfolio::GetInstance();
    Scene* scene = Scene::GetInstancePtr();
    if (!scene->IsCharaSubBufferDrawBack(BACK_TRANSPARENT) && !scene->IsCharaSubBufferDrawBack(BACK_FINAL)) return;
    BeginRender(context, work);
    if (Eva::EmCanvas* canvas = portfolio->GetCanvas(colorBuffer(5))) {
        canvas->SetRenderTarget(context, 2);
        device->ApplyRenderTarget();
    }
    scene->ApplyEnvToonTexture(context);
    Game::Common::DfdAaParam dfd;
    scene->GetDfdAutoAdjustment(dfd);
    scene->OverrideDfdAutoAdjustment(context, dfd);
    SetSampler(context, 4, 1, 4);
    scene->SetMainCameraWorldPositionVS(context, (Eva::EmVshConst)0xf5);
    Scene::GetInstancePtr()->Render(context, 0xd);
    EndRender(context, work);
}

void taskProcMenuCmnBgBegin(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    BeginRender(context, work);
    device->SetColorBufferMaskMrt(0, 1);
    EndRender(context, work);
}

void taskProcMenuCmnBgEnd(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    BeginRender(context, work);
    device->SetColorBufferMaskMrt(0xf, 1);
    EndRender(context, work);
}

void taskProcColorFilter(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    EmCanvasPortfolio* portfolio = EmCanvasPortfolio::GetInstance();
    BeginRender(context, work);
    float screen_width, screen_height, width, height;
    GetScreenSizeByMode(screen_width, screen_height, width, height, &GetTaskState(work->state_index)->m_post);
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    GameRenderPassState state = GameRenderPass::GetInstancePtr()->GetCurrentStateCopy();
    // The back buffer, or the canvas of the current screen while the view is divided.
    if (!state.divided) {
        device->ResetRenderTarget();
        IFramework* framework = IFramework::GetInstance();
        Eva::EmViewportRange viewport;
        viewport.x = 0;
        viewport.y = 0;
        viewport.width = 0;
        viewport.height = 0;
        viewport.min_z = 0.0f;
        viewport.max_z = 0.0f;
        unsigned int height = framework->GetViewportHeight();
        unsigned int width = framework->GetViewportWidth();
        unsigned int y = framework->GetViewportY();
        unsigned int x = framework->GetViewportX();
        MakeDefaultViewport(viewport, x, y, width, height);
        device->SetViewport(viewport);
    } else {
        portfolio->GetCanvas(currentScreenCanvas())->SetRenderTarget(context, 0);
        device->SetDepthStencil(nullptr);
    }
    device->ApplyRenderTarget();
    portfolio->GetCanvas(state.unk20 ? colorBuffer(0) : currentScreenCanvas())->SetTexture(context, 0);
    SetSampler(context, 0, 0, 4);
    {
        ColorFilterParam filter;
        filter = g_color_filter;
        if (!filter.enable)
            techniques->ApplyTechnique(context, 0x34);
        else
            techniques->ApplyTechnique(context, techIndex(0x1f));
        float constant[4];
        constant[0] = filter.unk04;
        constant[1] = filter.unk08;
        constant[2] = filter.unk0c;
        constant[3] = filter.unk28;
        device->SetPixelShaderConstantF(0x7e, constant, 1);
        constant[0] = filter.unk10;
        constant[1] = filter.unk14;
        constant[2] = filter.unk18;
        device->SetPixelShaderConstantF(0x7f, constant, 1);
        constant[0] = filter.unk1c;
        constant[1] = filter.unk20;
        constant[2] = filter.unk24;
        device->SetPixelShaderConstantF(0x80, constant, 1);
    }
    DrawRectangleBase(context, screen_width, screen_height, width, height, 0.0f, 0.0f);
    EndRender(context, work);
}

void taskProcDepthBufToPfxDepth(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    context->GetGeDeviceContext();
    PostFxInterface* postfx = PostFxInterface::GetInstancePtr();
    int depth_factor = 0;
    if (postfx && postfx->IsInitialized() && postfx->UsesOptimizedDepthFactor()) depth_factor = 1;
    BeginRender(context, work);
    float screen_width, screen_height, width, height;
    GetScreenSizeByMode(screen_width, screen_height, width, height, &GetTaskState(work->state_index)->m_post);
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    techniques->ApplyTechnique(context, techIndex(0x4f));
    float near_clip, far_clip;
    context->GetShaderContext()->GetNearFar(near_clip, far_clip);
    float constant[4] = {screen_width, screen_height, near_clip, far_clip};
    context->GetGeDeviceContext()->SetVertexShaderConstantF(0x2b, constant, 1);
    if (depth_factor) postfx->SetDepthMapDepthFactorShaderConstant(context, (Eva::EmPshConst)0x6e);
    SetSampler(context, 0, 3, 4);
    DrawRectangleBase(context, screen_width, screen_height, width, height, 0.0f, 0.0f);
    EndRender(context, work);
}

void taskProcDrawBackDivided(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    context->GetGeDeviceContext();
    EmCanvasPortfolio* portfolio = EmCanvasPortfolio::GetInstance();
    GameRenderPass* grp = GameRenderPass::GetInstancePtr();
    GameRenderPassState state = grp->GetCurrentStateCopy();
    unsigned int num = grp->GetGRPStateMgr()->GetPresentScreenNum();
    if (!state.divided || num > 2) return;
    BeginRender(context, work);
    float screen_width, screen_height, width, height;
    GetScreenSizeByMode(screen_width, screen_height, width, height, &GetTaskState(work->state_index)->m_post);
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    for (unsigned int i = 0; i < num; ++i) {
        unsigned int index = grp->GetGRPStateMgr()->GetScreenPresentBufferIndex(i);
        const Game::Common::DividedScreenRect& rect = grp->GetGRPStateMgr()->GetDividedScreenRect(i);
        portfolio->GetCanvas(colorBuffer(index + SCREEN_CANVAS))->SetTexture(context, 0);
        techniques->ApplyTechnique(context, 0x16);
        const Game::Common::DividedScreenRect::Vertex* v = rect.vertices;
        DrawRectangleFine(context, screen_width, screen_height, v[0].position[0] * screen_width,
                          v[0].position[1] * screen_height, v[2].position[0] * screen_width,
                          v[2].position[1] * screen_height, v[1].position[0] * screen_width,
                          v[1].position[1] * screen_height, v[3].position[0] * screen_width,
                          v[3].position[1] * screen_height, v[0].texcoord[0], v[0].texcoord[1], v[2].texcoord[0],
                          v[2].texcoord[1], v[1].texcoord[0], v[1].texcoord[1], v[3].texcoord[0], v[3].texcoord[1],
                          0.0f, 0.0f);
    }
    EndRender(context, work);
}

void taskProcEdgeLine(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    EmCanvasPortfolio* portfolio = EmCanvasPortfolio::GetInstance();
    GameRenderPassState state = GameRenderPass::GetInstancePtr()->GetCurrentStateCopy();
    GameRenderPassTargetState target_state = GameRenderPass::GetInstancePtr()->GetCurrentTargetStateCopy();
    if (state.unk24) return;
    BeginRender(context, work);
    float screen_width, screen_height, width, height;
    GetScreenSizeByMode(screen_width, screen_height, width, height, &GetTaskState(work->state_index)->m_post);
    if (Eva::EmCanvas* canvas = portfolio->GetCanvas(colorBuffer(7))) {
        canvas->SetRenderTarget(context, 2);
        device->ApplyRenderTarget();
    }
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    techniques->ApplyTechnique(context, techIndex(0x51));
    // GUESS: the line width scales with the viewport.
    float constant[4];
    Afx::ScreenInfo info = *IFramework::GetInstance()->DoGetScreenInfo(0);
    constant[0] = 0.0f;
    constant[1] = target_state.unk04;
    constant[2] = target_state.unk08;
    constant[3] = target_state.unk0c;
    device->SetPixelShaderConstantF(0x6e, constant, 1);
    info = *IFramework::GetInstance()->DoGetScreenInfo(0);
    float scale_x = (float)(unsigned int)info.viewport_width / 1280.0f;
    float scale_y = (float)(unsigned int)info.viewport_height / 720.0f;
    constant[0] = target_state.unk00 / width * scale_x;
    constant[1] = target_state.unk00 / height * scale_y;
    constant[2] = 0.0f;
    constant[3] = 0.0f;
    device->SetPixelShaderConstantF(0x6f, constant, 1);
    SetSampler(context, 0, 0, 4);
    unsigned int mask;
    device->GetColorBufferMaskMrt(mask, 2);
    device->SetColorBufferMaskMrt(2, 2);
    DrawRectangleBase(context, screen_width, screen_height, width, height, 0.0f, 0.0f);
    device->SetColorBufferMaskMrt(mask, 2);
    device->SetRenderTarget(2, nullptr);
    EndRender(context, work);
}

void taskProcCharaSubBufferEdgeLine(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    Scene* scene = Scene::GetInstancePtr();
    GameRenderPassState state = GameRenderPass::GetInstancePtr()->GetCurrentStateCopy();
    GameRenderPassTargetState target_state = GameRenderPass::GetInstancePtr()->GetCurrentTargetStateCopy();
    if (!scene->IsCharaSubBufferDrawBack(BACK_TRANSPARENT) && !scene->IsCharaSubBufferDrawBack(BACK_FINAL)) return;
    BeginRender(context, work);
    float screen_width, screen_height, width, height;
    GetScreenSizeByMode(screen_width, screen_height, width, height, &GetTaskState(work->state_index)->m_post);
    device->SetRenderTarget(2, nullptr);
    device->ApplyRenderTarget();
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    CharaSubBufferDrawLegacyParam legacy;
    scene->GetCharaSubBufferDrawLegacy(legacy);
    float blend[4] = {legacy.blend, (float)(state.unk24 == 0), 0.0f, 0.0f};
    if (legacy.mode == 0) {
        techniques->ApplyTechnique(context, techIndex(0x76));
    } else if (legacy.mode == 1) {
        techniques->ApplyTechnique(context, techIndex(0x77));
        blend[0] = 2.0f - legacy.blend * 2.0f;
    }
    // GUESS: the line width scales with the viewport.
    float constant[4];
    Afx::ScreenInfo info = *IFramework::GetInstance()->DoGetScreenInfo(0);
    constant[0] = 0.0f;
    constant[1] = target_state.unk04;
    constant[2] = target_state.unk08;
    constant[3] = target_state.unk0c;
    device->SetPixelShaderConstantF(0x6e, constant, 1);
    info = *IFramework::GetInstance()->DoGetScreenInfo(0);
    float scale_x = (float)(unsigned int)info.viewport_width / 1280.0f;
    float scale_y = (float)(unsigned int)info.viewport_height / 720.0f;
    constant[0] = target_state.unk00 / width * scale_x;
    constant[1] = target_state.unk00 / height * scale_y;
    constant[2] = 0.0f;
    constant[3] = 0.0f;
    device->SetPixelShaderConstantF(0x6f, constant, 1);
    device->SetPixelShaderConstantF(0x70, blend, 1);
    SetSampler(context, 0, 0, 4);
    DrawRectangleBase(context, screen_width, screen_height, width, height, 0.0f, 0.0f);
    EndRender(context, work);
}

void taskProcFXAA(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    EmCanvasPortfolio* portfolio = EmCanvasPortfolio::GetInstance();
    BeginRender(context, work);
    {
        float screen_width, screen_height, width, height;
        GetScreenSizeByMode(screen_width, screen_height, width, height, &GetTaskState(work->state_index)->m_post);
        GameRenderPassState state = GameRenderPass::GetInstancePtr()->GetCurrentStateCopy();
        // The back buffer, or the canvas of the current screen while the view is divided.
    if (!state.divided) {
        device->ResetRenderTarget();
        IFramework* framework = IFramework::GetInstance();
        Eva::EmViewportRange viewport;
        viewport.x = 0;
        viewport.y = 0;
        viewport.width = 0;
        viewport.height = 0;
        viewport.min_z = 0.0f;
        viewport.max_z = 0.0f;
        unsigned int height = framework->GetViewportHeight();
        unsigned int width = framework->GetViewportWidth();
        unsigned int y = framework->GetViewportY();
        unsigned int x = framework->GetViewportX();
        MakeDefaultViewport(viewport, x, y, width, height);
        device->SetViewport(viewport);
    } else {
        portfolio->GetCanvas(currentScreenCanvas())->SetRenderTarget(context, 0);
        device->SetDepthStencil(nullptr);
    }
        device->ApplyRenderTarget();
        portfolio->GetCanvas(currentScreenCanvas())->SetTexture(context, 0);
        EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
        device->SetAlphaTestState(0);
        techniques->ApplyTechnique(context, techIndex(0x81));
        SetSampler(context, 0, 0, 4);
        DrawRectangleBase(context, screen_width, screen_height, width, height, 0.0f, 0.0f);
        device->SetAlphaTestState(0);
    }
    EndRender(context, work);
}

void taskProcFlatNormalDepthMap(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    context->GetGeDeviceContext();
    GameRenderPassState state = GameRenderPass::GetInstancePtr()->GetCurrentStateCopy();
    GameRenderPassTargetState target_state = GameRenderPass::GetInstancePtr()->GetCurrentTargetStateCopy();
    HUDCharaEdgeParam edge;
    Scene::GetInstancePtr()->GetHUDCharaEdge(edge);
    BeginRender(context, work);
    if (hasHUDCharaEdge(edge)) {
        if (target_state.unk10)
            context->SetCommonMaterial(techIndex(0x47));
        else
            context->SetCommonMaterial(techIndex(0x48));
    } else {
        if (target_state.unk10)
            context->SetCommonMaterial(techIndex(0x49));
        else
            context->SetCommonMaterial(techIndex(0x4a));
    }
    {
        EmShaderContext* shader = context->GetShaderContext();
        unsigned int width, height;
        EmDraw::GetInstance()->GetFullScreenSize(width, height);
        float near_clip, far_clip;
        shader->GetNearFar(near_clip, far_clip);
        float constant[4] = {(float)width, (float)height, near_clip, far_clip};
        context->GetGeDeviceContext()->SetVertexShaderConstantF(0x2b, constant, 1);
    }
    {
        float constant[4];
        std::memcpy(constant, &target_state.unk14, sizeof(constant));
        context->GetGeDeviceContext()->SetPixelShaderConstantF(0x6f, constant, 1);
    }
    Scene::GetInstancePtr()->Render(context, 7);
    EndRender(context, work);
}

void taskProcGrassActionMap(EmTask& task) {
    Game::Common::System::RenderSettingDesc settings;
    Game::Common::System::RenderSettings::GetDesc(settings);
    if (!settings.grass_action) return;
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    BeginRender(context, work);
    Game::Common::GrassActionManager& grass = Scene::GetInstancePtr()->GetGrassActionManager();
    grass.RenderGrassActionMap(context);
    EndRender(context, work);
}

void taskProcHUDCharaEdge(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDraw* draw = EmDraw::GetInstance();
    EmDrawContext* context = draw->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    EmShaderContext* shader = context->GetShaderContext();
    HUDCharaEdgeParam edge;
    Scene::GetInstancePtr()->GetHUDCharaEdge(edge);
    if (!hasHUDCharaEdge(edge)) return;
    BeginRender(context, work);
    float screen_width, screen_height, width, height;
    GetScreenSizeByMode(screen_width, screen_height, width, height, &GetTaskState(work->state_index)->m_post);
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    switch (edge.mode) {
    case 0:
        techniques->ApplyTechnique(context, techIndex(0x52));
        break;
    case 1:
        techniques->ApplyTechnique(context, techIndex(0x53));
        break;
    }
    unsigned int full_width, full_height;
    draw->GetFullScreenSize(full_width, full_height);
    float near_clip, far_clip;
    shader->GetNearFar(near_clip, far_clip);
    float constant[4];
    constant[0] = (float)full_width;
    constant[1] = (float)full_height;
    constant[2] = near_clip;
    constant[3] = far_clip;
    device->SetVertexShaderConstantF(0x2b, constant, 1);
    constant[0] = edge.unk0c;
    constant[1] = edge.unk0c - edge.unk08;
    constant[2] = edge.unk10;
    constant[3] = 1.0f / (edge.unk14 - edge.unk10);
    device->SetPixelShaderConstantF(0x6e, constant, 1);
    _mm_storeu_ps(constant, edge.color.v);
    device->SetPixelShaderConstantF(0x6f, constant, 1);
    float texel_width = 1.0f / width;
    float texel_height = 1.0f / height;
    constant[0] = texel_width;
    constant[1] = texel_height;
    constant[2] = texel_width * edge.unk0c;
    constant[3] = texel_height * edge.unk0c;
    device->SetPixelShaderConstantF(0x70, constant, 1);
    constant[0] = 33.0f / 256.0f;
    constant[1] = 65.0f / 256.0f;
    constant[2] = 0.0f;
    constant[3] = 0.0f;
    device->SetPixelShaderConstantF(0x71, constant, 1);
    DrawRectangleBase(context, screen_width, screen_height, width, height, 0.0f, 0.0f);
    EndRender(context, work);
}

void taskProcApplyHUDCharaEdge(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    context->GetGeDeviceContext();
    context->GetShaderContext();
    HUDCharaEdgeParam edge;
    Scene::GetInstancePtr()->GetHUDCharaEdge(edge);
    if (!hasHUDCharaEdge(edge)) return;
    BeginRender(context, work);
    PostParam* post = &GetTaskState(work->state_index)->m_post;
    EmTechniqueContainer::GetInstance()->ApplyTechnique(context, 0x34);
    float screen_width, screen_height, width, height;
    GetScreenSizeByMode(screen_width, screen_height, width, height, post);
    SetSampler(context, 0, 0, 4);
    DrawRectangleBase(context, screen_width, screen_height, width, height, 0.0f, 0.0f);
    EndRender(context, work);
}

void taskProcLargeScene(EmTask& task) {
    switch (Scene::GetInstancePtr()->GetLargeSceneType()) {
    case 1: {
        RenderTaskWork* work = getWork(task);
        EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
        BeginRender(context, work);
        Scene::GetInstancePtr()->Render(context, 0x12);
        EndRender(context, work);
        break;
    }
    case 2: {
        RenderTaskWork* work = getWork(task);
        EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
        BeginRender(context, work);
        Scene::GetInstancePtr()->Render(context, 0x13);
        EndRender(context, work);
        break;
    }
    }
}

void taskProcLowRezComposite(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    context->GetGeDeviceContext();
    BeginRender(context, work);
    {
        float screen_width, screen_height, width, height;
        GetScreenSizeByMode(screen_width, screen_height, width, height, &GetTaskState(work->state_index)->m_post);
        EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
        techniques->ApplyTechnique(context, techIndex(0x57));
        SetSampler(context, 0, 0x3c, 4);
        SetSampler(context, 1, 0x3c, 4);
        SetSampler(context, 2, 0x3c, 4);
        SetSampler(context, 3, 0x3c, 4);
        DrawRectangleBaseUV2Scale2(context, screen_width, screen_height, width, height, 0.0f, 0.0f);
    }
    EndRender(context, work);
}

static __forceinline void setSoftParticleParam(EmDraw* draw, EmShaderContext* shader, Scene* scene) {
    Game::Common::SoftParticleParam param;
    scene->GetSoftParticle(param);
    float near_clip, far_clip;
    shader->GetNearFar(near_clip, far_clip);
    unsigned int width, height;
    draw->GetFullScreenSize(width, height);
    float constant[4] = {1.0f / param.range, param.unk08, 0.5f, 0.5f};
    shader->SetPixelShaderConstantF((Eva::EmPshConst)5, constant, 1);
}

void taskProcLowRez(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDraw* draw = EmDraw::GetInstance();
    EmDrawContext* context = draw->GetContext(0);
    PostFxInterface* postfx = PostFxInterface::GetInstancePtr();
    Scene* scene = Scene::GetInstancePtr();
    int depth_factor = 0;
    if (postfx && postfx->IsInitialized() && postfx->UsesOptimizedDepthFactor()) depth_factor = 1;
    BeginRender(context, work);
    setSoftParticleParam(draw, context->GetShaderContext(), scene);
    if (depth_factor) postfx->SetDepthMapDepthFactorShaderConstant(context, (Eva::EmPshConst)0x6e);
    EndRender(context, work);
}

void taskProcMergeCharaSubBufferFinal(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    context->GetShaderContext();
    EmCanvasPortfolio* portfolio = EmCanvasPortfolio::GetInstance();
    Scene* scene = Scene::GetInstancePtr();
    if (!scene->IsCharaSubBufferDraw() || !scene->IsCharaSubBufferDrawBack(BACK_FINAL)) return;
    BeginRender(context, work);
    float screen_width, screen_height, width, height;
    GetScreenSizeByMode(screen_width, screen_height, width, height, &GetTaskState(work->state_index)->m_post);
    if (Eva::EmCanvas* canvas = portfolio->GetCanvas(colorBuffer(5))) {
        canvas->SetRenderTarget(context, 2);
        device->ApplyRenderTarget();
    }
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    techniques->ApplyTechnique(context, techIndex(0x7d));
    int alpha_test;
    device->GetAlphaTestState(alpha_test);
    device->SetAlphaTestState(1);
    Eva::EmCmpType alpha_func;
    int alpha_ref;
    device->GetAlphaTestFunc(alpha_func, alpha_ref);
    device->SetAlphaTestFunc((Eva::EmCmpType)5, 0);
    unsigned int mask, mask_mrt;
    device->GetColorBufferMask(mask);
    device->SetColorBufferMask(0xf);
    device->GetColorBufferMaskMrt(mask_mrt, 1);
    device->SetColorBufferMaskMrt(0xf, 1);
    float constant[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    device->SetPixelShaderConstantF(0x6e, constant, 1);
    DrawRectangleBaseDepthControl(context, screen_width, screen_height, width, height, 0.0f, 0.0f, 1, 1);
    device->SetAlphaTestState(alpha_test);
    device->SetAlphaTestFunc(alpha_func, alpha_ref);
    device->SetColorBufferMask(mask);
    device->SetColorBufferMaskMrt(mask_mrt, 1);
    device->SetRenderTarget(2, nullptr);
    device->ApplyRenderTarget();
    EndRender(context, work);
}

void taskProcMergeCharaSubBufferTransparent(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    context->GetShaderContext();
    Scene* scene = Scene::GetInstancePtr();
    if (!scene->IsCharaSubBufferDraw() || !scene->IsCharaSubBufferDrawBack(BACK_TRANSPARENT)) return;
    BeginRender(context, work);
    float screen_width, screen_height, width, height;
    GetScreenSizeByMode(screen_width, screen_height, width, height, &GetTaskState(work->state_index)->m_post);
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    techniques->ApplyTechnique(context, techIndex(0x7c));
    int alpha_test;
    device->GetAlphaTestState(alpha_test);
    Eva::EmCmpType alpha_func;
    int alpha_ref;
    device->GetAlphaTestFunc(alpha_func, alpha_ref);
    device->SetAlphaTestState(1);
    device->SetAlphaTestFunc((Eva::EmCmpType)5, 0);
    unsigned int mask, mask_mrt;
    device->GetColorBufferMask(mask);
    device->SetColorBufferMask(0xf);
    device->GetColorBufferMaskMrt(mask_mrt, 1);
    device->SetColorBufferMaskMrt(0xf, 1);
    DrawRectangleBaseDepthControl(context, screen_width, screen_height, width, height, 0.0f, 0.0f, 1, 1);
    device->SetAlphaTestState(alpha_test);
    device->SetAlphaTestFunc(alpha_func, alpha_ref);
    device->SetColorBufferMask(mask);
    device->SetColorBufferMaskMrt(mask_mrt, 1);
    EndRender(context, work);
}

void taskProcMergeBgSub(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    context->GetShaderContext();
    Scene* scene = Scene::GetInstancePtr();
    if (!scene->IsFarBgEnabled()) return;
    Game::Common::FarBgParam far_bg;
    scene->GetFarBg(far_bg);
    if (!far_bg.merge_enable) return;
    BeginRender(context, work);
    float screen_width, screen_height, width, height;
    GetScreenSizeByMode(screen_width, screen_height, width, height, &GetTaskState(work->state_index)->m_post);
    int alpha_test;
    device->GetAlphaTestState(alpha_test);
    device->SetAlphaTestState(0);
    {
        Game::Common::FarBgParam param;
        scene->GetFarBg(param);
        float constant[4] = {param.unk20, param.unk24, param.unk1c, 0.0f};
        device->SetVertexShaderConstantF(0xf3, constant, 1);
        device->SetPixelShaderConstantF(0x6e, constant, 1);
    }
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    techniques->ApplyTechnique(context, techIndex(0x73));
    DrawRectangleBaseZTest(context, screen_width, screen_height, width, height, 0.0f, 0.0f, (Eva::EmCmpType)4);
    device->SetAlphaTestState(alpha_test);
    EndRender(context, work);
}

// GUESS: how the transparent background fades by depth. Only read here.
struct BgTransparentParam {
    float unk00;
    float unk04;
    float unk08;
    float unk0c;
};
extern BgTransparentParam g_bg_transparent_param;  // dat_181663078

void taskProcMergeBgTransparent(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDraw* draw = EmDraw::GetInstance();
    EmDrawContext* context = draw->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    EmShaderContext* shader = context->GetShaderContext();
    if (!Scene::GetInstancePtr()->IsBgTransparentEnabled()) return;
    BeginRender(context, work);
    float screen_width, screen_height, width, height;
    GetScreenSizeByMode(screen_width, screen_height, width, height, &GetTaskState(work->state_index)->m_post);
    unsigned int full_width, full_height;
    draw->GetFullScreenSize(full_width, full_height);
    float near_clip, far_clip;
    shader->GetNearFar(near_clip, far_clip);
    float constant[4];
    constant[0] = (float)full_width;
    constant[1] = (float)full_height;
    constant[2] = near_clip;
    constant[3] = far_clip;
    device->SetVertexShaderConstantF(0x2b, constant, 1);
    constant[0] = 1.0f / (g_bg_transparent_param.unk00 - g_bg_transparent_param.unk08);
    constant[1] = g_bg_transparent_param.unk0c - g_bg_transparent_param.unk04;
    constant[2] = g_bg_transparent_param.unk08;
    constant[3] = g_bg_transparent_param.unk0c;
    device->SetPixelShaderConstantF(0x6e, constant, 1);
    constant[0] = 1.0f / width;
    constant[1] = 1.0f / height;
    constant[2] = 0.0f;
    constant[3] = 0.0f;
    device->SetPixelShaderConstantF(0x6f, constant, 1);
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    techniques->ApplyTechnique(context, techIndex(0x72));
    int alpha_test;
    device->GetAlphaTestState(alpha_test);
    device->SetAlphaTestState(0);
    DrawRectangleBaseZTest(context, screen_width, screen_height, width, height, 0.0f, 0.0f, (Eva::EmCmpType)4);
    device->SetAlphaTestState(alpha_test);
    EndRender(context, work);
}

void taskProcGenerateNoise(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDraw* draw = EmDraw::GetInstance();
    EmDrawContext* context = draw->GetContext(0);
    context->GetShaderContext();
    Eva::EmCsContainer* shaders = Eva::EmCsContainer::GetInstance();
    GameRenderPass* grp = GameRenderPass::GetInstancePtr();
    GameRenderPass::NGGDesc desc = grp->GetNGGDesc();
    desc.time += grp->GetElapsedTime();
    if (desc.time > 7200.0f) desc.time = 0.0f;
    grp->SetNGGDesc(desc);
    BeginRender(context, work);
    Eva::EmComputeDispatcher(shaders->GetIndex("CARROT_Noise_CS"))
        .AddRWTexture(0, colorBuffer(0xf9))
        .AddConstantBufferByCopy(0, &desc.unk04, 0x20)
        .Dispatch(context, 0x40, 0x40, 1);
    EndRender(context, work);
}

void taskProcNormalDepthMap(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    GameRenderPassState state = GameRenderPass::GetInstancePtr()->GetCurrentStateCopy();
    GameRenderPassTargetState target_state = GameRenderPass::GetInstancePtr()->GetCurrentTargetStateCopy();
    HUDCharaEdgeParam edge;
    Scene::GetInstancePtr()->GetHUDCharaEdge(edge);
    BeginRender(context, work);
    if (hasHUDCharaEdge(edge)) {
        if (target_state.unk10)
            context->SetCommonMaterial(techIndex(0x3f));
        else
            context->SetCommonMaterial(techIndex(0x40));
    } else {
        if (target_state.unk10)
            context->SetCommonMaterial(techIndex(0x41));
        else
            context->SetCommonMaterial(techIndex(0x42));
    }
    {
        EmShaderContext* shader = context->GetShaderContext();
        unsigned int width, height;
        EmDraw::GetInstance()->GetFullScreenSize(width, height);
        float near_clip, far_clip;
        shader->GetNearFar(near_clip, far_clip);
        float constant[4] = {(float)width, (float)height, near_clip, far_clip};
        context->GetGeDeviceContext()->SetVertexShaderConstantF(0x2b, constant, 1);
    }
    {
        float constant[3][4];
        std::memcpy(constant[0], &target_state.unk14, sizeof(constant[0]));
        constant[2][0] = 0.0f;
        constant[2][1] = 1.0f;
        constant[2][2] = 0.0f;
        constant[2][3] = 0.0f;
        constant[1][0] = 0.0f;
        constant[1][1] = 0.0f;
        constant[1][2] = 1.0f;
        constant[1][3] = 0.0f;
        context->GetGeDeviceContext()->SetPixelShaderConstantF(0x6f, constant[0], 3);
    }
    Scene::GetInstancePtr()->Render(context, 5);
    EndRender(context, work);
}

void taskProcCharaSubBufferNormal(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    Scene* scene = Scene::GetInstancePtr();
    if (!scene->IsCharaSubBufferDrawBack(BACK_TRANSPARENT) && !scene->IsCharaSubBufferDrawBack(BACK_FINAL)) return;
    BeginRender(context, work);
    context->SetCommonMaterial(techIndex(0x3a));
    {
        EmShaderContext* shader = context->GetShaderContext();
        unsigned int width, height;
        EmDraw::GetInstance()->GetFullScreenSize(width, height);
        float near_clip, far_clip;
        shader->GetNearFar(near_clip, far_clip);
        float constant[4] = {(float)width, (float)height, near_clip, far_clip};
        context->GetGeDeviceContext()->SetVertexShaderConstantF(0x2b, constant, 1);
    }
    {
        float constant[2][4] = {{0.0f, 0.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 0.0f, 0.0f}};
        context->GetGeDeviceContext()->SetPixelShaderConstantF(0x70, constant[0], 2);
    }
    context->ApplyCommonMaterial(3);
    Scene::GetInstancePtr()->Render(context, 0xf);
    EndRender(context, work);
}

void taskProcResetPfxDepth(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    context->GetShaderContext();
    BeginRender(context, work);
    device->SetTexture(10, nullptr);
    EndRender(context, work);
}

void taskProcCopyPfxDepth(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    context->GetGeDeviceContext();
    EmCanvasPortfolio::GetInstance();
    BeginRender(context, work);
    {
        float screen_width, screen_height, width, height;
        GetScreenSizeByMode(screen_width, screen_height, width, height, &GetTaskState(work->state_index)->m_post);
        EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
        techniques->ApplyTechnique(context, techIndex(0x59));
        DrawRectangleBase(context, screen_width, screen_height, width, height, 0.0f, 0.0f);
    }
    EndRender(context, work);
}

void taskProcPhotoModeBufferToSystem(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    context->GetGeDeviceContext();
    EmCanvasPortfolio::GetInstance();
    BeginRender(context, work);
    {
        float screen_width, screen_height, width, height;
        GetScreenSizeByMode(screen_width, screen_height, width, height, &GetTaskState(work->state_index)->m_post);
        EmTechniqueContainer::GetInstance()->ApplyTechnique(context, 0x16);
        DrawRectangleBaseZTest(context, screen_width, screen_height, width, height, 0.0f, 0.0f, (Eva::EmCmpType)8);
    }
    EndRender(context, work);
}

void taskProcPreDistortion(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    context->GetGeDeviceContext();
    EmCanvasPortfolio::GetInstance();
    BeginRender(context, work);
    {
        float screen_width, screen_height, width, height;
        GetScreenSizeByMode(screen_width, screen_height, width, height, &GetTaskState(work->state_index)->m_post);
        EmTechniqueContainer::GetInstance()->ApplyTechnique(context, 0x16);
        DrawRectangleBase(context, screen_width, screen_height, width, height, 0.0f, 0.0f);
    }
    EndRender(context, work);
}

void taskProcPreFXAA(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    EmCanvasPortfolio* portfolio = EmCanvasPortfolio::GetInstance();
    BeginRender(context, work);
    {
        float screen_width, screen_height, width, height;
        GetScreenSizeByMode(screen_width, screen_height, width, height, &GetTaskState(work->state_index)->m_post);
        EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
        device->SetAlphaTestState(0);
        portfolio->GetCanvas(currentScreenCanvas())->SetRenderTarget(context, 0);
        device->ApplyRenderTarget();
        techniques->ApplyTechnique(context, techIndex(0x80));
        SetSampler(context, 0, 2, 4);
        DrawRectangleBase(context, screen_width, screen_height, width, height, 0.0f, 0.0f);
        device->SetAlphaTestState(0);
    }
    EndRender(context, work);
}

void taskProcPreVfx(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDraw* draw = EmDraw::GetInstance();
    EmDrawContext* context = draw->GetContext(0);
    context->GetGeDeviceContext();
    EmShaderContext* shader = context->GetShaderContext();
    PostFxInterface* postfx = PostFxInterface::GetInstancePtr();
    Scene* scene = Scene::GetInstancePtr();
    int depth_factor = 0;
    if (postfx && postfx->IsInitialized() && postfx->UsesOptimizedDepthFactor()) depth_factor = 1;
    BeginRender(context, work);
    setSoftParticleParam(draw, shader, scene);
    if (depth_factor) postfx->SetDepthMapDepthFactorShaderConstant(context, (Eva::EmPshConst)0x6e);
    scene->ApplyEnvToonTexture(context);
    scene->SetMainCameraWorldPositionVS(context, (Eva::EmVshConst)0xf5);
    scene->ApplyCharaSubBufferDrawFigureDefaultParam(context);
    EndRender(context, work);
}

void taskProcReflectReset(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    context->GetShaderContext();
    if (!Scene::GetInstancePtr()->IsCastReflectMap()) return;
    BeginRender(context, work);
    device->SetTexture(8, nullptr);
    EndRender(context, work);
}

void taskProcRefract(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    context->GetGeDeviceContext();
    GameRenderPassState state = GameRenderPass::GetInstancePtr()->GetCurrentStateCopy();
    if (state.unk14) return;
    BeginRender(context, work);
    float screen_width, screen_height, width, height;
    GetScreenSizeByMode(screen_width, screen_height, width, height, &GetTaskState(work->state_index)->m_post);
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    techniques->ApplyTechnique(context, techIndex(0x59));
    DrawRectangleBase(context, screen_width, screen_height, width, height, 0.0f, 0.0f);
    EndRender(context, work);
}

void taskProcRigidShadow(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    if (!Scene::GetInstancePtr()->IsCastShadowMap()) return;
    BeginRender(context, work);
    context->GetGDC()->SetAlphaTestFunc((Eva::EmCmpType)8, 0);
    context->GetGDC()->SetAlphaTestState(0);
    context->SetCommonMaterial(techIndex(0x22));
    context->ApplyCommonMaterial(3);
    int material_enable = context->GetMaterialEnable();
    int texture_enable = context->GetTextureEnable();
    context->SetMaterialEnable(0);
    context->SetTextureEnable(0);
    Scene::GetInstancePtr()->Render(context, 1);
    context->SetMaterialEnable(material_enable);
    context->SetMaterialEnable(texture_enable);  // sic
    EndRender(context, work);
}

void taskProcRigidShadowAlphaKill(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    if (!Scene::GetInstancePtr()->IsCastShadowMap()) return;
    BeginRender(context, work);
    context->GetGDC()->SetAlphaTestFunc((Eva::EmCmpType)7, 0x80);
    context->GetGDC()->SetAlphaTestState(1);
    context->SetCommonMaterial(techIndex(0x7e));
    context->ApplyCommonMaterial(3);
    int material_enable = context->GetMaterialEnable();
    context->SetMaterialEnable(0);
    Scene::GetInstancePtr()->Render(context, 1);
    context->SetMaterialEnable(material_enable);
    EndRender(context, work);
}

void taskProcSSReflectionBlur(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    context->GetGeDeviceContext();
    context->GetShaderContext();
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    BeginRender(context, work);
    {
        float screen_width, screen_height, width, height;
        GetScreenSizeByMode(screen_width, screen_height, width, height, &GetTaskState(work->state_index)->m_post);
        techniques->ApplyTechnique(context, techIndex(0xcc));
        DrawRectangleBase(context, screen_width, screen_height, width, height, 0.0f, 0.0f);
    }
    EndRender(context, work);
}

void taskProcSSReflexImage(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    context->GetGeDeviceContext();
    context->GetShaderContext();
    BeginRender(context, work);
    {
        float screen_width, screen_height, width, height;
        GetScreenSizeByMode(screen_width, screen_height, width, height, &GetTaskState(work->state_index)->m_post);
        EmTechniqueContainer::GetInstance()->ApplyTechnique(context, 0x34);
        SetSampler(context, 0, 0, 4);
        DrawRectangleBase(context, screen_width, screen_height, width, height, 0.0f, 0.0f);
    }
    EndRender(context, work);
}

void taskProcSkinningShadow(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    if (!Scene::GetInstancePtr()->IsCastShadowMap()) return;
    BeginRender(context, work);
    context->SetCommonMaterial(techIndex(0x23));
    context->ApplyCommonMaterial(3);
    int material_enable = context->GetMaterialEnable();
    int texture_enable = context->GetTextureEnable();
    context->SetMaterialEnable(0);
    context->SetTextureEnable(0);
    Scene::GetInstancePtr()->Render(context, 2);
    context->SetMaterialEnable(material_enable);
    context->SetMaterialEnable(texture_enable);  // sic
    EndRender(context, work);
}

void taskProcSkinningShadowAlphaKill(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    if (!Scene::GetInstancePtr()->IsCastShadowMap()) return;
    BeginRender(context, work);
    context->SetCommonMaterial(techIndex(0x25));
    context->ApplyCommonMaterial(3);
    int material_enable = context->GetMaterialEnable();
    context->SetMaterialEnable(0);
    context->SetMaterialEnable(material_enable);
    EndRender(context, work);
}

void taskProcSmallScene(EmTask& task) {
    switch (Scene::GetInstancePtr()->GetSmallSceneType()) {
    case 1: {
        RenderTaskWork* work = getWork(task);
        EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
        context->GetGeDeviceContext();
        BeginRender(context, work);
        float screen_width, screen_height, width, height;
        GetScreenSizeByMode(screen_width, screen_height, width, height, &GetTaskState(work->state_index)->m_post);
        EmTechniqueContainer::GetInstance()->ApplyTechnique(context, 0x34);
        PostFxInterface* postfx = PostFxInterface::GetInstancePtr();
        if (postfx && postfx->IsInitialized()) postfx->SetLastPostFxResultAsTexture(context, 0);
        SetSampler(context, 0, 0, 4);
        DrawRectangleBase(context, screen_width, screen_height, width, height, 0.0f, 0.0f);
        EndRender(context, work);
        break;
    }
    case 2: {
        RenderTaskWork* work = getWork(task);
        EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
        EmGeDeviceContext* device = context->GetGeDeviceContext();
        BeginRender(context, work);
        float screen_width, screen_height, width, height;
        GetScreenSizeByMode(screen_width, screen_height, width, height, &GetTaskState(work->state_index)->m_post);
        Eva::EmDrawUtil::SetShader(context, (Eva::EmDUtilVertexType)2);
        device->SetTexture(0, nullptr);
        float constant[4] = {1.0f, 0.0f, 0.0f, 0.0f};
        device->SetPixelShaderConstantF(0x6e, constant, 1);
        Scene::GetInstancePtr()->Render(context, 0x11);
        DrawRectangleBase(context, screen_width, screen_height, width, height, 0.0f, 0.0f);
        EndRender(context, work);
        break;
    }
    }
}

void taskProcVelocityMap(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    PostFxInterface* postfx = PostFxInterface::GetInstancePtr();
    if (!postfx || !postfx->IsInitialized() || !postfx->UsesVelocity()) return;
    BeginRender(context, work);
    context->SetCommonMaterial(techIndex(0x4b));
    context->SetPrevPaletteMatrixEnable(1);
    EmShaderContext* shader = context->GetShaderContext();
    unsigned int width, height;
    EmDraw::GetInstance()->GetFullScreenSize(width, height);
    float near_clip, far_clip;
    shader->GetNearFar(near_clip, far_clip);
    float constant[4];
    constant[0] = (float)width;
    constant[1] = (float)height;
    constant[2] = near_clip;
    constant[3] = far_clip;
    context->GetGeDeviceContext()->SetVertexShaderConstantF(0x2b, constant, 1);
    Eva::EmMatrix projection = Eva::EmMathConst::mIdentity;
    shader->GetProjectionMatrix(projection);
    constant[0] = 1.0f / projection.m[0][0];
    constant[1] = 1.0f / projection.m[1][1];
    constant[2] = 1.0f / projection.m[2][2];
    constant[3] = 1.0f;
    context->GetGeDeviceContext()->SetVertexShaderConstantF(0xf3, constant, 1);
    postfx->SetVelocityMapShaderConstant(context, (Eva::EmVshConst)0x2e);
    device->SetStencilBufferState(1);
    setStencilTest(device, 0x40, 8, 0x40, 0x40);
    setStencilOperation(device, 1, 1, 3);
    Scene::GetInstancePtr()->Render(context, 8);
    EndRender(context, work);
}

void taskProcVelocityMapMask(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    PostFxInterface* postfx = PostFxInterface::GetInstancePtr();
    if (!postfx || !postfx->IsInitialized() || !postfx->UsesVelocity()) return;
    BeginRender(context, work);
    float screen_width, screen_height, width, height;
    GetScreenSizeByMode(screen_width, screen_height, width, height, &GetTaskState(work->state_index)->m_post);
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    techniques->ApplyTechnique(context, techIndex(0x4d));
    int z_enable = 0;
    int z_write = 0;
    device->GetZBufferState(z_enable, z_write);
    DrawRectangleBaseDepthControl(context, screen_width, screen_height, width, height, 0.0f, 0.0f, z_enable, z_write);
    device->SetZTestFunc((Eva::EmCmpType)4);
    EndRender(context, work);
}

void taskProcVelocityMapReset(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    PostFxInterface* postfx = PostFxInterface::GetInstancePtr();
    if (!postfx || !postfx->IsInitialized() || !postfx->UsesVelocity()) return;
    BeginRender(context, work);
    device->SetStencilBufferState(0);
    setStencilTest(device, 0, 8, 0xffffffff, 0xffffffff);
    setStencilOperation(device, 1, 1, 1);
    EndRender(context, work);
}

void taskProcVelocityMapRigid(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    PostFxInterface* postfx = PostFxInterface::GetInstancePtr();
    if (!postfx || !postfx->IsInitialized() || !postfx->UsesVelocity()) return;
    BeginRender(context, work);
    context->SetPrevPaletteMatrixEnable(0);
    context->SetCommonMaterial(techIndex(0x4c));
    device->SetStencilBufferState(1);
    setStencilTest(device, 0, 8, 0xffffffff, 0xffffffff);
    setStencilOperation(device, 1, 1, 3);
    EmShaderContext* shader = context->GetShaderContext();
    int skinning_enable = shader->GetSkinningEnable();
    shader->SetSkinningEnable(0, 0);
    unsigned int width, height;
    EmDraw::GetInstance()->GetFullScreenSize(width, height);
    float near_clip, far_clip;
    shader->GetNearFar(near_clip, far_clip);
    float constant[4] = {(float)width, (float)height, near_clip, far_clip};
    context->GetGeDeviceContext()->SetVertexShaderConstantF(0x2b, constant, 1);
    postfx->SetVelocityMapShaderConstant(context, (Eva::EmVshConst)0x2e);
    Scene::GetInstancePtr()->Render(context, 9);
    shader->SetSkinningEnable(skinning_enable, 0);
    EndRender(context, work);
}

void taskProcVelocityMapStencilMask(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    GameRenderPassState state = GameRenderPass::GetInstancePtr()->GetCurrentStateCopy();
    PostFxInterface* postfx = PostFxInterface::GetInstancePtr();
    if (!postfx || !postfx->IsInitialized() || !postfx->UsesVelocity()) return;
    BeginRender(context, work);
    float screen_width, screen_height, width, height;
    GetScreenSizeByMode(screen_width, screen_height, width, height, &GetTaskState(work->state_index)->m_post);
    if (!state.unk14) {
        unsigned int handle = colorBuffer(0);
        EmCanvasPortfolio::GetInstance()->SetTexture(context, 0, handle);
    }
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    techniques->ApplyTechnique(context, techIndex(0x5a));
    int z_enable = 0;
    int z_write = 0;
    device->GetZBufferState(z_enable, z_write);
    DrawRectangleBaseDepthControl(context, screen_width, screen_height, width, height, 0.0f, 0.0f, z_enable, z_write);
    device->SetZTestFunc((Eva::EmCmpType)4);
    EndRender(context, work);
}

void taskProcVfxClear(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    context->GetGeDeviceContext();
    HUDCharaEdgeParam edge;
    Scene::GetInstancePtr()->GetHUDCharaEdge(edge);
    if (hasHUDCharaEdge(edge)) return;
    BeginRender(context, work);
    EndRender(context, work);
}

void taskProcLowRezVfxEdge(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    context->GetShaderContext();
    Scene* scene = Scene::GetInstancePtr();
    if (!scene->IsEffectEdgeEnabled()) return;
    BeginRender(context, work);
    Game::Common::EffectEdgeCommonParam param;
    scene->GetEffectEdgeCommonParam(param);
    PostParam* post = &GetTaskState(work->state_index)->m_post;
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    techniques->ApplyTechnique(context, techIndex(0x75));
    float screen_width, screen_height, width, height;
    GetScreenSizeByMode(screen_width, screen_height, width, height, post);
    float constant[4];
    constant[0] = 1.0f / width * param.offset0_x;
    constant[1] = 1.0f / height * param.offset0_y;
    constant[2] = 1.0f / width * param.offset1_x;
    constant[3] = 1.0f / height * param.offset1_y;
    device->SetPixelShaderConstantF(0x6e, constant, 1);
    constant[0] = param.unk18;
    constant[1] = param.unk14;
    constant[2] = param.unk1c;
    constant[3] = 0.0f;
    device->SetPixelShaderConstantF(0x6f, constant, 1);
    DrawRectangleBase(context, screen_width, screen_height, width, height, 0.0f, 0.0f);
    EndRender(context, work);
}

void taskProcVfxTranslucentApply(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    context->GetGeDeviceContext();
    HUDCharaEdgeParam edge;
    Scene::GetInstancePtr()->GetHUDCharaEdge(edge);
    if (hasHUDCharaEdge(edge)) return;
    BeginRender(context, work);
    float screen_width, screen_height, width, height;
    GetScreenSizeByMode(screen_width, screen_height, width, height, &GetTaskState(work->state_index)->m_post);
    EmTechniqueContainer::GetInstance()->ApplyTechnique(context, 0x34);
    DrawRectangleBase(context, screen_width, screen_height, width, height, 0.0f, 0.0f);
    EndRender(context, work);
}

void taskProcVfxTranslucentDraw(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    PostFxInterface* postfx = PostFxInterface::GetInstancePtr();
    Scene* scene = Scene::GetInstancePtr();
    if (postfx && postfx->IsInitialized() && postfx->UsesOptimizedDepthFactor())
        postfx->SetDepthMapDepthFactorShaderConstant(context, (Eva::EmPshConst)0x6e);
    HUDCharaEdgeParam edge;
    scene->GetHUDCharaEdge(edge);
    if (hasHUDCharaEdge(edge)) return;
    BeginRender(context, work);
    setScreenAndDepthRange(context);
    device->SetStencilBufferState(1);
    setStencilOperation(device, 1, 1, 3);
    setStencilTest(device, 0x20, 8, 0x20, 0x20);
    EndRender(context, work);
}

void taskProcVfxZAssistDraw(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    context->GetGeDeviceContext();
    HUDCharaEdgeParam edge;
    Scene::GetInstancePtr()->GetHUDCharaEdge(edge);
    if (hasHUDCharaEdge(edge)) return;
    BeginRender(context, work);
    setScreenAndDepthRange(context);
    EndRender(context, work);
}

void taskProcVfxZAssistDrawReset(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    HUDCharaEdgeParam edge;
    Scene::GetInstancePtr()->GetHUDCharaEdge(edge);
    if (hasHUDCharaEdge(edge)) return;
    BeginRender(context, work);
    device->SetStencilBufferState(0);
    setStencilOperation(device, 1, 1, 1);
    setStencilTest(device, 0, 1, 0xffffffff, 0xffffffff);
    EndRender(context, work);
}

void taskProcWater(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDraw* draw = EmDraw::GetInstance();
    EmDrawContext* context = draw->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    EmShaderContext* shader = context->GetShaderContext();
    BeginRender(context, work);
    unsigned int width, height;
    draw->GetFullScreenSize(width, height);
    float near_clip, far_clip;
    shader->GetNearFar(near_clip, far_clip);
    float constant[4];
    constant[0] = (float)width;
    constant[1] = (float)height;
    constant[2] = near_clip;
    constant[3] = far_clip;
    device->SetVertexShaderConstantF(0x2b, constant, 1);
    constant[0] = 0.5f;
    constant[1] = 0.5f;
    device->SetPixelShaderConstantF(0x6f, constant, 1);
    PostFxInterface* postfx = PostFxInterface::GetInstancePtr();
    if (postfx && postfx->IsInitialized() && postfx->UsesOptimizedDepthFactor())
        postfx->SetDepthMapDepthFactorShaderConstant(context, (Eva::EmPshConst)0x6e);
    Game::Common::System::RenderSettingDesc settings;
    Game::Common::System::RenderSettings::GetDesc(settings);
    if (settings.unk30) {
        GameRenderPass::NGGDesc desc = GameRenderPass::GetInstancePtr()->GetNGGDesc();
        constant[0] = desc.unk3c;
        constant[1] = desc.unk40;
        constant[2] = desc.unk44;
        constant[3] = desc.unk48;
        device->SetPixelShaderConstantF(0x71, constant, 1);
    }
    int glare_enable = shader->GetMrtGlareEnable();
    shader->SetMrtGlareEnable(1, nullptr, nullptr, nullptr, 0);
    Scene::GetInstancePtr()->Render(context, 0xb);
    shader->SetMrtGlareEnable(glare_enable, nullptr, nullptr, nullptr, 0);
    EndRender(context, work);
}

static inline void callMaskFunctor(Eva::IEmMaterialCallbackFunctor& functor, EmDrawContext* context) {
    functor.Call(context, nullptr, (Eva::EmMaterialCallbackId)1);
}

void taskProcCharaBegin(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDraw* draw = EmDraw::GetInstance();
    EmDrawContext* context = draw->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    BeginRender(context, work);
    {
        SceneMaskStencilApplyingMCbFunctor functor(1);
        callMaskFunctor(functor, context);
        device->SetZBufferState(1, 1);
        if (Scene* scene = Scene::GetInstancePtr()) scene->SetMainCameraWorldPositionVS(context, (Eva::EmVshConst)0xf5);
        SetSampler(context, 4, 1, 4);
    }
    EndRender(context, work);
}

void taskProcCharaEnd(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDraw* draw = EmDraw::GetInstance();
    EmDrawContext* context = draw->GetContext(0);
    context->GetGeDeviceContext();
    BeginRender(context, work);
    {
        SceneMaskStencilResetMCbFunctor functor;
        callMaskFunctor(functor, context);
    }
    EndRender(context, work);
}

// The same code as taskProcCharaEnd: the linker folded the two into one
// address. MakeSceneTaskStates shows two procedures: it keeps an address it
// uses twice in a register but loads this one again. GUESS: name.
void taskProcStageMainOpaqueEnd(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDraw* draw = EmDraw::GetInstance();
    EmDrawContext* context = draw->GetContext(0);
    context->GetGeDeviceContext();
    BeginRender(context, work);
    {
        SceneMaskStencilResetMCbFunctor functor;
        callMaskFunctor(functor, context);
    }
    EndRender(context, work);
}

void taskProcStageMainOpaqueBegin(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDraw* draw = EmDraw::GetInstance();
    EmDrawContext* context = draw->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    BeginRender(context, work);
    {
        SceneMaskStencilApplyingMCbFunctor functor(0);
        callMaskFunctor(functor, context);
        if (Scene::GetInstancePtr()->IsFarBgEnabled()) {
            device->SetStencilBufferState(1);
            setStencilOperation(device, 1, 1, 3);
            setStencilTest(device, 0x40, 8, 0x40, 0xc0);
        }
    }
    EndRender(context, work);
}

void taskProcVfxBgPost(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDraw* draw = EmDraw::GetInstance();
    EmDrawContext* context = draw->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    Scene* scene = Scene::GetInstancePtr();
    BeginRender(context, work);
    if (scene->IsFarBgEnabled()) {
        device->SetStencilBufferState(0);
        setStencilTest(device, 0, 8, 0xffffffff, 0xffffffff);
        setStencilOperation(device, 1, 1, 1);
    } else {
        SceneMaskStencilResetMCbFunctor functor;
        callMaskFunctor(functor, context);
    }
    EndRender(context, work);
}

// The same code as taskProcVfxBgPost: the linker folded the two into one
// address. MakeSceneTaskStates shows two procedures: it keeps an address it
// uses twice in a register but loads this one again. GUESS: name.
void taskProcVfxBgNoEdgePost(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDraw* draw = EmDraw::GetInstance();
    EmDrawContext* context = draw->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    Scene* scene = Scene::GetInstancePtr();
    BeginRender(context, work);
    if (scene->IsFarBgEnabled()) {
        device->SetStencilBufferState(0);
        setStencilTest(device, 0, 8, 0xffffffff, 0xffffffff);
        setStencilOperation(device, 1, 1, 1);
    } else {
        SceneMaskStencilResetMCbFunctor functor;
        callMaskFunctor(functor, context);
    }
    EndRender(context, work);
}

void taskProcVfxBgPre(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDraw* draw = EmDraw::GetInstance();
    EmDrawContext* context = draw->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    Scene* scene = Scene::GetInstancePtr();
    BeginRender(context, work);
    device->SetStencilBufferState(1);
    if (scene->IsFarBgEnabled()) {
        device->SetStencilBufferState(1);
        setStencilTest(device, 0x40, 8, 0x40, 0xff);
        setStencilOperation(device, 1, 1, 3);
    } else {
        SceneMaskStencilApplyingMCbFunctor functor(0);
        callMaskFunctor(functor, context);
    }
    scene->ApplyEnvToonTexture(context);
    scene->SetMainCameraWorldPositionVS(context, (Eva::EmVshConst)0xf5);
    scene->ApplyCharaSubBufferDrawFigureDefaultParam(context);
    EndRender(context, work);
}

void taskProcVfxBgNoEdgePre(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDraw* draw = EmDraw::GetInstance();
    EmDrawContext* context = draw->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    Scene* scene = Scene::GetInstancePtr();
    BeginRender(context, work);
    if (scene->IsFarBgEnabled()) {
        device->SetStencilBufferState(1);
        setStencilTest(device, 0x40, 8, 0x40, 0x40);
        setStencilOperation(device, 1, 1, 3);
    } else {
        SceneMaskStencilApplyingMCbFunctor functor(0);
        callMaskFunctor(functor, context);
    }
    scene->SetMainCameraWorldPositionVS(context, (Eva::EmVshConst)0xf5);
    scene->ApplyCharaSubBufferDrawFigureDefaultParam(context);
    EndRender(context, work);
}

// Makes the matrix that turns the view of the reflection (sub_180025b60).
extern "C" void sub_180025b60(Eva::EmMatrix& out, const Eva::EmVector& up);

void taskProcReflect(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    EmShaderContext* shader = context->GetShaderContext();
    Scene* scene = Scene::GetInstancePtr();
    if (!scene->IsCastReflectMap()) return;
    BeginRender(context, work);
    Eva::EmMatrix view;
    shader->GetViewMatrix(view);
    float reflect_near = 1000.0f;
    float reflect_far = 2000.0f;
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
    shader->SetFogEnable(0, &reflect_near, &reflect_far, &Eva::EmMathConst::vOne, &Eva::EmMathConst::vZero, 0);
    shader->SetHeightFog(-900.0f, -1000.0f, 0.0f, 10000000.0f);
    shader->ApplyFogParameter();
    GameRenderPassState state = GameRenderPass::GetInstancePtr()->GetCurrentStateCopy();
    Eva::EmMatrix model;
    if (!state.unk1c) {
        Eva::EmVector up(0.0f, 1.0f, 0.0f, 0.0f);
        sub_180025b60(model, up);
        model = MatrixProduct(model, view);
        shader->SetViewMatrix(model);
    }
    scene->ApplySystemTimeShaderConstant(context);
    Scene::GetInstancePtr()->Render(context, 0xa);
    device->PushPriority();
    device->SetPriorityPass((Eva::EmPriorityPass)0xb);
    device->ApplyPriority();
    shader->SetViewMatrix(view);
    shader->SetFogEnable(fog_enable, &fog_near, &fog_far, &fog_color, &fog_param, 0);
    shader->SetHeightFog(height_a, height_b, height_c, height_d);
    shader->ApplyFogParameter();
    context->SetMaterialEnable(material_enable);
    context->SetTextureEnable(texture_enable);
    device->SetClipPlaneFlag(0);
    context->SetPrevPaletteMatrixEnable(prev_palette);
    device->PopPriority();
    EndRender(context, work);
}

void taskProcFarBg(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDraw* draw = EmDraw::GetInstance();
    EmDrawContext* context = draw->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    EmCanvasPortfolio* portfolio = EmCanvasPortfolio::GetInstance();
    Scene* scene = Scene::GetInstancePtr();
    if (!scene->IsFarBgEnabled()) return;
    BeginRender(context, work);
    if (Eva::EmCanvas* canvas = portfolio->GetCanvas(colorBuffer(10))) {
        canvas->SetRenderTarget(context, 2);
        device->ApplyRenderTarget();
    }
    device->SetColorBufferMaskMrt(0xf, 2);
    device->SetStencilBufferState(1);
    setStencilTest(device, 0, 3, 0xc0, 0x3f);
    setStencilOperation(device, 1, 1, 4);
    draw->GetShaderContext(0);
    Game::Common::FarBgParam param;
    scene->GetFarBg(param);
    if (param.projection_enable) {
        const Eva::EmCamera* camera = scene->GetMainCamera();
        Eva::EmMatrix world = Eva::EmMathConst::mIdentity;
        Eva::EmMatrix view = camera->GetViewMatrix();
        float fov_y = camera->GetFovY();
        float aspect = camera->GetAspect();
        Eva::EmMatrix projection = Eva::EmMathConst::mIdentity;
        float scale = 1.0f / tanf(fov_y * 0.5f);
        float range = 1.0f / (param.far_clip - param.near_clip);
        projection.m[0][0] = scale / aspect;
        projection.m[1][1] = scale;
        projection.m[2][2] = range * param.far_clip;
        projection.m[2][3] = 1.0f;
        projection.m[3][2] = -(param.far_clip * param.near_clip * range);
        projection.m[3][3] = 0.0f;
        Eva::EmMatrix matrix = MatrixProduct(MatrixProduct(world, view), projection);
        device->SetVertexShaderConstantF(0xf5, matrix.m[0], 4);
    }
    EndRender(context, work);
}

// Transforms a direction or a point by the rows of a matrix.
static __forceinline __m128 transformDirection(float x, float y, float z, const Eva::EmMatrix& m) {
    __m128 a = _mm_mul_ps(m.r[0], _mm_set1_ps(x));
    __m128 b = _mm_mul_ps(m.r[1], _mm_set1_ps(y));
    __m128 c = _mm_mul_ps(m.r[2], _mm_set1_ps(z));
    return _mm_add_ps(_mm_add_ps(b, a), c);
}

static __forceinline __m128 transformPoint(float x, float y, float z, const Eva::EmMatrix& m) {
    return _mm_add_ps(transformDirection(x, y, z, m), m.r[3]);
}

void taskProcSSReflectionImage(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDraw* draw = EmDraw::GetInstance();
    EmDrawContext* context = draw->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    EmShaderContext* shader = context->GetShaderContext();
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    Game::Common::System::RenderSettingDesc settings;
    Game::Common::System::RenderSettings::GetDesc(settings);
    BeginRender(context, work);
    float screen_width, screen_height, width, height;
    GetScreenSizeByMode(screen_width, screen_height, width, height, &GetTaskState(work->state_index)->m_post);
    float near_clip, far_clip;
    shader->GetNearFar(near_clip, far_clip);
    unsigned int full_width, full_height;
    draw->GetFullScreenSize(full_width, full_height);
    float constant[4];
    constant[0] = (float)full_width;
    constant[1] = (float)full_height;
    constant[2] = near_clip;
    constant[3] = far_clip;
    device->SetVertexShaderConstantF(0x2b, constant, 1);
    PostFxInterface* postfx = PostFxInterface::GetInstancePtr();
    if (postfx && postfx->IsInitialized() && postfx->UsesOptimizedDepthFactor())
        postfx->SetDepthMapDepthFactorShaderConstant(context, (Eva::EmPshConst)0x6e);
    {
        Eva::EmMatrix inverse;
        shader->GetProjectionMatrix(inverse);
        inverse.Inverse(inverse);
        __m128 corner = transformPoint(1.0f, 1.0f, 0.0f, inverse);
        Eva::EmVector view_corner;
        view_corner.v = _mm_div_ps(corner, _mm_set1_ps(corner.m128_f32[3] * near_clip));
        device->SetPixelShaderConstantF(0x6f, &view_corner.x, 1);
    }
    techniques->ApplyTechnique(context, techIndex(0x71));
    Eva::EmMatrix view;
    shader->GetViewMatrix(view);
    {
        // The ground plane in view space, with its distance to the camera.
        const Eva::EmVector up(0.0f, 1.0f, 0.0f, 0.0f);
        Eva::EmVector normal, offset;
        normal.v = transformDirection(up.v.m128_f32[0], up.v.m128_f32[1], up.v.m128_f32[2], view);
        offset.v = _mm_sub_ps(Eva::EmMathConst::vW.v, transformPoint(0.0f, 0.0f, 0.0f, view));
        float distance = offset.x * normal.x + offset.y * normal.y + offset.z * normal.z + offset.w * normal.w;
        Eva::EmVector plane(normal.x, normal.y, normal.z, distance);
        const Eva::EmVector& w = Eva::EmMathConst::vW;
        float plane_constant[8];
        plane_constant[0] = plane.x;
        plane_constant[1] = plane.y;
        plane_constant[2] = plane.z;
        plane_constant[3] = plane.w;
        plane_constant[4] = plane.y * w.y + plane.x * w.x + plane.z * w.z + plane.w * w.w;
        plane_constant[5] = 0.0f;
        plane_constant[6] = 0.0f;
        plane_constant[7] = 0.0f;
        if (settings.unk2c == 1) {
            if (fabsf(plane_constant[4]) < 0.6f) plane_constant[4] = plane_constant[4] > 0.0f ? 0.6f : -0.6f;
        }
        device->SetPixelShaderConstantF(0x70, plane_constant, 2);
    }
    if (settings.unk2c == 1) {
        GameRenderPass::NGGDesc desc = GameRenderPass::GetInstancePtr()->GetNGGDesc();
        constant[0] = (float)desc.unk24;
        constant[1] = desc.unk28;
        constant[2] = desc.unk2c;
        constant[3] = desc.unk30;
        device->SetPixelShaderConstantF(0x72, constant, 1);
        float constant2[4];
        constant2[0] = desc.unk34;
        constant2[1] = desc.unk38;
        constant2[2] = 0.0f;
        constant2[3] = 1.0f;
        device->SetPixelShaderConstantF(0x73, constant2, 1);
    }
    GameRenderPass::DrawRectangleScreenViewPos(context, screen_width, screen_height, width, height, 0.0f, 0.0f);
    EndRender(context, work);
}

void MakeSSReflexImageTaskState(int arg, int priority, unsigned int source, unsigned int target_id, float width,
                                float height) {
    State* state = GetNextTaskState();
    state->m_task.Set(taskProcSSReflexImage, "SS Reflex Image", arg, priority, 0);
    {
        TargetDesc target;
        unsigned int color = colorBuffer(target_id);
        target.color = color;
        target.depth = 0;
        state->SetTarget(target);
    }
    {
        RenderStateBlock& render = *state;
        {
            RasterDesc raster;
            raster.unk00 = 0;
            raster.unk04 = 0;
            render.m_render_flags |= 1;
            render.m_raster = raster;
        }
        render.m_render_flags |= 4;
        render.m_blend = 0x1220122;
    }
    {
        TextureDesc textures;
        TextureDesc::Entry entry;
        entry.unk04 = 0;
        unsigned int canvas = colorBuffer(source);
        entry.canvas = canvas;
        entry.filter_min = TextureFilter_Linear;
        entry.filter_mag = TextureFilter_Linear;
        entry.filter_mip = TextureFilter_Linear;
        textures.Add(entry);
        state->SetTextures(textures);
        state->CreateSamplers();
    }
    state->m_post.mode = 0;
    state->m_post.width = 640.0f;
    state->m_post.height = 360.0f * width;
    state->m_post.target_width = 640.0f;
    state->m_post.target_height = 360.0f * height;
}

void MakeMenuTaskStates(unsigned int) {
    State* state = GetNextTaskState();
    state->m_task.Set(taskProcPreRenderPhotoMode, "preRenderPhotoMode", 0x1000000, 1, 0);
    {
        TextureDesc textures;
        {
            TextureDesc::Entry entry;
            entry.unk04 = 9;
            unsigned int canvas = colorBuffer(0xab);
            entry.canvas = canvas;
            entry.address_u = TextureAddress_Wrap;
            entry.address_v = TextureAddress_Wrap;
            entry.filter_mag = TextureFilter_Point;
            entry.filter_min = TextureFilter_Point;
            entry.filter_mip = TextureFilter_Point;
            textures.Add(entry);
        }
        {
            TextureDesc::Entry entry;
            entry.unk04 = 11;
            unsigned int canvas = colorBuffer(2);
            entry.canvas = canvas;
            entry.address_u = TextureAddress_Wrap;
            entry.address_v = TextureAddress_Wrap;
            entry.filter_mag = TextureFilter_Point;
            entry.filter_min = TextureFilter_Point;
            entry.filter_mip = TextureFilter_Point;
            textures.Add(entry);
        }
        state->SetTextures(textures);
        state->CreateSamplers();
    }
    state = GetNextTaskState();
    state->m_task.Set(taskProcPhotoModeBufferToSystem, "renderPhotoModeBufferToSystem", 0x6900000, 0x3e, 0);
    {
        TargetDesc target;
        target.unk00 = 1;
        state->SetTarget(target);
    }
    {
        RenderStateBlock& render = *state;
        {
            RasterDesc raster;
            raster.unk00 = 0;
            raster.unk04 = 0;
            render.m_render_flags |= 1;
            render.m_raster = raster;
        }
        {
            WriteMaskDesc mask;
            mask.unk00 = 0xf;
            mask.unk04 = 0xf;
            render.m_render_flags |= 0x10;
            render.m_write_mask = mask;
        }
        render.m_render_flags |= 4;
        render.m_blend = 0x1220122;
    }
    {
        TextureDesc textures;
        TextureDesc::Entry entry;
        entry.unk04 = 0;
        unsigned int canvas = colorBuffer(0xa);
        entry.canvas = canvas;
        entry.filter_min = TextureFilter_Linear;
        entry.filter_mag = TextureFilter_Linear;
        entry.filter_mip = TextureFilter_Linear;
        textures.Add(entry);
        state->SetTextures(textures);
        state->CreateSamplers();
    }
    state->m_post.mode = 1;
}

// GUESS: names. Fills in what every canvas of the render pass sets.
static __forceinline void setCanvasDesc(Eva::EmCanvasDesc& desc, int usage, int format, int size_mode,
                                        unsigned int width, unsigned int height) {
    desc.sample_type = (Eva::EmMultiSampleType)0;
    desc.sample_quality = 0;
    desc.usage = (Eva::EmCanvasUsageId)usage;
    desc.format = (Eva::EmCanvasFormatId)format;
    desc.size_mode = size_mode;
    desc.width = width;
    desc.height = height;
}

// Creates every canvas the render pass draws into. The size only falls back to
// the screen's; nothing uses it afterwards. GUESS: name. The do-while and the
// range checks follow from which Add calls the compiler expands: it weighs a
// call by the loops and conditions around it.
void CreateCanvases(int, unsigned int width, unsigned int height) {
    if (!width && !height) {
        width = IFramework::GetInstance()->GetScreenWidth();
        height = IFramework::GetInstance()->GetScreenHeight();
    }

    CanvasHelperBase* helper = GetCanvasHelper();
    do {
        if (helper == &g_canvas_helper) break;
        if (helper) helper->Release(false);
        SetCanvasHelper(&g_canvas_helper);
        g_canvas_helper.Create((RenderColorBufferId)0xfb, (RenderDepthBufferId)6);

        GameRenderPass::InitConfig config = GameRenderPass::GetInstancePtr()->GetInitConfigCopy();
        Game::Common::System::RenderSettingDesc settings;
        Game::Common::System::RenderSettings::GetDesc(settings);

        {
            Eva::EmCanvasDesc desc;
            setCanvasDesc(desc, 0, 0, 1, 0, 0);
            g_canvas_helper.Add((RenderColorBufferId)0, "Main Scene", desc);
            setCanvasDesc(desc, 0, 0, 1, 0, 0);
            g_canvas_helper.Add((RenderColorBufferId)1, "Mrt Scene", desc);
            setCanvasDesc(desc, 0, 0, 1, 0, 0);
            g_canvas_helper.Add((RenderColorBufferId)2, "Tmp Scene", desc);
            setCanvasDesc(desc, 0, 0, 1, 0, 0);
            g_canvas_helper.Add((RenderColorBufferId)3, "Normal Map", desc);
            setCanvasDesc(desc, 0, 0, 1, 0, 0);
            g_canvas_helper.Add((RenderColorBufferId)4, "Velocity Map", desc);
            setCanvasDesc(desc, 0, 1, 1, 0, 0);
            g_canvas_helper.Add((RenderColorBufferId)5, "Depth Map PostFx", desc);
            setCanvasDesc(desc, 0, 0, 1, 0, 0);
            g_canvas_helper.Add((RenderColorBufferId)6, "HUD Chara Edgeline Map", desc);
            setCanvasDesc(desc, 0, 0, 1, 0, 0);
            g_canvas_helper.Add((RenderColorBufferId)7, "VFX Chara Edgeline Map", desc);
            setCanvasDesc(desc, 0, 0, 1, 0, 0);
            g_canvas_helper.Add((RenderColorBufferId)8, "Chara Sub Color", desc);
            setCanvasDesc(desc, 0, 0, 1, 0, 0);
            g_canvas_helper.Add((RenderColorBufferId)9, "Chara Sub MRT Color", desc);
            setCanvasDesc(desc, 0, 0, 1, 0, 0);
            g_canvas_helper.Add((RenderColorBufferId)10, "Far Bg Map", desc);
            setCanvasDesc(desc, 2, 7, 1, 0, 0);
            g_canvas_helper.Add((RenderDepthBufferId)0, "Main Depth", desc);
            setCanvasDesc(desc, 2, 7, 1, 0, 0);
            g_canvas_helper.Add((RenderDepthBufferId)5, "VFX Oblect", desc);
            setCanvasDesc(desc, 2, 7, 1, 0, 0);
            g_canvas_helper.Add((RenderDepthBufferId)1, "Velocity Depth", desc);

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
            g_canvas_helper.Add((RenderColorBufferId)0xf1, "Chara Shadow", desc);
            setCanvasDesc(desc, 0, 0, 0, 0x100, 0x100);
            g_canvas_helper.Add((RenderColorBufferId)0xf2, "Grass Action Map", desc);

            desc.sample_type = (Eva::EmMultiSampleType)0;
            desc.sample_quality = 0;
            desc.usage = (Eva::EmCanvasUsageId)2;
            desc.format = (Eva::EmCanvasFormatId)9;
            desc.size_mode = 0;
            if (settings.unk0c) {
                desc.width = 0x400 << settings.unk0c;
                desc.height = 0x400 << settings.unk0c;
            } else {
                desc.width = 1;
                desc.height = 1;
            }
            g_canvas_helper.Add((RenderDepthBufferId)4, "Chara Shadow Depth", desc);

            for (unsigned int i = 0; i < 6; ++i) {
                setCanvasDesc(desc, 0, 0, 1, 0, 0);
                g_canvas_helper.Add((RenderColorBufferId)(0xe8 + i), "Dynamic Text Buffer", desc);
            }
            setCanvasDesc(desc, 0, 0, 1, 0, 0);
            g_canvas_helper.Add((RenderColorBufferId)0xee, "Static Text Buffer", desc);
            setCanvasDesc(desc, 0, 0, 1, 0, 0);
            g_canvas_helper.Add((RenderColorBufferId)0xef, "Common 2D Buffer", desc);
            setCanvasDesc(desc, 0, 0, 0, 2, 2);
            g_canvas_helper.Add((RenderColorBufferId)0xf0, "Common Dummy", desc);
            setCanvasDesc(desc, 0, 0, 2, 0, 0);
            g_canvas_helper.Add((RenderColorBufferId)0xdd, "LowRez", desc);
            setCanvasDesc(desc, 0, 0, 2, 0, 0);
            g_canvas_helper.Add((RenderColorBufferId)0xde, "LowRez Mrt", desc);
            setCanvasDesc(desc, 0, 1, 2, 0, 0);
            g_canvas_helper.Add((RenderColorBufferId)0xdf, "LowRez Depth Pfx", desc);
            if (settings.unk30) {
                setCanvasDesc(desc, 4, 0, 0, 0x200, 0x200);
                g_canvas_helper.Add((RenderColorBufferId)0xf9, "Noise HeightMap", desc);
            }
            setCanvasDesc(desc, 0, 0, 0, 640, 360);
            if (settings.unk34 != 1) desc.height /= 8;
            g_canvas_helper.Add((RenderColorBufferId)0xe0, "LowRez SSR Src Image", desc);
            setCanvasDesc(desc, 0, 0, 0, 640, 360);
            if (settings.unk34 != 1) desc.height /= 8;
            g_canvas_helper.Add((RenderColorBufferId)0xe1, "LowRez SSR Result", desc);
        }

        {
            std::vector<std::pair<int, Eva::EmCanvasDesc> > descs;
            Game::Common::PortraitCanvasDesc portrait;
            portrait.base_id = 0xac;
            portrait.unk104 = 0xdb;
            portrait.entries[0].size_mode = 2;
            portrait.entries[0].width = 0;
            portrait.entries[0].height = 0;
            portrait.entries[0].num = 32;
            portrait.entries[1].size_mode = 2;
            portrait.entries[1].width = 0;
            portrait.entries[1].height = 0;
            portrait.entries[1].num = 8;
            portrait.entries[2].size_mode = 0;
            portrait.entries[2].width = 0x600;
            portrait.entries[2].height = 0x300;
            portrait.entries[2].num = 8;
            Game::Common::PortraitManager::GetInstancePtr()->MakePortraitCanvasDesc(descs, portrait);

            // Four canvases for each of the eight AT portraits, then one for each KO
            // and HUD portrait.
            int index = -1;
            for (std::vector<std::pair<int, Eva::EmCanvasDesc> >::iterator it = descs.begin(); it != descs.end(); ++it) {
                ++index;
                if (index < 32) {
                    if (index < 4)
                        g_canvas_helper.Add((RenderColorBufferId)it->first, "PortraitAT1", it->second);
                    else if (index < 8)
                        g_canvas_helper.Add((RenderColorBufferId)it->first, "PortraitAT2", it->second);
                    else if (index < 12)
                        g_canvas_helper.Add((RenderColorBufferId)it->first, "PortraitAT3", it->second);
                    else if (index < 16)
                        g_canvas_helper.Add((RenderColorBufferId)it->first, "PortraitAT4", it->second);
                    else if (index < 20)
                        g_canvas_helper.Add((RenderColorBufferId)it->first, "PortraitAT5", it->second);
                    else if (index < 24)
                        g_canvas_helper.Add((RenderColorBufferId)it->first, "PortraitAT6", it->second);
                    else if (index < 28)
                        g_canvas_helper.Add((RenderColorBufferId)it->first, "PortraitAT7", it->second);
                    else
                        g_canvas_helper.Add((RenderColorBufferId)it->first, "PortraitAT8", it->second);
                } else if (index >= 32 && index < 40) {
                    if (index == 32)
                        g_canvas_helper.Add((RenderColorBufferId)it->first, "PortraitKO1", it->second);
                    else if (index == 33)
                        g_canvas_helper.Add((RenderColorBufferId)it->first, "PortraitKO2", it->second);
                    else if (index == 34)
                        g_canvas_helper.Add((RenderColorBufferId)it->first, "PortraitKO3", it->second);
                    else if (index == 35)
                        g_canvas_helper.Add((RenderColorBufferId)it->first, "PortraitKO4", it->second);
                    else if (index == 36)
                        g_canvas_helper.Add((RenderColorBufferId)it->first, "PortraitKO5", it->second);
                    else if (index == 37)
                        g_canvas_helper.Add((RenderColorBufferId)it->first, "PortraitKO6", it->second);
                    else if (index == 38)
                        g_canvas_helper.Add((RenderColorBufferId)it->first, "PortraitKO7", it->second);
                    else if (index == 39)
                        g_canvas_helper.Add((RenderColorBufferId)it->first, "PortraitKO8", it->second);
                } else if (index >= 40 && index < 48) {
                    if (index == 40)
                        g_canvas_helper.Add((RenderColorBufferId)it->first, "PortraitHUD1", it->second);
                    else if (index == 41)
                        g_canvas_helper.Add((RenderColorBufferId)it->first, "PortraitHUD2", it->second);
                    else if (index == 42)
                        g_canvas_helper.Add((RenderColorBufferId)it->first, "PortraitHUD3", it->second);
                    else if (index == 43)
                        g_canvas_helper.Add((RenderColorBufferId)it->first, "PortraitHUD4", it->second);
                    else if (index == 44)
                        g_canvas_helper.Add((RenderColorBufferId)it->first, "PortraitHUD5", it->second);
                    else if (index == 45)
                        g_canvas_helper.Add((RenderColorBufferId)it->first, "PortraitHUD6", it->second);
                    else if (index == 46)
                        g_canvas_helper.Add((RenderColorBufferId)it->first, "PortraitHUD7", it->second);
                    else if (index == 47)
                        g_canvas_helper.Add((RenderColorBufferId)it->first, "PortraitHUD8", it->second);
                }
            }
        }

        {
            Eva::EmCanvasDesc desc;
            setCanvasDesc(desc, 2, 7, 2, 0, 0);
            g_canvas_helper.Add((RenderDepthBufferId)3, "LowRez Depth", desc);
            setCanvasDesc(desc, 0, 0, 3, 0, 0);
            g_canvas_helper.Add((RenderColorBufferId)0xdc, "Reflect", desc);
            setCanvasDesc(desc, 0, 0, 3, 0, 0);
            g_canvas_helper.Add((RenderColorBufferId)0xe2, "LowRezSmoke", desc);
            setCanvasDesc(desc, 0, 0, 3, 0, 0);
            g_canvas_helper.Add((RenderColorBufferId)0xe3, "LowRezSmoke Mrt", desc);
            setCanvasDesc(desc, 0, 0, 3, 0, 0);
            g_canvas_helper.Add((RenderColorBufferId)0xe4, "LowRezSmoke Temp", desc);
            setCanvasDesc(desc, 0, 1, 3, 0, 0);
            g_canvas_helper.Add((RenderColorBufferId)0xe5, "LowRezSmoke Depth Pfx", desc);
            setCanvasDesc(desc, 0, 0, 3, 0, 0);
            g_canvas_helper.Add((RenderColorBufferId)0xe6, "LowRez Aux Div4", desc);
            setCanvasDesc(desc, 0, 0, 1, 0, 0);
            g_canvas_helper.Add((RenderColorBufferId)0xe7, "HighRez Aux Full", desc);
            setCanvasDesc(desc, 3, 7, 3, 0, 0);
            g_canvas_helper.Add((RenderDepthBufferId)2, "Small Depth", desc);
        }

        {
            std::vector<std::pair<int, Eva::EmCanvasDesc> > descs;
            int last = 0xaa;
            if (config.unk04 >= 0) last = config.unk04 + 10 <= last ? config.unk04 + 10 : last;
            DynToon::DynToonRendererInterface::GetInstancePtr()->MakeDynToonCanvasDesc(11, last, descs);
            for (std::vector<std::pair<int, Eva::EmCanvasDesc> >::iterator it = descs.begin(); it != descs.end(); ++it)
                g_canvas_helper.Add((RenderColorBufferId)it->first, "", it->second);
        }

        {
            Game::Common::SceneColorPaletteManager& palette = GameRenderPass::GetInstancePtr()->GetColorPaletteManager();
            Eva::EmCanvasDesc desc;
            desc.usage = (Eva::EmCanvasUsageId)0;
            desc.format = (Eva::EmCanvasFormatId)0;
            desc.size_mode = 0;
            desc.width = 0;
            desc.height = 0;
            desc.sample_type = (Eva::EmMultiSampleType)0;
            desc.sample_quality = 0;
            palette.MakeColorPaletteCanvasDesc(desc);
            g_canvas_helper.Add((RenderColorBufferId)0xab, "Common Color Palette", desc);
            palette.RegisterCanvas(colorBuffer(0xab));
        }

        {
            Eva::EmCanvasDesc desc;
            setCanvasDesc(desc, 0, 0, 1, 0, 0);
            for (int i = 0xf3; i < 0xf6; ++i) g_canvas_helper.Add((RenderColorBufferId)i, "Main Frame", desc);
            setCanvasDesc(desc, 0, 0, 1, 0, 0);
            for (int i = 0xf6; i < 0xf8; ++i) g_canvas_helper.Add((RenderColorBufferId)i, "Main Frame Capture", desc);
            for (int i = 0xf6; i < 0xf8; ++i)
                GameRenderPass::GetInstancePtr()->FrameCapture().AddCanvasInfo(colorBuffer(i));
        }
    } while (0);
}

void MakeCommonTaskStates(unsigned int flags) {
    GameRenderPassState render_state = GameRenderPass::GetInstancePtr()->GetInitialStateCopy();
    if (render_state.unk04)
        DynToon::DynToonRendererInterface::GetInstancePtr()->MakeDynToonRenderPassTaskState(
            0xffffff, 0x1000050, 0x1000060, (SubScenePriority)2, (SubScenePriority)-1);
    GameRenderPass::GetInstancePtr()->GetColorPaletteManager().MakeColorPaletteRenderPassTaskState(
        0x1000061, (SubScenePriority)3);

    State* state = GetNextTaskState();
    state->m_task.Set(taskProcSmallScene, "Small Scene", 0x1000070, 4, 0);
    {
        TargetDesc target;
        unsigned int color = colorBuffer(0xe6);
        target.color = color;
        target.depth = 0;
        state->SetTarget(target);
    }
    {
        RenderStateBlock& render = *state;
        {
            RasterDesc raster;
            raster.unk00 = 0;
            raster.unk04 = 0;
            render.m_render_flags |= 1;
            render.m_raster = raster;
        }
        render.m_render_flags |= 4;
        render.m_blend = 0x1220122;
    }
    state->m_post.mode = 3;

    state = GetNextTaskState();
    state->m_task.Set(taskProcLargeScene, "Large Scene", 0x1000071, 4, 0);
    {
        TargetDesc target;
        unsigned int color = colorBuffer(0xe7);
        target.color = color;
        target.depth = 0;
        state->SetTarget(target);
    }
    {
        RenderStateBlock& render = *state;
        {
            RasterDesc raster;
            raster.unk00 = 0;
            raster.unk04 = 0;
            render.m_render_flags |= 1;
            render.m_raster = raster;
        }
        render.m_render_flags |= 4;
        render.m_blend = 0x1220122;
    }
    state->m_post.mode = 1;

    if (render_state.unk18) {
        state = GetNextTaskState();
        state->m_task.Set(taskProcReflectReset, "Reflect Reset", 0x10000fe, 8, 0);

        state = GetNextTaskState();
        state->m_task.Set(taskProcChangeRenderTarget, "Reflect Mask", 0x10000ff, 8, 1);
        {
            TargetDesc target;
            unsigned int color = colorBuffer(0xdc);
        target.color = color;
            target.unk10 = 0xffffffff;
            unsigned int depth = depthBuffer(2);
        target.depth = depth;
            state->SetTarget(target);
        }
        {
            ClearDesc clear;
            clear.color = 0xff404040;
            state->SetClear(clear);
        }

        state = GetNextTaskState();
        state->m_task.Set(taskProcReflect, "Reflect", 0x1000100, 9, 0);
        {
            RenderStateBlock& render = *state;
            render.m_render_flags |= 8;
            render.m_unk2e8 = 1;
            {
                RasterDesc raster;
                raster.unk00 = 1;
                raster.unk04 = 1;
                render.m_render_flags |= 1;
                render.m_raster = raster;
            }
        }
        {
            ClearDesc clear;
            clear.flags = 0x10;
            state->SetClear(clear);
        }
    }

    if (flags & 0x20) {
        state = GetNextTaskState();
        state->m_task.Set(taskProcPreRenderShadow, "PreRenderShadow", 0x1000300, 10, 0);
        {
            TargetDesc target;
            unsigned int color = colorBuffer(0xf1);
        target.color = color;
            unsigned int depth = depthBuffer(4);
        target.depth = depth;
            state->SetTarget(target);
        }
        {
            ClearDesc clear;
            clear.color = 0xffffffff;
            state->SetClear(clear);
        }

        state = GetNextTaskState();
        state->m_task.Set(taskProcRigidShadowAlphaKill, "RigidShadowAlphaKill", 0x1000301, 10, 1);
        state = GetNextTaskState();
        state->m_task.Set(taskProcSkinningShadowAlphaKill, "SkinningShadowAlphaKill", 0x1000302, 10, 2);
        state = GetNextTaskState();
        state->m_task.Set(taskProcRigidShadow, "RigidShadow", 0x1000303, 10, 3);
        state = GetNextTaskState();
        state->m_task.Set(taskProcSkinningShadow, "SkinningShadow", 0x1000304, 10, 4);
    }

    if (render_state.unk58) {
        state = GetNextTaskState();
        state->m_task.Set(taskProcGrassActionMap, "renderGrassActionMap", 0x1000500, 11, 0);
        {
            TargetDesc target;
            unsigned int color = colorBuffer(0xf2);
        target.color = color;
            target.depth = 0;
            state->SetTarget(target);
        }
    }

    state = GetNextTaskState();
    state->m_task.Set(taskProcCharaSubBufferNormal, "CharaSubBuffer Normal", 0x1410000, 12, 1);
    {
        TargetDesc target;
        unsigned int color = colorBuffer(3);
        target.color = color;
        unsigned int depth = depthBuffer(0);
        target.depth = depth;
        state->SetTarget(target);
    }
    {
        RenderStateBlock& render = *state;
        render.m_render_flags |= 4;
        render.m_blend = 0x1220122;
    }
    {
        ClearDesc clear;
        clear.color = 0x808000;
        state->SetClear(clear);
    }

    state = GetNextTaskState();
    state->m_task.Set(taskProcCharaSubBufferColor, "CharaSubBuffer Color", 0x1420000, 13, 0);
    {
        TargetDesc target;
        unsigned int color = colorBuffer(0);
        target.color = color;
        unsigned int unk10 = colorBuffer(9);
        target.unk10 = unk10;
        unsigned int depth = depthBuffer(0);
        target.depth = depth;
        state->SetTarget(target);
    }
    {
        ClearDesc clear;
        state->SetClear(clear);
    }
    {
        RenderStateBlock& render = *state;
        {
            WriteMaskDesc mask;
            mask.unk00 = 0xf;
            mask.unk04 = 0xf;
            render.m_render_flags |= 0x10;
            render.m_write_mask = mask;
        }
    }

    state = GetNextTaskState();
    state->m_task.Set(taskProcCharaSubBufferEdgeLine, "CharaSubBuffer EdgeLine", 0x1430000, 14, 11);
    {
        TargetDesc target;
        unsigned int color = colorBuffer(8);
        target.color = color;
        target.depth = 0;
        state->SetTarget(target);
    }
    {
        RenderStateBlock& render = *state;
        {
            RasterDesc raster;
            raster.unk00 = 0;
            raster.unk04 = 0;
            render.m_render_flags |= 1;
            render.m_raster = raster;
        }
        {
            WriteMaskDesc mask;
            mask.unk00 = 0xf;
            mask.unk04 = 0xf;
            render.m_render_flags |= 0x10;
            render.m_write_mask = mask;
        }
        render.m_render_flags |= 4;
        render.m_blend = 0x1220122;
    }
    {
        TextureDesc textures;
        TextureDesc::Entry entry;
        entry.unk04 = 0;
        unsigned int canvas = colorBuffer(3);
        entry.canvas = canvas;
        textures.Add(entry);
        entry.unk04 = 1;
        canvas = colorBuffer(0);
        entry.canvas = canvas;
        textures.Add(entry);
        state->SetTextures(textures);
        state->CreateSamplers();
    }
    state->m_post.mode = 1;
}

// The states of the scene itself, in the order the tasks run.
void MakeSceneTaskStates(unsigned int) {
    GameRenderPassState render_state = GameRenderPass::GetInstancePtr()->GetInitialStateCopy();
    Game::Common::System::RenderSettingDesc settings;
    Game::Common::System::RenderSettings::GetDesc(settings);

    State* state = GetNextTaskState();
    state->m_task.Set(taskProcNormalDepthMap, "renderNormalDepthMap", 0x1500000, 21, 0);
    {
        TargetDesc target;
        unsigned int color = colorBuffer(3);
        target.color = color;
        unsigned int unk10 = colorBuffer(7);
        target.unk10 = unk10;
        unsigned int depth = depthBuffer(0);
        target.depth = depth;
        state->SetTarget(target);
    }
    {
        RenderStateBlock& render = *state;
        {
            WriteMaskDesc mask;
            mask.unk04 = 0xf;
            mask.unk00 = 0xf;
            render.m_render_flags |= 0x10;
            render.m_write_mask = mask;
        }
    }
    {
        ClearDesc clear;
        clear.color = 0x808000;
        state->SetClear(clear);
    }

    state = GetNextTaskState();
    state->m_task.Set(taskProcFlatNormalDepthMap, "renderFlatNormalDepthMap", 0x1500001, 21, 2);

    if (!render_state.unk34) {
        state = GetNextTaskState();
        state->m_task.Set(taskProcVelocityMap, "renderVelocityMap", 0x1510000, 22, 0);
        {
            TargetDesc target;
            unsigned int color = colorBuffer(4);
            target.color = color;
            unsigned int depth = depthBuffer(1);
            target.depth = depth;
            state->SetTarget(target);
        }
        {
            ClearDesc clear;
            clear.color = 0x808080;
            state->SetClear(clear);
        }
        {
            RenderStateBlock& render = *state;
            render.m_render_flags |= 8;
            render.m_unk2e8 = 0;
        }

        state = GetNextTaskState();
        state->m_task.Set(taskProcVelocityMapRigid, "renderVelocityMapRigid", 0x1510001, 22, 2);
        state = GetNextTaskState();
        state->m_task.Set(taskProcVelocityMapReset, "renderVelocityMapReset", 0x1510002, 22, 4);
    }

    state = GetNextTaskState();
    state->m_task.Set(taskProcHUDCharaEdge, "renderHUDCharaEdge", 0x1525000, 23, 2);
    {
        RenderStateBlock& render = *state;
        {
            WriteMaskDesc mask;
            mask.unk04 = 0xf;
            mask.unk00 = 0xf;
            render.m_render_flags |= 0x10;
            render.m_write_mask = mask;
        }
        {
            RasterDesc raster;
            raster.unk00 = 0;
            raster.unk04 = 0;
            render.m_render_flags |= 1;
            render.m_raster = raster;
        }
        render.m_render_flags |= 4;
        render.m_blend = 0x1220122;
    }
    {
        TargetDesc target;
        unsigned int color = colorBuffer(6);
        target.color = color;
        state->SetTarget(target);
    }
    {
        TextureDesc textures;
        {
            TextureDesc::Entry entry;
            entry.unk04 = 0;
            unsigned int canvas = colorBuffer(3);
            entry.canvas = canvas;
            entry.filter_mag = TextureFilter_Point;
            entry.filter_min = TextureFilter_Point;
            entry.address_u = TextureAddress_Clamp;
            entry.address_v = TextureAddress_Clamp;
            entry.filter_mip = TextureFilter_Point;
            textures.Add(entry);
        }
        {
            TextureDesc::Entry entry;
            entry.unk04 = 1;
            unsigned int canvas = depthBuffer(0);
            entry.canvas = canvas;
            entry.filter_mag = TextureFilter_Point;
            entry.filter_min = TextureFilter_Point;
            entry.address_u = TextureAddress_Clamp;
            entry.address_v = TextureAddress_Clamp;
            entry.filter_mip = TextureFilter_Point;
            textures.Add(entry);
        }
        {
            TextureDesc::Entry entry;
            entry.unk04 = 2;
            unsigned int canvas = colorBuffer(0xab);
            entry.canvas = canvas;
            entry.filter_mag = TextureFilter_Point;
            entry.filter_min = TextureFilter_Point;
            entry.address_u = TextureAddress_Clamp;
            entry.address_v = TextureAddress_Clamp;
            entry.filter_mip = TextureFilter_Point;
            textures.Add(entry);
        }
        {
            TextureDesc::Entry entry;
            entry.unk04 = 3;
            unsigned int canvas = colorBuffer(7);
            entry.canvas = canvas;
            entry.filter_mag = TextureFilter_Point;
            entry.filter_min = TextureFilter_Point;
            entry.address_u = TextureAddress_Clamp;
            entry.address_v = TextureAddress_Clamp;
            entry.filter_mip = TextureFilter_Point;
            textures.Add(entry);
        }
        state->SetTextures(textures);
        state->CreateSamplers();
    }
    {
        ClearDesc clear;
        clear.flags = 0xf;
        state->SetClear(clear);
    }
    state->m_post.mode = 1;

    state = GetNextTaskState();
    state->m_task.Set(taskProcBgTransparent, "BGTransparent", 0x1550000, 25, 0);
    {
        TargetDesc target;
        unsigned int color = colorBuffer(0xdd);
        target.color = color;
        unsigned int unk10 = colorBuffer(0xde);
        target.unk10 = unk10;
        unsigned int depth = depthBuffer(3);
        target.depth = depth;
        state->SetTarget(target);
    }
    {
        RenderStateBlock& render = *state;
        {
            WriteMaskDesc mask;
            mask.unk00 = 0xf;
            mask.unk04 = 0;
            render.m_render_flags |= 0x10;
            render.m_write_mask = mask;
        }
    }

    state = GetNextTaskState();
    state->m_task.Set(taskProcClearFarBg, "Far BG Clear", 0x1550001, 26, 0);
    {
        TargetDesc target;
        unsigned int color = colorBuffer(10);
        target.color = color;
        target.unk10 = 0xffffffff;
        target.depth = 0;
        state->SetTarget(target);
    }
    {
        ClearDesc clear;
        clear.flags = 0xf;
        state->SetClear(clear);
    }

    state = GetNextTaskState();
    state->m_task.Set(taskProcChangeRenderTarget, "ChangeMainRT", 0x15fffff, 26, 2);
    {
        TargetDesc target;
        unsigned int color = render_state.unk14 ? colorBuffer(2) : colorBuffer(0);
        target.color = color;
        unsigned int unk10 = colorBuffer(1);
        target.unk10 = unk10;
        unsigned int depth = depthBuffer(0);
        target.depth = depth;
        state->SecondaryBlock().SetTarget(target);
    }

    state = GetNextTaskState();
    state->m_task.Set(taskProcMenuCmnBgBegin, "MenuCmnBg Begin", 0x15ffffe, 27, 0);
    state = GetNextTaskState();
    state->m_task.Set(taskProcMenuCmnBgEnd, "MenuCmnBg End", 0x15ffffe, 27, 15);
    state = GetNextTaskState();
    state->m_task.Set(taskProcCharaBegin, "Chara Begin", 0x15ffffe, 28, 0);
    state = GetNextTaskState();
    state->m_task.Set(taskProcCharaEnd, "Chara End", 0x15ffffe, 28, 11);
    state = GetNextTaskState();
    state->m_task.Set(taskProcStageMainOpaqueBegin, "StageMainOpaqueBegin", 0x15fffff, 29, 11);

    if (render_state.unk10) {
        if (DecalManager* decals = DecalManager::GetInstancePtr()) {
            Game::Common::DecalRenderPassDesc desc;
            desc.arg = 0x1700000;
            decals->MakeDecalRenderPassTaskState(desc);
        }
    }

    state = GetNextTaskState();
    state->m_task.Set(taskProcStageMainOpaqueEnd, "StageMainOpaqueEnd", 0x15fffff, 30, 5);

    state = GetNextTaskState();
    state->m_task.Set(taskProcEdgeLine, "EdgeLine", 0x3500000, 30, 5);
    {
        RenderStateBlock& render = *state;
        {
            RasterDesc raster;
            raster.unk00 = 0;
            raster.unk04 = 0;
            render.m_render_flags |= 1;
            render.m_raster = raster;
        }
        render.m_render_flags |= 4;
        render.m_blend = 0x6250625;
        {
            WriteMaskDesc mask;
            mask.unk00 = 0xf;
            mask.unk04 = 0;
            render.m_render_flags |= 0x10;
            render.m_write_mask = mask;
        }
        {
            DepthStencilDesc stencil;
            stencil.unk00 = 1;
            stencil.unk04 = 0x80;
            stencil.unk08 = (Eva::EmCmpType)3;
            stencil.unk0c = 0x80;
            stencil.unk10 = 0x80;
            stencil.unk14 = (Eva::EmStencilOp)1;
            stencil.unk18 = (Eva::EmStencilOp)1;
            stencil.unk1c = (Eva::EmStencilOp)1;
            render.m_render_flags |= 2;
            render.m_depth_stencil = stencil;
        }
    }
    {
        TextureDesc textures;
        {
            TextureDesc::Entry entry;
            entry.unk04 = 0;
            unsigned int canvas = colorBuffer(3);
            entry.canvas = canvas;
            textures.Add(entry);
        }
        state->SetTextures(textures);
        state->CreateSamplers();
    }
    state->m_post.mode = 1;

    state = GetNextTaskState();
    state->m_task.Set(taskProcFarBg, "Far BG", 0x3550000, 31, 0);
    state = GetNextTaskState();
    state->m_task.Set(taskProcResetFarBg, "Far BG Reset", 0x3550001, 31, 15);
    {
        RenderStateBlock& render = *state;
        {
            WriteMaskDesc mask;
            mask.unk00 = 0;
            mask.unk04 = 0;
            render.m_render_flags |= 0x10;
            render.m_write_mask = mask;
        }
        {
            RasterDesc raster;
            raster.unk00 = 1;
            raster.unk04 = 1;
            render.m_render_flags |= 1;
            render.m_raster = raster;
        }
    }
    state->m_post.mode = 1;

    state = GetNextTaskState();
    state->m_task.Set(taskProcVfxBgNoEdgePre, "renderVfxBgPre", 0x3550002, 32, 0);
    state = GetNextTaskState();
    state->m_task.Set(taskProcVfxBgPost, "renderVfxBgPost", 0x3550003, 32, 15);

    state = GetNextTaskState();
    state->m_task.Set(taskProcMergeCharaSubBufferTransparent, "Merge CharaSubBuffer Transparent", 0x35fffff, 33, 0);
    {
        RenderStateBlock& render = *state;
        {
            RasterDesc raster;
            raster.unk00 = 1;
            raster.unk04 = 1;
            render.m_render_flags |= 1;
            render.m_raster = raster;
        }
        {
            DepthStencilDesc stencil;
            stencil.unk00 = 1;
            stencil.unk04 = 0x80;
            stencil.unk08 = (Eva::EmCmpType)8;
            stencil.unk0c = 0x80;
            stencil.unk10 = 0x80;
            stencil.unk14 = (Eva::EmStencilOp)1;
            stencil.unk18 = (Eva::EmStencilOp)1;
            stencil.unk1c = (Eva::EmStencilOp)3;
            render.m_render_flags |= 2;
            render.m_depth_stencil = stencil;
        }
        render.m_render_flags |= 4;
        render.m_blend = 0x6250625;
    }
    {
        TextureDesc textures;
        TextureDesc::Entry entry;
        entry.unk04 = 0;
        unsigned int canvas = colorBuffer(8);
        entry.canvas = canvas;
        entry.filter_mag = TextureFilter_Point;
        entry.filter_min = TextureFilter_Point;
        entry.address_u = TextureAddress_Clamp;
        entry.address_v = TextureAddress_Clamp;
        textures.Add(entry);
        entry.unk04 = 1;
        canvas = colorBuffer(9);
        entry.canvas = canvas;
        entry.filter_mip = TextureFilter_Point;
        textures.Add(entry);
        entry.unk04 = 2;
        canvas = colorBuffer(5);
        entry.canvas = canvas;
        textures.Add(entry);
        state->SetTextures(textures);
        state->CreateSamplers();
    }
    state->m_post.mode = 1;

    state = GetNextTaskState();
    state->m_task.Set(taskProcBgEdgeLineMask, "BgEdgeLineMask", 0x3600000, 33, 2);
    {
        RenderStateBlock& render = *state;
        {
            RasterDesc raster;
            raster.unk00 = 0;
            raster.unk04 = 0;
            render.m_render_flags |= 1;
            render.m_raster = raster;
        }
        render.m_render_flags |= 4;
        render.m_blend = 0x1220122;
        {
            WriteMaskDesc mask;
            mask.unk00 = 8;
            mask.unk04 = 0;
            render.m_render_flags |= 0x10;
            render.m_write_mask = mask;
        }
        {
            DepthStencilDesc stencil;
            stencil.unk00 = 1;
            stencil.unk04 = 0x80;
            stencil.unk08 = (Eva::EmCmpType)3;
            stencil.unk0c = 0x80;
            stencil.unk10 = 0x80;
            stencil.unk14 = (Eva::EmStencilOp)1;
            stencil.unk18 = (Eva::EmStencilOp)1;
            stencil.unk1c = (Eva::EmStencilOp)1;
            render.m_render_flags |= 2;
            render.m_depth_stencil = stencil;
        }
    }
    state->m_post.mode = 1;

    if (render_state.unk14) {
        state = GetNextTaskState();
        state->m_task.Set(taskProcBgEdgeLine, "BgEdgeLine", 0x3600001, 33, 5);
        {
            TargetDesc target;
            unsigned int color = colorBuffer(0);
            target.color = color;
            unsigned int unk10 = colorBuffer(1);
            target.unk10 = unk10;
            target.depth = 0;
            state->SetTarget(target);
        }
        {
            RenderStateBlock& render = *state;
            {
                RasterDesc raster;
                raster.unk00 = 0;
                raster.unk04 = 0;
                render.m_render_flags |= 1;
                render.m_raster = raster;
            }
            render.m_render_flags |= 4;
            render.m_blend = 0x1220122;
            {
                WriteMaskDesc mask;
                mask.unk00 = 0xf;
                mask.unk04 = 0;
                render.m_render_flags |= 0x10;
                render.m_write_mask = mask;
            }
        }
        {
            TextureDesc textures;
            {
                TextureDesc::Entry entry;
                entry.unk04 = 0;
                unsigned int canvas = colorBuffer(2);
                entry.canvas = canvas;
                textures.Add(entry);
            }
            {
                TextureDesc::Entry entry;
                entry.unk04 = 1;
                unsigned int canvas = depthBuffer(0);
                entry.canvas = canvas;
                textures.Add(entry);
            }
            state->SetTextures(textures);
            state->CreateSamplers();
        }
        state->m_post.mode = 1;
    } else {
        state = GetNextTaskState();
        state->m_task.Set(taskProcRefract, "renderRefract", 0x3600001, 33, 5);
        {
            TargetDesc target;
            unsigned int color = colorBuffer(2);
            target.color = color;
            target.unk10 = 0xffffffff;
            target.depth = 0;
            state->SetTarget(target);
        }
        {
            RenderStateBlock& render = *state;
            {
                RasterDesc raster;
                raster.unk00 = 0;
                raster.unk04 = 0;
                render.m_render_flags |= 1;
                render.m_raster = raster;
            }
            render.m_render_flags |= 4;
            render.m_blend = 0x1220122;
            {
                WriteMaskDesc mask;
                mask.unk00 = 0xf;
                mask.unk04 = 0;
                render.m_render_flags |= 0x10;
                render.m_write_mask = mask;
            }
        }
        {
            TextureDesc textures;
            {
                TextureDesc::Entry entry;
                entry.unk04 = 0;
                unsigned int canvas = colorBuffer(0);
                entry.canvas = canvas;
                textures.Add(entry);
            }
            state->SetTextures(textures);
            state->CreateSamplers();
        }
        state->m_post.mode = 1;
    }

    state = GetNextTaskState();
    state->m_task.Set(taskProcChangeRenderTarget, "No Edge And No Depth Test of Water", 0x3700000, 34, 0);
    {
        TargetDesc target;
        unsigned int color = colorBuffer(0);
        target.color = color;
        unsigned int unk10 = colorBuffer(1);
        target.unk10 = unk10;
        unsigned int depth = depthBuffer(0);
        target.depth = depth;
        state->SetTarget(target);
    }
    {
        RenderStateBlock& render = *state;
        {
            RasterDesc raster;
            raster.unk00 = 1;
            raster.unk04 = 1;
            render.m_render_flags |= 1;
            render.m_raster = raster;
        }
        render.m_render_flags |= 4;
        render.m_blend = 0x6250625;
    }

    state = GetNextTaskState();
    state->m_task.Set(taskProcVfxBgPre, "renderVfxBgNoEdgePre", 0x3700001, 35, 0);
    state = GetNextTaskState();
    state->m_task.Set(taskProcVfxBgNoEdgePost, "renderVfxBgNoEdgePost", 0x3700001, 35, 15);

    if (render_state.unk18) {
        state = GetNextTaskState();
        state->m_task.Set(taskProcResetPfxDepth, "DepthBuf To PfxDepth For Water Reset", 0x3800000, 36, 0);
        state = GetNextTaskState();
        state->m_task.Set(taskProcDepthBufToPfxDepth, "DepthBuf To PfxDepth For Water", 0x3800000, 36, 1);
        {
            TargetDesc target;
            unsigned int color = colorBuffer(5);
            target.color = color;
            target.unk10 = 0xffffffff;
            target.depth = 0;
            state->SetTarget(target);
        }
        {
            RenderStateBlock& render = *state;
            {
                RasterDesc raster;
                raster.unk00 = 0;
                raster.unk04 = 0;
                render.m_render_flags |= 1;
                render.m_raster = raster;
            }
            render.m_render_flags |= 4;
            render.m_blend = 0x1220122;
        }
        {
            TextureDesc textures;
            {
                TextureDesc::Entry entry;
                entry.unk04 = 0;
                unsigned int canvas = depthBuffer(0);
                entry.canvas = canvas;
                textures.Add(entry);
            }
            state->SetTextures(textures);
            state->CreateSamplers();
        }
        state->m_post.mode = 1;
    }

    if (render_state.unk28 == 1) {
        if (settings.unk34 == 1) {
            state = GetNextTaskState();
            state->m_task.Set(taskProcSSReflectionImage, "SS Reflection Image", 0x3900000, 37, 1);
            {
                TargetDesc target;
                unsigned int color = colorBuffer(0xe0);
                target.color = color;
                target.depth = 0;
                state->SetTarget(target);
            }
            {
                TextureDesc textures;
                TextureDesc::Entry entry;
                entry.unk04 = 12;
                unsigned int canvas = colorBuffer(0);
                entry.canvas = canvas;
                entry.address_u = TextureAddress_Clamp;
                entry.address_v = TextureAddress_Clamp;
                entry.filter_min = TextureFilter_Linear;
                entry.filter_mag = TextureFilter_Linear;
                textures.Add(entry);
                entry.unk04 = 10;
                canvas = colorBuffer(5);
                entry.canvas = canvas;
                entry.filter_min = TextureFilter_Point;
                entry.filter_mag = TextureFilter_Point;
                entry.filter_mip = TextureFilter_Point;
                textures.Add(entry);
                state->SetTextures(textures);
                state->CreateSamplers();
            }
            {
                RenderStateBlock& render = *state;
                {
                    RasterDesc raster;
                    raster.unk00 = 0;
                    raster.unk04 = 0;
                    render.m_render_flags |= 1;
                    render.m_raster = raster;
                }
                render.m_render_flags |= 4;
                render.m_blend = 0x1220122;
            }
            {
                ClearDesc clear;
                clear.flags = 0xf;
                state->SetClear(clear);
            }
            state->m_post.mode = 0;
            state->m_post.width = 640.0f;
            state->m_post.height = 360.0f;
            state->m_post.target_width = 640.0f;
            state->m_post.target_height = 360.0f;

            state = GetNextTaskState();
            state->m_task.Set(taskProcSSReflectionBlur, "SS Reflection Blur", 0x3900000, 37, 2);
            {
                TargetDesc target;
                unsigned int color = colorBuffer(0xe1);
                target.color = color;
                target.depth = 0;
                state->SetTarget(target);
            }
            {
                TextureDesc textures;
                TextureDesc::Entry entry;
                entry.unk04 = 0;
                unsigned int canvas = colorBuffer(0xe0);
                entry.canvas = canvas;
                entry.address_u = TextureAddress_Clamp;
                entry.address_v = TextureAddress_Clamp;
                entry.filter_min = TextureFilter_Linear;
                entry.filter_mag = TextureFilter_Linear;
                textures.Add(entry);
                state->SetTextures(textures);
                state->CreateSamplers();
            }
            {
                RenderStateBlock& render = *state;
                {
                    RasterDesc raster;
                    raster.unk00 = 0;
                    raster.unk04 = 0;
                    render.m_render_flags |= 1;
                    render.m_raster = raster;
                }
            }
            state->m_post.mode = 0;
            state->m_post.width = 640.0f;
            state->m_post.height = 360.0f;
            state->m_post.target_width = 640.0f;
            state->m_post.target_height = 360.0f;
        } else {
            MakeSSReflexImageTaskState(0x3900000, 0x25, 0, 0xdd, 1.0f, 1.0f);
            MakeSSReflexImageTaskState(0x3900000, 0x25, 0xdd, 0xde, 1.0f, 0.5f);
            MakeSSReflexImageTaskState(0x3900000, 0x25, 0xde, 0xdd, 1.0f, 0.5f);
            MakeSSReflexImageTaskState(0x3900000, 0x25, 0xdd, 0xe0, 0.125f, 0.5f);
            state = GetNextTaskState();
            state->m_task.Set(taskProcSSReflectionImage, "SS Reflection Image", 0x3900000, 37, 1);
            {
                TargetDesc target;
                unsigned int color = colorBuffer(0xe1);
                target.color = color;
                target.depth = 0;
                state->SetTarget(target);
            }
            {
                TextureDesc textures;
                TextureDesc::Entry entry;
                entry.unk04 = 12;
                unsigned int canvas = colorBuffer(0xe0);
                entry.canvas = canvas;
                entry.address_u = TextureAddress_Clamp;
                entry.address_v = TextureAddress_Clamp;
                entry.filter_min = TextureFilter_Linear;
                entry.filter_mag = TextureFilter_Linear;
                textures.Add(entry);
                entry.unk04 = 10;
                canvas = colorBuffer(5);
                entry.canvas = canvas;
                entry.filter_min = TextureFilter_Point;
                entry.filter_mag = TextureFilter_Point;
                entry.filter_mip = TextureFilter_Point;
                textures.Add(entry);
                state->SetTextures(textures);
                state->CreateSamplers();
            }
            {
                RenderStateBlock& render = *state;
                {
                    RasterDesc raster;
                    raster.unk00 = 0;
                    raster.unk04 = 0;
                    render.m_render_flags |= 1;
                    render.m_raster = raster;
                }
                render.m_render_flags |= 4;
                render.m_blend = 0x1220122;
            }
            {
                ClearDesc clear;
                clear.flags = 0xf;
                state->SetClear(clear);
            }
            state->m_post.mode = 0;
            state->m_post.width = 640.0f;
            state->m_post.height = 45.0f;
            state->m_post.target_width = 640.0f;
            state->m_post.target_height = 45.0f;
        }

        state = GetNextTaskState();
        state->m_task.Set(taskProcSSReflectionMerge, "SS Reflection Merge", 0x3900000, 37, 2);
        {
            TargetDesc target;
            unsigned int color = colorBuffer(0xdc);
            target.color = color;
            target.depth = 0;
            state->SetTarget(target);
        }
        {
            RenderStateBlock& render = *state;
            {
                RasterDesc raster;
                raster.unk00 = 0;
                raster.unk04 = 0;
                render.m_render_flags |= 1;
                render.m_raster = raster;
            }
            render.m_render_flags |= 4;
            render.m_blend = 0x6250625;
            {
                WriteMaskDesc mask;
                mask.unk04 = 0xf;
                mask.unk00 = 7;
                render.m_render_flags |= 0x10;
                render.m_write_mask = mask;
            }
        }
        {
            TextureDesc textures;
            {
                TextureDesc::Entry entry;
                entry.unk04 = 0;
                unsigned int canvas = colorBuffer(0xe1);
                entry.canvas = canvas;
                entry.filter_min = TextureFilter_Linear;
                entry.filter_mag = TextureFilter_Linear;
                textures.Add(entry);
            }
            state->SetTextures(textures);
            state->CreateSamplers();
        }
        state->m_post.mode = 3;
    }

    state = GetNextTaskState();
    state->m_task.Set(taskProcChangeRenderTarget, "Post SS Reflection", 0x3900000, 37, 15);
    {
        TargetDesc target;
        unsigned int color = colorBuffer(0);
        target.color = color;
        unsigned int unk10 = colorBuffer(1);
        target.unk10 = unk10;
        unsigned int depth = depthBuffer(0);
        target.depth = depth;
        state->SecondaryBlock().SetTarget(target);
    }
    if (settings.unk34 == 1 && render_state.unk28 == 1) {
        unsigned int source = 0xe6;
        if (Scene* scene = Scene::GetInstancePtr()) source += !scene->IsLargeSceneEnabled() ? 0 : 1;
        {
            TextureDesc textures;
            {
                TextureDesc::Entry entry;
                entry.unk04 = 12;
                unsigned int canvas = colorBuffer(source);
                entry.canvas = canvas;
                entry.filter_mag = TextureFilter_Linear;
                entry.filter_min = TextureFilter_Linear;
                entry.address_u = TextureAddress_Wrap;
                entry.address_v = TextureAddress_Wrap;
                textures.Add(entry);
            }
            state->SecondaryBlock().SetTextures(textures);
            state->SecondaryBlock().CreateSamplers();
        }
    }

    if (render_state.unk18) {
        if (render_state.unk5c) {
            state = GetNextTaskState();
            state->m_task.Set(taskProcGenerateNoise, "Generate Noise", 0xffffff, 1, 0);
        }
        state = GetNextTaskState();
        state->m_task.Set(taskProcWater, "Water", 0x4000000, 38, 0);
        {
            TextureDesc textures;
            {
                TextureDesc::Entry entry;
                entry.unk04 = 10;
                unsigned int canvas = colorBuffer(5);
                entry.canvas = canvas;
                entry.filter_mag = TextureFilter_Point;
                entry.filter_min = TextureFilter_Point;
                entry.address_u = TextureAddress_Wrap;
                entry.address_v = TextureAddress_Wrap;
                entry.filter_mip = TextureFilter_Point;
                textures.Add(entry);
            }
            if (render_state.unk5c) {
                {
                    TextureDesc::Entry entry;
                    entry.unk04 = 13;
                    unsigned int canvas = colorBuffer(0xf9);
                    entry.canvas = canvas;
                    entry.filter_mag = TextureFilter_Linear;
                    entry.filter_min = TextureFilter_Linear;
                    entry.address_u = TextureAddress_Wrap;
                    entry.address_v = TextureAddress_Wrap;
                    textures.Add(entry);
                }
            }
            state->SetTextures(textures);
            state->CreateSamplers();
        }
        {
            RenderStateBlock& render = *state;
            {
                RasterDesc raster;
                raster.unk00 = 1;
                raster.unk04 = 1;
                render.m_render_flags |= 1;
                render.m_raster = raster;
            }
        }
    }

    state = GetNextTaskState();
    state->m_task.Set(taskProcResetPfxDepth, "DepthBuf To PfxDepth Reset", 0x4440000, 40, 0);
    state = GetNextTaskState();
    state->m_task.Set(taskProcDepthBufToPfxDepth, "DepthBuf To PfxDepth", 0x4440000, 40, 1);
    {
        TargetDesc target;
        unsigned int color = colorBuffer(5);
        target.color = color;
        target.unk10 = 0xffffffff;
        target.depth = 0;
        state->SetTarget(target);
    }
    {
        RenderStateBlock& render = *state;
        {
            RasterDesc raster;
            raster.unk00 = 0;
            raster.unk04 = 0;
            render.m_render_flags |= 1;
            render.m_raster = raster;
        }
        render.m_render_flags |= 4;
        render.m_blend = 0x1220122;
    }
    {
        TextureDesc textures;
        {
            TextureDesc::Entry entry;
            entry.unk04 = 0;
            unsigned int canvas = depthBuffer(0);
            entry.canvas = canvas;
            textures.Add(entry);
        }
        state->SetTextures(textures);
        state->CreateSamplers();
    }
    state->m_post.mode = 1;
    {
        TargetDesc target;
        unsigned int color = colorBuffer(0);
        target.color = color;
        unsigned int unk10 = colorBuffer(1);
        target.unk10 = unk10;
        unsigned int depth = depthBuffer(0);
        target.depth = depth;
        state->SecondaryBlock().SetTarget(target);
    }

    state = GetNextTaskState();
    state->m_task.Set(taskProcMergeBgTransparent, "Merge BGTransparent", 0x4300000, 41, 10);
    {
        RenderStateBlock& render = *state;
        {
            RasterDesc raster;
            raster.unk00 = 1;
            raster.unk04 = 0;
            render.m_render_flags |= 1;
            render.m_raster = raster;
        }
        render.m_render_flags |= 4;
        render.m_blend = 0x6210625;
        {
            WriteMaskDesc mask;
            mask.unk00 = 0xf;
            mask.unk04 = 0;
            render.m_render_flags |= 0x10;
            render.m_write_mask = mask;
        }
    }
    {
        TextureDesc textures;
        TextureDesc::Entry entry;
        entry.unk04 = 0;
        unsigned int canvas = colorBuffer(0xdd);
        entry.canvas = canvas;
        entry.filter_mag = TextureFilter_Linear;
        entry.filter_min = TextureFilter_Linear;
        entry.address_u = TextureAddress_Clamp;
        entry.address_v = TextureAddress_Clamp;
        textures.Add(entry);
        entry.unk04 = 10;
        canvas = depthBuffer(3);
        entry.canvas = canvas;
        entry.filter_mag = TextureFilter_Point;
        entry.filter_min = TextureFilter_Point;
        textures.Add(entry);
        state->SetTextures(textures);
        state->CreateSamplers();
    }
    state->m_post.mode = 2;

    state = GetNextTaskState();
    state->m_task.Set(taskProcBgFill, "BG Fill", 0x4380000, 42, 0);
    {
        RenderStateBlock& render = *state;
        {
            RasterDesc raster;
            raster.unk00 = 0;
            raster.unk04 = 0;
            render.m_render_flags |= 1;
            render.m_raster = raster;
        }
        {
            WriteMaskDesc mask;
            mask.unk00 = 0xf;
            mask.unk04 = 0;
            render.m_render_flags |= 0x10;
            render.m_write_mask = mask;
        }
        {
            DepthStencilDesc stencil;
            stencil.unk00 = 1;
            stencil.unk04 = 0x80;
            stencil.unk08 = (Eva::EmCmpType)6;
            stencil.unk0c = 0x80;
            stencil.unk10 = 0x80;
            stencil.unk14 = (Eva::EmStencilOp)1;
            stencil.unk18 = (Eva::EmStencilOp)1;
            stencil.unk1c = (Eva::EmStencilOp)1;
            render.m_render_flags |= 2;
            render.m_depth_stencil = stencil;
        }
    }
    {
        TextureDesc textures;
        TextureDesc::Entry entry;
        entry.unk04 = 10;
        unsigned int canvas = colorBuffer(5);
        entry.canvas = canvas;
        entry.filter_mag = TextureFilter_Point;
        entry.filter_min = TextureFilter_Point;
        entry.address_u = TextureAddress_Wrap;
        entry.address_v = TextureAddress_Wrap;
        entry.filter_mip = TextureFilter_Point;
        textures.Add(entry);
        entry.unk04 = 11;
        canvas = colorBuffer(2);
        entry.canvas = canvas;
        textures.Add(entry);
        state->SetTextures(textures);
        state->CreateSamplers();
    }
    state->m_post.mode = 1;

    state = GetNextTaskState();
    state->m_task.Set(taskProcPreVfx, "Pre VFX", 0x152ffff, 45, 0);
    {
        TextureDesc textures;
        TextureDesc::Entry entry;
        entry.unk04 = 10;
        unsigned int canvas = colorBuffer(5);
        entry.canvas = canvas;
        entry.filter_mag = TextureFilter_Point;
        entry.filter_min = TextureFilter_Point;
        entry.address_u = TextureAddress_Wrap;
        entry.address_v = TextureAddress_Wrap;
        entry.filter_mip = TextureFilter_Point;
        textures.Add(entry);
        entry.unk04 = 11;
        canvas = colorBuffer(2);
        entry.canvas = canvas;
        textures.Add(entry);
        state->SetTextures(textures);
        state->CreateSamplers();
    }
    {
        RenderStateBlock& render = *state;
        render.m_render_flags |= 4;
        render.m_blend = 0x6250625;
    }

    if (render_state.unk30) {
        MassiveParticlesInterface* particles = MassiveParticlesInterface::GetInstancePtr();
        MassiveParticlesInterface::DrawCallback pre_render = [](EmDrawContext* context) {
            EmShaderContext* shader = context->GetShaderContext();
            Scene::GetInstancePtr()->SetMrtGlare(context, Scene::GLARE_TARGET_VFX);
            shader->ApplyMrtGlare(1);
        };
        MassiveParticlesInterface::DrawCallback post_render = [](EmDrawContext* context) {
            EmShaderContext* shader = context->GetShaderContext();
            Scene::GetInstancePtr()->SetMrtGlare(context, Scene::GLARE_TARGET_NONE);
            shader->ApplyMrtGlare(0);
        };
        particles->MakeMassiveParticleRenderPassTaskState(0xffffff, 0x4390000, (SubScenePriority)1,
                                                          (SubScenePriority)0x2e, pre_render, post_render);
    }

    if (!render_state.unk38) {
        state = GetNextTaskState();
        state->m_task.Set(taskProcVfxTranslucentDraw, "renderVfxTranslucentDraw", 0x1530000, 47, 0);
        {
            TargetDesc target;
            unsigned int color = colorBuffer(6);
            target.color = color;
            unsigned int unk10 = colorBuffer(1);
            target.unk10 = unk10;
            unsigned int depth = depthBuffer(5);
            target.depth = depth;
            state->SetTarget(target);
        }
        {
            TextureDesc textures;
            {
                TextureDesc::Entry entry;
                entry.unk04 = 10;
                unsigned int canvas = colorBuffer(5);
                entry.canvas = canvas;
                entry.filter_mag = TextureFilter_Point;
                entry.filter_min = TextureFilter_Point;
                entry.address_u = TextureAddress_Wrap;
                entry.address_v = TextureAddress_Wrap;
                entry.filter_mip = TextureFilter_Point;
                textures.Add(entry);
            }
            state->SetTextures(textures);
            state->CreateSamplers();
        }
        {
            RenderStateBlock& render = *state;
            {
                RasterDesc raster;
                raster.unk00 = 1;
                raster.unk04 = 1;
                render.m_render_flags |= 1;
                render.m_raster = raster;
            }
            {
                WriteMaskDesc mask;
                mask.unk00 = 0xf;
                mask.unk04 = 0xf;
                render.m_render_flags |= 0x10;
                render.m_write_mask = mask;
            }
            render.m_render_flags |= 4;
            render.m_blend = 0x1220122;
        }
        {
            ClearDesc clear;
            clear.flags = 0x30;
            state->SetClear(clear);
        }

        state = GetNextTaskState();
        state->m_task.Set(taskProcVfxZAssistDraw, "renderVfxZAssistDraw", 0x1535000, 48, 0);
        {
            TargetDesc target;
            unsigned int color = colorBuffer(6);
            target.color = color;
            unsigned int unk10 = colorBuffer(1);
            target.unk10 = unk10;
            unsigned int depth = depthBuffer(5);
            target.depth = depth;
            state->SetTarget(target);
        }
        {
            RenderStateBlock& render = *state;
            {
                RasterDesc raster;
                raster.unk00 = 1;
                raster.unk04 = 1;
                render.m_render_flags |= 1;
                render.m_raster = raster;
            }
            {
                WriteMaskDesc mask;
                mask.unk00 = 0xf;
                mask.unk04 = 0xf;
                render.m_render_flags |= 0x10;
                render.m_write_mask = mask;
            }
            render.m_render_flags |= 4;
            render.m_blend = 0x1220122;
        }

        state = GetNextTaskState();
        state->m_task.Set(taskProcVfxZAssistDrawReset, "renderVfxZAssistDraw Reset", 0x1535001, 48, 15);

        state = GetNextTaskState();
        {
            TargetDesc target;
            unsigned int color = colorBuffer(0);
            target.color = color;
            target.unk10 = 0xffffffff;
            unsigned int depth = depthBuffer(5);
            target.depth = depth;
            state->SetTarget(target);
        }
        state->m_task.Set(taskProcVfxTranslucentApply, "renderVfxTranslucentApply", 0x1537500, 49, 0);
        {
            RenderStateBlock& render = *state;
            {
                RasterDesc raster;
                raster.unk00 = 0;
                raster.unk04 = 0;
                render.m_render_flags |= 1;
                render.m_raster = raster;
            }
            {
                WriteMaskDesc mask;
                mask.unk00 = 0xf;
                mask.unk04 = 0xf;
                render.m_render_flags |= 0x10;
                render.m_write_mask = mask;
            }
            render.m_render_flags |= 4;
            render.m_blend = 0x6250625;
        }
        {
            TextureDesc textures;
            {
                TextureDesc::Entry entry;
                entry.unk04 = 0;
                unsigned int canvas = colorBuffer(6);
                entry.canvas = canvas;
                entry.filter_mag = TextureFilter_Point;
                entry.filter_min = TextureFilter_Point;
                entry.address_u = TextureAddress_Clamp;
                entry.address_v = TextureAddress_Clamp;
                entry.filter_mip = TextureFilter_Point;
                textures.Add(entry);
            }
            state->SetTextures(textures);
            state->CreateSamplers();
        }
        {
            RenderStateBlock& render = *state;
            {
                DepthStencilDesc stencil;
                stencil.unk00 = 1;
                stencil.unk04 = 0x20;
                stencil.unk08 = (Eva::EmCmpType)3;
                stencil.unk0c = 0x20;
                stencil.unk10 = 0x20;
                stencil.unk14 = (Eva::EmStencilOp)1;
                stencil.unk18 = (Eva::EmStencilOp)1;
                stencil.unk1c = (Eva::EmStencilOp)1;
                render.m_render_flags |= 2;
                render.m_depth_stencil = stencil;
            }
        }
        state->m_post.mode = 1;

        state = GetNextTaskState();
        {
            TargetDesc target;
            unsigned int color = colorBuffer(6);
            target.color = color;
            target.unk10 = 0xffffffff;
            target.depth = 0xffffffff;
            state->SetTarget(target);
        }
        state->m_task.Set(taskProcVfxClear, "renderVfxClear", 0x1539999, 49, 15);
        {
            RenderStateBlock& render = *state;
            {
                WriteMaskDesc mask;
                mask.unk00 = 0xf;
                mask.unk04 = 0xf;
                render.m_render_flags |= 0x10;
                render.m_write_mask = mask;
            }
        }
        {
            ClearDesc clear;
            clear.flags = 0xf;
            state->SetClear(clear);
        }
    }

    if (render_state.divided) {
        state = GetNextTaskState();
        state->m_task.Set(taskProcDrawBackDivided, "renderDrawBackDivided", 0x6900000, 62, 0);
        {
            TargetDesc target;
            target.unk00 = 1;
            state->SetTarget(target);
        }
        {
            RenderStateBlock& render = *state;
            {
                RasterDesc raster;
                raster.unk00 = 0;
                raster.unk04 = 0;
                render.m_render_flags |= 1;
                render.m_raster = raster;
            }
            {
                WriteMaskDesc mask;
                mask.unk00 = 0xf;
                mask.unk04 = 0xf;
                render.m_render_flags |= 0x10;
                render.m_write_mask = mask;
            }
            render.m_render_flags |= 4;
            render.m_blend = 0x1220122;
        }
        state->m_post.mode = 1;
    }
}

// The states after the scene: velocity map, low resolution effects, post
// effects and the last merges.
void MakePostTaskStates(unsigned int flags) {
    GameRenderPassState render_state = GameRenderPass::GetInstancePtr()->GetInitialStateCopy();
    State* state;
    if (!render_state.unk34) {
        state = GetNextTaskState();
        state->m_task.Set(taskProcVelocityMapStencilMask, "Velocity Map Stencil Mask", 0x4420000, 51, 2);
        {
            TargetDesc target;
            unsigned int color = colorBuffer(4);
            target.color = color;
            target.unk10 = 0xffffffff;
            unsigned int depth = depthBuffer(1);
            target.depth = depth;
            state->SetTarget(target);
        }
        {
            RenderStateBlock& render = *state;
            {
                WriteMaskDesc mask;
                mask.unk00 = 0;
                mask.unk04 = 0;
                render.m_render_flags |= 0x10;
                render.m_write_mask = mask;
            }
            {
                RasterDesc raster;
                raster.unk00 = 1;
                raster.unk04 = 0;
                render.m_render_flags |= 1;
                render.m_raster = raster;
            }
            {
                DepthStencilDesc stencil;
                stencil.unk00 = 1;
                stencil.unk04 = 0x40;
                stencil.unk08 = (Eva::EmCmpType)3;
                stencil.unk0c = 0x40;
                stencil.unk10 = 0x40;
                stencil.unk14 = (Eva::EmStencilOp)1;
                stencil.unk18 = (Eva::EmStencilOp)1;
                stencil.unk1c = (Eva::EmStencilOp)2;
                render.m_render_flags |= 2;
                render.m_depth_stencil = stencil;
            }
        }
        {
            TextureDesc textures;
            {
                TextureDesc::Entry entry;
                entry.unk04 = 0;
                unsigned int canvas = colorBuffer(2);
                entry.canvas = canvas;
                entry.filter_mag = TextureFilter_Point;
                entry.filter_min = TextureFilter_Point;
                entry.address_u = TextureAddress_Clamp;
                entry.address_v = TextureAddress_Clamp;
                entry.filter_mip = TextureFilter_Point;
                textures.Add(entry);
            }
            state->SetTextures(textures);
            state->CreateSamplers();
        }
        state->m_post.mode = 1;

        state = GetNextTaskState();
        state->m_task.Set(taskProcVelocityMapMask, "Velocity Map Mask", 0x4420000, 51, 3);
        {
            TargetDesc target;
            unsigned int color = colorBuffer(4);
            target.color = color;
            target.unk10 = 0xffffffff;
            unsigned int depth = depthBuffer(1);
            target.depth = depth;
            state->SetTarget(target);
        }
        {
            RenderStateBlock& render = *state;
            {
                WriteMaskDesc mask;
                mask.unk00 = 8;
                mask.unk04 = 0;
                render.m_render_flags |= 0x10;
                render.m_write_mask = mask;
            }
            render.m_render_flags |= 4;
            render.m_blend = 0x1220122;
            {
                RasterDesc raster;
                raster.unk00 = 1;
                raster.unk04 = 0;
                render.m_render_flags |= 1;
                render.m_raster = raster;
            }
            {
                DepthStencilDesc stencil;
                stencil.unk00 = 1;
                stencil.unk04 = 0x40;
                stencil.unk08 = (Eva::EmCmpType)3;
                stencil.unk0c = 0x40;
                stencil.unk10 = 0x40;
                stencil.unk14 = (Eva::EmStencilOp)1;
                stencil.unk18 = (Eva::EmStencilOp)1;
                stencil.unk1c = (Eva::EmStencilOp)1;
                render.m_render_flags |= 2;
                render.m_depth_stencil = stencil;
            }
        }
        {
            TextureDesc textures;
            {
                TextureDesc::Entry entry;
                entry.unk04 = 0;
                unsigned int canvas = depthBuffer(0);
                entry.canvas = canvas;
                entry.filter_mag = TextureFilter_Point;
                entry.filter_min = TextureFilter_Point;
                entry.address_u = TextureAddress_Clamp;
                entry.address_v = TextureAddress_Clamp;
                entry.filter_mip = TextureFilter_Point;
                textures.Add(entry);
            }
            state->SetTextures(textures);
            state->CreateSamplers();
        }
        state->m_post.mode = 1;
    }

    state = GetNextTaskState();
    state->m_task.Set(taskProcChangeRenderTarget, "Change RT", 0x4420001, 51, 4);
    {
        TargetDesc target;
        unsigned int color = colorBuffer(0);
        target.color = color;
        unsigned int unk10 = colorBuffer(1);
        target.unk10 = unk10;
        unsigned int depth = depthBuffer(0);
        target.depth = depth;
        state->SetTarget(target);
    }

    if (render_state.unk08) {
        if (SceneSSPLManager* sspl = SceneSSPLManager::GetInstancePtr()) {
            SSPLRenderPassDesc desc;
            desc.update_arg = 0x4480000;
            desc.render_arg = 0x4480001;
            desc.priority = 0x34;
            unsigned int blend_color = colorBuffer(0);
            desc.blend_color = blend_color;
            unsigned int blend_depth = depthBuffer(0);
            desc.blend_depth = blend_depth;
            unsigned int depth_texture = colorBuffer(5);
            desc.depth_texture = depth_texture;
            unsigned int low_rez_color = colorBuffer(0xdd);
            desc.low_rez_color = low_rez_color;
            desc.low_rez_texture = low_rez_color;
            unsigned int low_rez_depth = depthBuffer(3);
            desc.low_rez_depth = low_rez_depth;
            desc.extension = render_state.unk0c;
            sspl->MakeSSPLRenderPassTaskState(desc);
        }
    }

    if (flags & 0x100) {
        state = GetNextTaskState();
        state->m_post.mode = 2;
        state->m_task.Set(taskProcCopyPfxDepth, "Copy Pfx Depth LowRez", 0x4500000, 53, 0);
        {
            TargetDesc target;
            unsigned int color = colorBuffer(0xdf);
            target.color = color;
            target.unk10 = 0xffffffff;
            target.depth = 0;
            state->SetTarget(target);
        }
        {
            RenderStateBlock& render = *state;
            {
                RasterDesc raster;
                raster.unk00 = 0;
                raster.unk04 = 0;
                render.m_render_flags |= 1;
                render.m_raster = raster;
            }
        }
        {
            TextureDesc textures;
            {
                TextureDesc::Entry entry;
                entry.unk04 = 0;
                unsigned int canvas = colorBuffer(5);
                entry.canvas = canvas;
                textures.Add(entry);
            }
            state->SetTextures(textures);
            state->CreateSamplers();
        }

        state = GetNextTaskState();
        state->m_post.mode = 2;
        state->m_task.Set(taskProcDepthToDepth, "Depth To Depth", 0x4500000, 53, 0);
        {
            TargetDesc target;
            unsigned int color = colorBuffer(0xdd);
            target.color = color;
            unsigned int unk10 = colorBuffer(0xde);
            target.unk10 = unk10;
            unsigned int depth = depthBuffer(3);
            target.depth = depth;
            state->SetTarget(target);
        }
        {
            TextureDesc textures;
            {
                TextureDesc::Entry entry;
                entry.unk04 = 0;
                unsigned int canvas = depthBuffer(0);
                entry.canvas = canvas;
                textures.Add(entry);
            }
            state->SetTextures(textures);
            state->CreateSamplers();
        }
    }

    if (flags & 1) {
        state = GetNextTaskState();
        state->m_task.Set(taskProcLowRez, "Low Rez", 0x4500000, 53, 0);
        {
            TargetDesc target;
            unsigned int color = colorBuffer(0xdd);
            target.color = color;
            unsigned int unk10 = colorBuffer(0xde);
            target.unk10 = unk10;
            unsigned int depth = depthBuffer(3);
            target.depth = depth;
            state->SetTarget(target);
        }
        {
            TextureDesc textures;
            {
                TextureDesc::Entry entry;
                entry.unk04 = 10;
                unsigned int canvas = colorBuffer(0xdf);
                entry.canvas = canvas;
                entry.filter_mag = TextureFilter_Point;
                entry.filter_min = TextureFilter_Point;
                entry.address_u = TextureAddress_Wrap;
                entry.address_v = TextureAddress_Wrap;
                entry.filter_mip = TextureFilter_Point;
                textures.Add(entry);
            }
            state->SetTextures(textures);
            state->CreateSamplers();
        }
        {
            RenderStateBlock& render = *state;
            render.m_render_flags |= 0x40;
        }
    }

    if (flags & 0x100) {
        state = GetNextTaskState();
        state->m_post.mode = 3;
        state->m_task.Set(taskProcCopyPfxDepth, "Copy Pfx Depth Smoke", 0x4500000, 54, 0);
        {
            TargetDesc target;
            unsigned int color = colorBuffer(0xe5);
            target.color = color;
            target.unk10 = 0xffffffff;
            target.depth = 0;
            state->SetTarget(target);
        }
        {
            RenderStateBlock& render = *state;
            {
                RasterDesc raster;
                raster.unk00 = 0;
                raster.unk04 = 0;
                render.m_render_flags |= 1;
                render.m_raster = raster;
            }
        }
        {
            TextureDesc textures;
            {
                TextureDesc::Entry entry;
                entry.unk04 = 0;
                unsigned int canvas = colorBuffer(0xdf);
                entry.canvas = canvas;
                textures.Add(entry);
            }
            state->SetTextures(textures);
            state->CreateSamplers();
        }
    }

    if (flags & 1) {
        state = GetNextTaskState();
        state->m_post.mode = 3;
        state->m_task.Set(taskProcDepthToDepth, "Detph To Depth", 0x4500000, 54, 0);
        {
            TargetDesc target;
            unsigned int color = colorBuffer(0xe2);
            target.color = color;
            unsigned int unk10 = colorBuffer(0xe3);
            target.unk10 = unk10;
            unsigned int depth = depthBuffer(2);
            target.depth = depth;
            state->SetTarget(target);
        }
        {
            TextureDesc textures;
            {
                TextureDesc::Entry entry;
                entry.unk04 = 0;
                unsigned int canvas = depthBuffer(0);
                entry.canvas = canvas;
                textures.Add(entry);
            }
            state->SetTextures(textures);
            state->CreateSamplers();
        }

        state = GetNextTaskState();
        state->m_task.Set(taskProcLowRez, "Low Rez Smoke", 0x4500000, 54, 0);
        {
            TargetDesc target;
            unsigned int color = colorBuffer(0xe2);
            target.color = color;
            unsigned int unk10 = colorBuffer(0xe3);
            target.unk10 = unk10;
            unsigned int depth = depthBuffer(2);
            target.depth = depth;
            state->SetTarget(target);
        }
        {
            TextureDesc textures;
            {
                TextureDesc::Entry entry;
                entry.unk04 = 10;
                unsigned int canvas = colorBuffer(0xe5);
                entry.canvas = canvas;
                entry.filter_mag = TextureFilter_Point;
                entry.filter_min = TextureFilter_Point;
                entry.address_u = TextureAddress_Wrap;
                entry.address_v = TextureAddress_Wrap;
                entry.filter_mip = TextureFilter_Point;
                textures.Add(entry);
            }
            state->SetTextures(textures);
            state->CreateSamplers();
        }

        state = GetNextTaskState();
        state->m_task.func = taskProcLowRezVfxEdge;
        state->m_task.name = "Low Rez Vfx Edge";
        state->m_task.arg = 0x4500000;
        state->m_task.priority = 55;
        state->m_task.unk18 = 0;
        state->m_render_flags |= 4;
        state->m_blend = 0x2220222;
        {
            TextureDesc textures;
            TextureDesc::Entry entry;
            entry.unk04 = 0;
            unsigned int canvas = colorBuffer(7);
            entry.canvas = canvas;
            entry.filter_mag = TextureFilter_Point;
            entry.filter_min = TextureFilter_Point;
            entry.address_u = TextureAddress_Clamp;
            entry.address_v = TextureAddress_Clamp;
            entry.filter_mip = TextureFilter_Point;
            textures.Add(entry);
            entry.unk04 = 1;
            canvas = colorBuffer(0xab);
            entry.canvas = canvas;
            textures.Add(entry);
            state->SetTextures(textures);
            state->CreateSamplers();
        }
        state->m_post.mode = 1;
        {
            RenderStateBlock& render = *state;
            render.m_render_flags |= 0x40;
        }

        state = GetNextTaskState();
        state->m_task.Set(taskProcLowRezBlur, "LowRezBlur", 0x5100000, 56, 0);
        {
            TargetDesc target;
            unsigned int color = colorBuffer(0xe4);
            target.color = color;
            target.depth = 0;
            state->SetTarget(target);
        }
        {
            TextureDesc textures;
            {
                TextureDesc::Entry entry;
                entry.unk04 = 0;
                unsigned int canvas = colorBuffer(0xe2);
                entry.canvas = canvas;
                textures.Add(entry);
            }
            state->SetTextures(textures);
            state->CreateSamplers();
        }
        state->m_low_rez_blur.post.mode = 3;
        state->m_low_rez_blur.offset_u = 0.5f;
        state->m_low_rez_blur.offset_v = 0.5f;

        state = GetNextTaskState();
        state->m_task.Set(taskProcLowRezComposite, "LowRezComposite", 0x5100000, 56, 1);
        {
            TargetDesc target;
            unsigned int color = colorBuffer(0);
            target.color = color;
            unsigned int unk10 = colorBuffer(1);
            target.unk10 = unk10;
            target.depth = 0;
            state->SetTarget(target);
        }
        {
            TextureDesc textures;
            TextureDesc::Entry entry;
            entry.unk04 = 0;
            unsigned int canvas = colorBuffer(0xdd);
            entry.canvas = canvas;
            textures.Add(entry);
            entry.unk04 = 1;
            canvas = colorBuffer(0xe4);
            entry.canvas = canvas;
            textures.Add(entry);
            entry.unk04 = 2;
            canvas = colorBuffer(0xde);
            entry.canvas = canvas;
            textures.Add(entry);
            entry.unk04 = 3;
            canvas = colorBuffer(0xe3);
            entry.canvas = canvas;
            textures.Add(entry);
            state->SetTextures(textures);
            state->CreateSamplers();
        }
        {
            RenderStateBlock& render = *state;
            {
                WriteMaskDesc mask;
                mask.unk04 = 0xf;
                mask.unk00 = 7;
                render.m_render_flags |= 0x10;
                render.m_write_mask = mask;
            }
            render.m_render_flags |= 4;
            render.m_blend = 0x5220522;
        }
        state->m_post.mode = 1;
    }

    state = GetNextTaskState();
    state->m_task.Set(taskProcMergeBgSub, "Merge BG Sub", 0x5100001, 56, 2);
    {
        TargetDesc target;
        unsigned int color = colorBuffer(5);
        target.color = color;
        unsigned int depth = depthBuffer(0);
        target.depth = depth;
        state->SetTarget(target);
    }
    {
        RenderStateBlock& render = *state;
        {
            RasterDesc raster;
            raster.unk00 = 1;
            raster.unk04 = 0;
            render.m_render_flags |= 1;
            render.m_raster = raster;
        }
        {
            DepthStencilDesc stencil;
            stencil.unk00 = 1;
            stencil.unk04 = 0;
            stencil.unk08 = (Eva::EmCmpType)3;
            stencil.unk0c = 0xc0;
            stencil.unk10 = 0;
            stencil.unk14 = (Eva::EmStencilOp)1;
            stencil.unk18 = (Eva::EmStencilOp)1;
            stencil.unk1c = (Eva::EmStencilOp)1;
            render.m_render_flags |= 2;
            render.m_depth_stencil = stencil;
        }
        render.m_render_flags |= 4;
        render.m_blend = 0x1220122;
        {
            WriteMaskDesc mask;
            mask.unk00 = 0xf;
            mask.unk04 = 0;
            render.m_render_flags |= 0x10;
            render.m_write_mask = mask;
        }
    }
    {
        TextureDesc textures;
        {
            TextureDesc::Entry entry;
            entry.unk04 = 0;
            unsigned int canvas = colorBuffer(10);
            entry.canvas = canvas;
            entry.filter_mag = TextureFilter_Linear;
            entry.filter_min = TextureFilter_Linear;
            entry.address_u = TextureAddress_Clamp;
            entry.address_v = TextureAddress_Clamp;
            textures.Add(entry);
        }
        state->SetTextures(textures);
        state->CreateSamplers();
    }
    state->m_post.mode = 1;

    state = GetNextTaskState();
    state->m_task.Set(taskProcChangeRenderTarget, "Merge BG Sub Clear", 0x5100002, 56, 3);
    {
        TargetDesc target;
        unsigned int color = colorBuffer(10);
        target.color = color;
        target.unk10 = 0xffffffff;
        target.depth = 0;
        state->SetTarget(target);
    }
    {
        ClearDesc clear;
        clear.color = 0;
        clear.flags = 0xf;
        state->SetClear(clear);
    }

    state = GetNextTaskState();
    state->m_task.Set(taskProcMergeCharaSubBufferFinal, "MergeCharaSubBuffer Final", 0x5100003, 56, 4);
    {
        TargetDesc target;
        unsigned int color = colorBuffer(0);
        target.color = color;
        unsigned int unk10 = colorBuffer(1);
        target.unk10 = unk10;
        target.depth = 0;
        state->SetTarget(target);
    }
    {
        RenderStateBlock& render = *state;
        {
            RasterDesc raster;
            raster.unk00 = 0;
            raster.unk04 = 1;
            render.m_render_flags |= 1;
            render.m_raster = raster;
        }
        {
            WriteMaskDesc mask;
            mask.unk00 = 0xf;
            mask.unk04 = 0xf;
            render.m_render_flags |= 0x10;
            render.m_write_mask = mask;
        }
        render.m_render_flags |= 4;
        render.m_blend = 0x6250625;
    }
    {
        TextureDesc textures;
        TextureDesc::Entry entry;
        entry.unk04 = 0;
        unsigned int canvas = colorBuffer(8);
        entry.canvas = canvas;
        entry.filter_mag = TextureFilter_Linear;
        entry.filter_min = TextureFilter_Linear;
        entry.address_u = TextureAddress_Clamp;
        entry.address_v = TextureAddress_Clamp;
        textures.Add(entry);
        entry.unk04 = 1;
        canvas = colorBuffer(9);
        entry.canvas = canvas;
        textures.Add(entry);
        state->SetTextures(textures);
        state->CreateSamplers();
    }
    state->m_post.mode = 1;

    if (render_state.unk48) {
        state = GetNextTaskState();
        state->m_task.Set(taskProcPreDistortion, "PreDistortion", 0x54ffffe, 57, 0);
        {
            TargetDesc target;
            unsigned int color = colorBuffer(2);
            target.color = color;
            state->SetTarget(target);
        }
        {
            TextureDesc textures;
            {
                TextureDesc::Entry entry;
                entry.unk04 = 0;
                unsigned int canvas = colorBuffer(0);
                entry.canvas = canvas;
                textures.Add(entry);
            }
            state->SetTextures(textures);
            state->CreateSamplers();
        }
        state->m_post.mode = 1;

        state = GetNextTaskState();
        state->m_task.Set(taskProcPreRenderPhotoMode, "Distortion", 0x54fffff, 57, 0);
        {
            TargetDesc target;
            unsigned int color = colorBuffer(0);
            target.color = color;
            unsigned int depth = depthBuffer(0);
            target.depth = depth;
            state->SetTarget(target);
        }
        {
            RenderStateBlock& render = *state;
            {
                RasterDesc raster;
                raster.unk00 = 1;
                raster.unk04 = 0;
                render.m_render_flags |= 1;
                render.m_raster = raster;
            }
        }
        {
            TextureDesc textures;
            {
                TextureDesc::Entry entry;
                entry.unk04 = 0;
                unsigned int canvas = colorBuffer(2);
                entry.canvas = canvas;
                textures.Add(entry);
            }
            state->SetTextures(textures);
            state->CreateSamplers();
        }
        state->m_post.mode = 1;
    }

    if (render_state.unk00) {
        PostFxInterface* post_fx = PostFxInterface::GetInstancePtr();
        post_fx->SetAdditionalOutputColorBuffer(render_state.unk4c ? colorBuffer(10) : 0xffffffff);
        post_fx->MakePostFxRenderPassTaskState(0xffffff, 0x5500001, (SubScenePriority)1,
                                               (SubScenePriority)(render_state.unk48 ? 0x3a : 0x39),
                                               (SubScenePriority)(render_state.unk48 ? 0x3b : 0x3a),
                                               GameRenderPass::OnPreDistortionUserFunc);
    } else {
        if (!render_state.unk20) {
            state = GetNextTaskState();
            state->m_task.Set(taskProcPreFXAA, "PreFXAA", 0x5500000, 57, 0);
            {
                TargetDesc target;
                target.color = 0xffffffff;
                target.unk10 = 0xffffffff;
                target.depth = 0;
                state->SetTarget(target);
            }
            {
                RenderStateBlock& render = *state;
                {
                    RasterDesc raster;
                    raster.unk00 = 0;
                    raster.unk04 = 0;
                    render.m_render_flags |= 1;
                    render.m_raster = raster;
                }
                {
                    WriteMaskDesc mask;
                    mask.unk04 = 0xf;
                    mask.unk00 = 0xf;
                    render.m_render_flags |= 0x10;
                    render.m_write_mask = mask;
                }
                render.m_render_flags |= 4;
                render.m_blend = 0x1220122;
            }
            {
                TextureDesc textures;
                {
                    TextureDesc::Entry entry;
                    entry.unk04 = 0;
                    unsigned int canvas = colorBuffer(0);
                    entry.canvas = canvas;
                    textures.Add(entry);
                }
                state->SetTextures(textures);
                state->CreateSamplers();
            }
            state->m_post.mode = 1;

            state = GetNextTaskState();
            state->m_task.func = taskProcFXAA;
            state->m_task.name = "FXAA";
            state->m_task.arg = 0x5500000;
            state->m_task.priority = 57;
            state->m_task.unk18 = 2;
            {
                RasterDesc raster;
                raster.unk00 = 0;
                raster.unk04 = 0;
                state->m_render_flags |= 1;
                state->m_raster = raster;
            }
            state->m_render_flags |= 4;
            state->m_blend = 0x1220122;
            state->m_post.mode = 1;
        }
        if ((flags & 1) && render_state.unk20) {
            state = GetNextTaskState();
            ColorFilterParam filter;
            filter = g_color_filter;
            filter.enable = 0;
            g_color_filter = filter;
            state->m_task.Set(taskProcColorFilter, "ColorFilter", 0x5500000, 57, 3);
            state->m_post.mode = 1;
        }
    }

    state = GetNextTaskState();
    state->m_task.func = taskProcApplyHUDCharaEdge;
    state->m_task.name = "Apply HUDCharaEdge";
    state->m_task.arg = 0x6000000;
    state->m_task.priority = 60;
    state->m_task.unk18 = 2;
    {
        RasterDesc raster;
        raster.unk00 = 0;
        raster.unk04 = 0;
        state->m_render_flags |= 1;
        state->m_raster = raster;
    }
    state->m_render_flags |= 4;
    state->m_blend = 0x6250625;
    {
        TextureDesc textures;
        {
            TextureDesc::Entry entry;
            entry.unk04 = 0;
            unsigned int canvas = colorBuffer(6);
            entry.canvas = canvas;
            entry.filter_mag = TextureFilter_Linear;
            entry.filter_min = TextureFilter_Linear;
            entry.address_u = TextureAddress_Clamp;
            entry.address_v = TextureAddress_Clamp;
            textures.Add(entry);
        }
        state->SetTextures(textures);
        state->CreateSamplers();
    }
    state->m_post.mode = 1;
}

}  // namespace RenderPass
}  // namespace XG
