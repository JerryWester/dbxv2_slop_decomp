#include "Game/Menu/LoadVs.h"
#include "Game/Common/GameRenderPass.h"
#include "Eva/EmCanvas.h"
#include "Eva/EmTexture.h"
#include "Eva/EmDrawContext.h"
#include "Game/Menu/OggyBaseSe.h"
#include "Game/Menu/CmnBg.h"
#include "Game/Common/Chara.h"
#include "Game/Common/OggyBaseJob.h"
#include "Afx/IFramework.h"
#include "DynToon/DynToonRendererInterface.h"
#include "Game/Common/CommonSceneShadow.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/LightingInterface.h"
#include "Game/Common/Scene.h"
#include "PostFx/PostFxInterface.h"
#include <vector>

// The original client imports this explicit render-pass specialization's data.
namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::GameRenderPass>;
extern template class RENDERPASS_API Singleton<Game::Common::Scene>;
extern template class RENDERPASS_API Singleton<Game::Common::LightingInterface>;
extern template class RENDERPASS_API Singleton<DynToon::DynToonRendererInterface>;
extern template class RENDERPASS_API Singleton<PostFx::PostFxInterface>;
}

namespace {
// Same external texture service contract FesReceptionState uses: slot 17
// looks up an entry by id, whose slot 0 releases it.
struct TextureServiceResult {
    struct Interface { void (*release)(TextureServiceResult* self, int value); };
    const Interface* table;
};
struct TextureServicePrefix {
    struct Interface {
        void* unknown_slots[17];
        TextureServiceResult* (*lookup)(TextureServicePrefix* self, int id);
    };
    const Interface* table;
};
}  // namespace

namespace XG {
namespace Game {
namespace Menu {

void* sub_140790710();

// GUESS: names. Same global menu service RoomControl calls (dat_1415681d0).
struct LoadVsMenuMain {
    void Func668700();  // sub_140668700
    CmnBg* GetCmnBg();  // sub_140668c60
};
extern LoadVsMenuMain* g_1415681d0;

// GUESS: names. Global pointer table (dat_141587a58); entry 30 gates the
// sub_140348520(30, 0) call.
extern std::vector<void*> g_141587a58;
void sub_140348520(int index, int value);

extern LoadVsSystem* g_1415681c0;  // dat_1415681c0

struct LoadJobManager;
Job::QueuePrefix* sub_1402c8c40(LoadJobManager* manager, int section);
extern LoadJobManager* g_141568168;

LoadVs::~LoadVs() {
    m_sampler.Finalize();
    Battle::ReleaseCharacterFiles(&m_chara_files);
    ReleaseParts();

    if (m_buf210 != nullptr) {
        XG::HeapFree(m_buf210);
        m_buf210 = nullptr;
    }
    if (m_buf218 != nullptr) {
        XG::HeapFree(m_buf218);
        m_buf218 = nullptr;
    }

    g_1415681d0->Func668700();

    if (static_cast<int>(g_141587a58.size()) > 30 && g_141587a58[30] != nullptr && m_flag10b0 != 0) {
        sub_140348520(30, 0);
    }

    if (m_child10a8 != nullptr) {
        delete m_child10a8;
        m_child10a8 = nullptr;
    }
    if (m_child10a0 != nullptr) {
        delete m_child10a0;
        m_child10a0 = nullptr;
    }

    Common::GameRenderPass::GetInstancePtr()->FinalizeMenuLoadVS();

    auto* service = static_cast<TextureServicePrefix*>(sub_140790710());
    auto* result = service->table->lookup(service, 4);
    result->table->release(result, 0);

    if (Eva::EmCanvasPortfolio* portfolio = Eva::EmCanvasPortfolio::GetInstance()) {
        for (int i = 0; i < 6; ++i) {
            if (m_canvas_ids[i] != 0xffffffffu) {
                if (Eva::EmCanvas* canvas = portfolio->GetCanvas(m_canvas_ids[i])) {
                    canvas->SetNoResize(0);
                }
            }
        }
    }

    for (int i = 0; i < sizeof(m_textures) / sizeof(m_textures[0]); ++i) {
        if (m_textures[i] != nullptr) {
            m_textures[i]->Uninstantiate();
        }
    }
}

void LoadVs::StartJobs() {
    m_jobs[0] = RegisterJob(sub_1402c8c40(g_141568168, 2), this, &LoadVs::PrepareJob, nullptr);
    m_jobs[1] = RegisterJob(sub_1402c8c40(g_141568168, 14), this, &LoadVs::EmptyJob, nullptr);
    m_jobs[2] = RegisterJob(sub_1402c8c40(g_141568168, 18), this, &LoadVs::LightingJob, nullptr);
    m_jobs[3] = RegisterJob(sub_1402c8c40(g_141568168, 21), this, &LoadVs::SceneJob, nullptr);
    for (int i = 0; i < kPlayerCount; ++i) {
        if (m_players[i] == nullptr) {
            continue;
        }
        m_draw_players[i] = i;
        m_update_players[i].player = i;
        m_update_players[i].unknown04 = 0;
        Job::Functor<LoadVs>::Callback update_callback = &LoadVs::PlayerUpdateJob;
        Job::QueuePrefix* update_queue = sub_1402c8c40(g_141568168, 20);
        void* update_job = update_queue->Submit(XG_NEW Job::Functor<LoadVs>(this, update_callback), &m_update_players[i]);
        if (update_job != nullptr) {
            m_list08.push_back(update_job);
        }
        m_update_jobs[i] = static_cast<Job::HandlePrefix*>(update_job);
        Job::Functor<LoadVs>::Callback draw_callback = &LoadVs::PlayerDrawJob;
        Job::QueuePrefix* draw_queue = sub_1402c8c40(g_141568168, 23);
        void* draw_job = draw_queue->Submit(XG_NEW Job::Functor<LoadVs>(this, draw_callback), &m_draw_players[i]);
        if (draw_job != nullptr) {
            m_list08.push_back(draw_job);
        }
        m_draw_jobs[i] = static_cast<Job::HandlePrefix*>(draw_job);
    }
    m_jobs[4] = RegisterJob(sub_1402c8c40(g_141568168, 24), this, &LoadVs::FinishJob, nullptr);
}

void LoadVs::ReleaseParts() {
    for (int i = 0; i < kPlayerCount; ++i) {
        if (m_players[i] != nullptr) {
            delete m_players[i];
            m_players[i] = nullptr;
        }
        Job::HandlePrefix* job = m_update_jobs[i];
        if (job != nullptr) {
            job->Detach();
            m_list08.remove(job);
            m_update_jobs[i] = nullptr;
        }
        job = m_draw_jobs[i];
        if (job != nullptr) {
            job->Detach();
            m_list08.remove(job);
            m_draw_jobs[i] = nullptr;
        }
    }
    for (int i = 0; i < kJobCount; ++i) {
        Job::HandlePrefix* job = m_jobs[i];
        if (job != nullptr) {
            job->Detach();
            m_list08.remove(job);
            m_jobs[i] = nullptr;
        }
    }
}

void LoadVs::DrawPlayers(Eva::EmDrawContext* context) {
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    const unsigned int canvas = Common::GameRenderPass::GetInstancePtr()->GetMenuLoadVSConfig().c14;
    device->PushPriority();
    device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
    device->SetPrioritySubScene(27);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
    device->ApplyPriority();
    device->ResetRenderTarget();
    device->ApplyRenderTarget();
    CmnBg* background = g_1415681d0->GetCmnBg();
    if (background != nullptr) {
        Eva::EmViewportRange saved;
        saved.x = 0;
        saved.y = 0;
        saved.width = 0;
        saved.height = 0;
        saved.min_z = 0.0f;
        saved.max_z = 0.0f;
        device->GetViewport(saved);
        const Afx::ScreenInfo* screen = Afx::IFramework::GetInstance()->DoGetScreenInfo(0);
        Eva::EmViewportRange viewport;
        viewport.x = 0;
        viewport.y = 0;
        viewport.width = 0;
        viewport.height = 0;
        viewport.min_z = 0.0f;
        viewport.max_z = 0.0f;
        RenderPass::MakeDefaultViewport(viewport, screen->viewport_x, screen->viewport_y, screen->viewport_width,
                                        screen->viewport_height);
        device->SetViewport(viewport);
        background->Draw(context, nullptr);
        device->SetViewport(saved);
    }
    OggyBase::vf11(context);
    if (m_statef00 >= 7) {
        for (int i = 0; i < kPlayerCount; ++i) {
            if (m_canvas_ids[i] == 0xffffffffu && m_players[i] != nullptr) {
                m_canvas_ids[i] = canvas;
            }
        }
    }
    device->PopPriority();
}

void LoadVs::vf17(const OggyEventPrefix* event) {
    if (event->value_count >= 1 && event->value_type == 4 && static_cast<int>(event->first_number) == 0) {
        g_1415681c0->m_flags24 |= 0x800;
        for (int i = 0; i < 6; ++i) {
            if (m_players[i] != nullptr) m_players[i]->vf34(nullptr);
        }
        if (static_cast<int>(g_141587a58.size()) > 30 && g_141587a58[30] != nullptr && m_flag10b0 != 0) {
            sub_140348520(30, 0);
            m_flag10b0 = 0;
        }
        m_statef00 = 10;
    }
}

void LoadVs::vf20(Eva::EmDrawContext* context) {
    DrawPlayers(context);
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
    device->SetPrioritySubScene(43);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(13));
    device->ApplyPriority();
    if (m_child10a0 != nullptr) {
        device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(13));
        m_child10a0->vf11(context);
    }
    device->PopPriority();
}

void LoadVs::vf21() {
    Load::vf21();
    if (m_child10a0 != nullptr) m_child10a0->vf21();
}

int LoadVs::vf22() {
    if (Load::vf22()) {
        if (m_child10a0 == nullptr || m_child10a0->vf22()) return 1;
    }
    return 0;
}

// GUESS: names. Same camera and shadow services LoadQuest's jobs use.
struct LoadVsCameraManager {
    Eva::EmCamera* GetMainCamera();  // sub_1400b9180
};
struct LoadVsShadowManager {
    void SetParam(const Common::ShadowParam& param);  // sub_1402d4fa0
    void Update();                                    // sub_1402d5190
};
// GUESS: name. dat_1415681c0 pause query.
int sub_140156310(LoadVsSystem* system);
extern LoadVsCameraManager* g_14157f168;
extern LoadVsShadowManager* g_141568248;

// GUESS: names. Sub scene and pass of each draw layer (dat_1410bc108).
struct LoadVsLayerPriority {
    unsigned int sub_scene;
    unsigned int pass;
};
extern const LoadVsLayerPriority g_load_vs_layers[3];          // dat_1410bc108
extern const LoadVsLayerPriority g_load_vs_overlay_layers[3];  // dat_1410bc120

// GUESS: names. Draw priorities of the player passes (dat_1410bc0f0 and
// dat_1410bc140).
extern const LoadVsLayerPriority g_load_vs_player_layers[3];
extern const LoadVsLayerPriority g_load_vs_player_overlay_layers[6];

// GUESS: names. Save state and versus options views.
void* sub_140828ce0(void* saves);
int sub_140850620(void* state, int player);
struct LoadVsOptions {
    unsigned char m_pad00[0x40];
    int m_enabled40;
};
extern void* g_141568310;
extern LoadVsOptions* g_14157f2b8;

void LoadVs::PlayerDrawJob(Job::HandlePrefix* job) {
    int player = *static_cast<int*>(job->GetTarget());
    LoadVsOptions* options = g_14157f2b8;
    void* state = sub_140828ce0(g_141568310);
    if (options->m_enabled40 != 0 && state != nullptr && sub_140850620(state, player) == 3) return;
    Eva::EmDrawContext* context = Eva::EmDraw::GetInstance()->GetContext(job->GetContextId());
    if (context == nullptr) return;
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    Common::DfdAaParam saved;
    scene->GetDfdAutoAdjustment(saved);
    Common::DfdAaParam override_param;
    override_param.enable = 1;
    override_param.v0 = 0.0f;
    override_param.v1 = 20.0f;
    override_param.v2 = 0.07f;
    override_param.v3 = -0.1f;
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    Eva::EmShaderContext* shader = context->GetShaderContext();
    Eva::EmMatrix world;
    Eva::EmMatrix view;
    Eva::EmMatrix projection;
    shader->GetWorldMatrix(world);
    shader->GetViewMatrix(view);
    shader->GetProjectionMatrix(projection);

    device->PushPriority();
    LoadVsLayerPriority priority;
    if (m_modef04 == 2) {
        priority = g_load_vs_player_layers[m_player_flags[player] != 0 ? 1 : 0];
    } else {
        priority = g_load_vs_player_layers[player / 2];
    }
    device->SetPrioritySubScene(priority.sub_scene);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(priority.pass));
    device->SetPriorityUser(player % 3 + 1);
    device->ApplyPriority();
    scene->OverrideDfdAutoAdjustment(context, override_param);
    DrawPlayerModel(context, player);
    scene->OverrideDfdAutoAdjustment(context, saved);
    device->PopPriority();

    device->PushPriority();
    if (m_modef04 == 2) {
        priority = g_load_vs_player_overlay_layers[m_player_flags[player] != 0 ? 2 : 0];
    } else {
        priority = g_load_vs_player_overlay_layers[player];
    }
    device->SetPrioritySubScene(priority.sub_scene);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(priority.pass));
    device->SetPriorityUser(1);
    device->ApplyPriority();
    scene->OverrideDfdAutoAdjustment(context, override_param);
    scene->ApplyEnvToonTexture(context);
    DrawPlayerOutline(context, player);
    scene->OverrideDfdAutoAdjustment(context, saved);
    device->PopPriority();

    shader->SetWorldMatrix(world);
    shader->SetViewMatrix(view);
    shader->SetProjectionMatrix(projection);
    m_drawn_players[player] = 1;
}

// GUESS: names. Clears a canvas pair (implementation external).
void sub_140566a20(Eva::EmDrawContext* context, unsigned int canvas, unsigned int depth, unsigned int flags);
extern const LoadVsLayerPriority g_load_vs_clear_layers[3];  // dat_1410bc0d8

void LoadVs::SceneJob(Job::HandlePrefix*) {
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    if (draw == nullptr) return;
    Eva::EmDrawContext* context = draw->GetContext(0);
    if (context == nullptr) return;
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    if (device == nullptr) return;
    device->PushPriority();
    device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(0));
    device->SetPrioritySubScene(16);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
    device->SetPriorityUser(0);
    device->ApplyPriority();
    if (DynToon::DynToonRendererInterface* toon = DynToon::DynToonRendererInterface::GetInstancePtr()) {
        device->PushPriority();
        device->SetPrioritySubScene(2);
        device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
        toon->ExecuteDirectDynToonRenderPassRender();
        device->PopPriority();
        device->ApplyPriority();
    }
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    scene->SetMainCamera(g_14157f168->GetMainCamera());
    scene->EnableEnvToon(0);
    device->PushPriority();
    device->SetPrioritySubScene(24);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
    device->ApplyPriority();
    scene->UpdateCamera();
    scene->PreRender();
    device->PopPriority();
    device->ApplyPriority();
    device->PushPriority();
    Common::GameRenderPass* render_pass = Common::GameRenderPass::GetInstancePtr();
    if (render_pass != nullptr && render_pass->NeedsRestart()) {
        render_pass->Restart();
    }
    device->PopPriority();
    device->ApplyPriority();
    scene->PreRenderMain();
    for (unsigned int i = 0; i < draw->GetContextNum(); ++i) {
        if (Eva::EmDrawContext* other = draw->GetContext(i)) {
            if (Eva::EmGeDeviceContext* other_device = other->GetGeDeviceContext()) {
                other_device->SetZBufferState(1, 1);
                other_device->PopPriority();
            }
        }
    }
    Eva::EmCanvasPortfolio::GetInstance();
    unsigned int count = 3;
    if (m_modef04 == 2) count = 2;
    Common::GameRenderPass::MenuLoadVSConfig config =
        Common::GameRenderPass::GetInstancePtr()->GetMenuLoadVSConfig();
    for (unsigned int i = 0; i < count; ++i) {
        device->PushPriority();
        device->SetPrioritySubScene(g_load_vs_player_layers[i].sub_scene);
        device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(g_load_vs_player_layers[i].pass));
        device->SetPriorityUser(0);
        device->ApplyPriority();
        sub_140566a20(context, config.color_b[i], config.depth, 0x808000);
        device->PopPriority();
        device->PushPriority();
        device->SetPrioritySubScene(g_load_vs_clear_layers[i].sub_scene);
        device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(g_load_vs_clear_layers[i].pass));
        device->SetPriorityUser(0);
        device->ApplyPriority();
        sub_140566a20(context, config.color_a[i], config.depth, 0);
        device->PopPriority();
    }
}

void LoadVs::FinishJob(Job::HandlePrefix*) {
    Eva::EmDrawContext* context = Eva::EmDraw::GetInstance()->GetContext(0);
    if (context == nullptr) return;
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    unsigned int count = 3;
    if (m_modef04 == 2) count = 2;
    for (unsigned int i = 0; i < count; ++i) {
        device->PushPriority();
        device->SetPrioritySubScene(g_load_vs_layers[i].sub_scene);
        device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(g_load_vs_layers[i].pass));
        device->SetPriorityUser(i + 1);
        device->ApplyPriority();
        DrawLayer(context, i);
        device->PopPriority();
        device->PushPriority();
        device->SetPrioritySubScene(g_load_vs_overlay_layers[i].sub_scene);
        device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(g_load_vs_overlay_layers[i].pass));
        device->SetPriorityUser(i);
        device->ApplyPriority();
        DrawLayerOverlay(context, i);
        device->PopPriority();
    }
    device->PushPriority();
    device->SetPrioritySubScene(20);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(15));
    device->SetPriorityUser(0);
    device->ApplyPriority();
    PostFx::PostFxInterface* postfx = PostFx::PostFxInterface::GetInstancePtr();
    Eva::EmCanvasPortfolio* portfolio = Eva::EmCanvasPortfolio::GetInstance();
    unsigned int result = postfx->GetLastPostFxResultBuffer();
    portfolio->SetRenderTarget(context, 0, result);
    portfolio->SetRenderTarget(context, 1, 0);
    portfolio->SetDepthStencil(context, 0);
    device->ApplyRenderTarget();
    device->PopPriority();
    if (Common::Scene* scene = Common::Scene::GetInstancePtr()) {
        scene->EnableEnvToon(1);
    }
}

void LoadVs::LightingJob(Job::HandlePrefix*) {
    if (m_statef00 < 10) {
        Common::LightingInterface::GetInstancePtr()->Update();
    }
}

void LoadVs::PrepareJob(Job::HandlePrefix*) {
    if (m_statef00 >= 10) return;
    if (DynToon::DynToonRendererInterface* toon = DynToon::DynToonRendererInterface::GetInstancePtr()) {
        toon->ExecuteDirectDynToonRenderPassUpdate();
    }
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    LoadVsShadowManager* shadows = g_141568248;
    const Eva::EmCamera* camera = g_14157f168->GetMainCamera();
    Common::ShadowParam param;
    scene->GetShadowParam(param);
    scene->SetMainCamera(camera);
    shadows->SetParam(param);
    shadows->Update();
    LoadVsSystem* system = g_1415681c0;
    float delta = Common::GetFrameDelta();
    if (system != nullptr && sub_140156310(system)) delta = 0.0f;
    scene->UpdateSystemTime(delta);
}


void LoadVs::DrawLayer(Eva::EmDrawContext* context, int layer) {
    float constants[4];
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    Eva::EmCanvasPortfolio* portfolio = Eva::EmCanvasPortfolio::GetInstance();
    context->GetShaderContext();
    Common::GameRenderPassTargetState target_state =
        Common::GameRenderPass::GetInstancePtr()->GetCurrentTargetStateCopy();
    GE::Blend blend = {0x6250625};
    device->SetBlendState(0, blend);
    device->SetZBufferState(0, 0);
    device->SetColorBufferMask(0xf);
    device->SetColorBufferMaskMrt(0, 1);

    Common::GameRenderPass::MenuLoadVSConfig config =
        Common::GameRenderPass::GetInstancePtr()->GetMenuLoadVSConfig();
    unsigned int target = config.color_a[layer];
    portfolio->SetRenderTarget(context, 0, target);
    portfolio->SetRenderTarget(context, 1, 0);
    portfolio->SetDepthStencil(context, 0);
    unsigned int width;
    unsigned int height;
    portfolio->GetCanvas(target)->GetPixelSizeTex(width, height);

    device->SetBlendState(0, blend);
    device->SetZBufferState(0, 0);
    device->SetColorBufferMask(0xf);
    device->SetColorBufferMaskMrt(0, 1);
    {
        Eva::EmViewportRange viewport;
        viewport.x = 0;
        viewport.y = 0;
        viewport.width = width;
        viewport.height = height;
        viewport.min_z = 0.0f;
        viewport.max_z = 1.0f;
        device->SetViewport(viewport);
    }
    device->ApplyRenderTarget();

    float screen_width;
    float screen_height;
    float quad_width;
    float quad_height;
    {
        RenderPass::PostParam post;
        post.mode = portfolio->GetCanvas(target)->GetCanvasMode();
        post.width = post.target_width = static_cast<float>(width);
        post.height = post.target_height = static_cast<float>(height);
        RenderPass::GetScreenSizeByMode(screen_width, screen_height, quad_width, quad_height, &post);
    }
    Eva::EmTechniqueContainer* techniques = Eva::EmTechniqueContainer::GetInstance();
    techniques->ApplyTechnique(context,
        RenderPass::GetTechIndex(static_cast<RenderPass::RenderTechniqueId>(0x50)));
    constants[0] = target_state.unk00;
    constants[1] = target_state.unk04;
    constants[2] = target_state.unk08;
    constants[3] = target_state.unk0c;
    device->SetPixelShaderConstantF(0x6e, constants, 1);
    constants[0] = target_state.unk00 / quad_width;
    constants[1] = target_state.unk00 / quad_height;
    constants[2] = 0.0f;
    constants[3] = 0.0f;
    device->SetPixelShaderConstantF(0x6f, constants, 1);
    portfolio->SetTexture(context, 0, config.color_b[layer + 3]);
    m_sampler.SetSampler(context, 0, 0, static_cast<GE::ShaderStage>(4));
    RenderPass::DrawRectangleBase(context, screen_width, screen_height, quad_width, quad_height, 0.0f, 0.0f);
    GE::Blend opaque = {0x1220122};
    device->SetBlendState(0, opaque);
    device->SetZBufferState(1, 1);
    device->SetColorBufferMaskMrt(0xf, 1);
}

void LoadVs::DrawLayerOverlay(Eva::EmDrawContext* context, int layer) {
    float constants[4];
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    Eva::EmCanvasPortfolio* portfolio = Eva::EmCanvasPortfolio::GetInstance();
    Eva::EmTechniqueContainer* techniques = Eva::EmTechniqueContainer::GetInstance();
    Common::GameRenderPass::MenuLoadVSConfig config =
        Common::GameRenderPass::GetInstancePtr()->GetMenuLoadVSConfig();
    unsigned int target = config.c13;
    portfolio->SetRenderTarget(context, 0, target);
    portfolio->SetRenderTarget(context, 1, 0);
    portfolio->SetDepthStencil(context, 0);
    unsigned int width;
    unsigned int height;
    portfolio->GetCanvas(target)->GetPixelSizeTex(width, height);
    device->ApplyRenderTarget();

    GE::Blend opaque = {0x1220122};
    device->SetBlendState(0, opaque);
    device->SetZBufferState(0, 0);
    device->SetColorBufferMask(0xf);
    device->SetColorBufferMaskMrt(0, 1);
    {
        Eva::EmViewportRange viewport;
        viewport.x = 0;
        viewport.y = 0;
        viewport.width = width;
        viewport.height = height;
        viewport.min_z = 0.0f;
        viewport.max_z = 1.0f;
        device->SetViewport(viewport);
    }

    float screen_width;
    float screen_height;
    float quad_width;
    float quad_height;
    {
        RenderPass::PostParam post;
        post.mode = portfolio->GetCanvas(target)->GetCanvasMode();
        post.width = post.target_width = static_cast<float>(width);
        post.height = post.target_height = static_cast<float>(height);
        RenderPass::GetScreenSizeByMode(screen_width, screen_height, quad_width, quad_height, &post);
    }
    portfolio->SetTexture(context, 0, config.color_a[layer + 3]);
    m_sampler.SetSampler(context, 0, 0, static_cast<GE::ShaderStage>(4));
    techniques->ApplyTechnique(context,
        RenderPass::GetTechIndex(static_cast<RenderPass::RenderTechniqueId>(0xb5)));
    constants[0] = 0.45f;
    constants[1] = 1.0f;
    constants[2] = 0.0f;
    constants[3] = 0.0f;
    device->SetPixelShaderConstantF(0x6e, constants, 1);

    // GUESS: names. Exact rows used by the two- and three-layer callers.
    static const float kTwoLayerRectangles[2][8] = {
        {0.0f, 0.0f, 0.0f, 1.0f, 0.5f, 0.0f, 0.5f, 1.0f},
        {0.5f, 0.0f, 0.5f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f},
    };
    static const float kThreeLayerRectangles[3][8] = {
        {0.0f, 0.0f, 0.0f, 1.0f, 0.333f, 0.0f, 0.333f, 1.0f},
        {0.333f, 0.0f, 0.333f, 1.0f, 0.666f, 0.0f, 0.666f, 1.0f},
        {0.666f, 0.0f, 0.666f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f},
    };
    const float* rect = (m_modef04 != 2 ? kThreeLayerRectangles : kTwoLayerRectangles)[layer];
    RenderPass::DrawRectangleFine(context, screen_width, screen_height,
        quad_width * rect[0], quad_height * rect[1],
        quad_width * rect[2], quad_height * rect[3],
        quad_width * rect[4], quad_height * rect[5],
        quad_width * rect[6], quad_height * rect[7],
        1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f);
    portfolio->GetCanvas(target);
    device->SetBlendState(0, opaque);
    device->SetZBufferState(1, 1);
    device->SetColorBufferMaskMrt(0xf, 1);
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
