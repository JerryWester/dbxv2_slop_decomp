// XG::Game::Common::GameRenderPass: the game's render pass.
#include "Game/Common/GameRenderPass.h"
#include "Afx/IFramework.h"
#include "Afx/Profile.h"
#include "Eva/EmCanvas.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmDrawUtil.h"
#include "Eva/EmShaderContext.h"
#include "Eva/EmTask.h"
#include "GE/Device.h"
#include "Game/Common/MatrixUtil.h"
#include "Game/Common/Scene.h"
#include "Game/Common/System/RenderSettings.h"
#include "XG/Heap.h"
#include "XG/SingletonObj.h"

namespace XG {

template class Singleton<Game::Common::GameRenderPass>;

namespace Game {
namespace Common {

using DynToon::DynToonRendererInterface;
using Eva::EmDraw;
using Eva::EmDrawContext;
using Eva::EmGeDeviceContext;
using Eva::EmShaderContext;
using MassPtcl::MassiveParticlesInterface;
using PostFx::PostFxInterface;
using RenderPass::GetColorBufferHandle;
using RenderPass::GetDepthBufferHandle;

namespace {

// What the task system is created with. GUESS: names.
struct TaskSystemDesc {
    unsigned int work_size;
    unsigned int unk04;
    unsigned int unk08;
    unsigned int unk0c;
    unsigned int unk10;
};

}  // namespace

// GUESS: a helper; the list is read before each object is created.
template <class T>
static inline void addSingleton(SingletonObjList* list) {
    list->push_back(XG_NEW SingletonObj<T>(XG_NEW T));
}

// GUESS: what the first state value at Start means.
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

GameRenderPass::GameRenderPass()
    : m_init_config(),
      m_elapsed_time(),
      m_initialized(0),
      m_screen_num(0),
      m_dyntoon_renderer_initialized(0),
      m_dyntoon_config(),
      m_dyntoon_light_initialized(0),
      m_sspl_initialized(0),
      m_postfx_initialized(0),
      m_postfx_config(),
      m_menu_load_vs_initialized(0),
      m_menu_load_vs_config(),
      m_portrait_initialized(0),
      m_portrait_config(),
      m_decal_initialized(0),
      m_decal_config{-1},
      m_massive_particles_initialized(0),
      m_started(0),
      m_task_system(nullptr),
      m_singletons(nullptr),
      m_state_mgr(nullptr),
      m_initial_state(),
      m_has_initial_state(0),
      m_current_state(),
      m_current_target_state(),
      m_main_frame_capture(),
      m_color_palette_manager(),
      m_disposable_buffer_manager(),
      m_dynamic_resolution_mgr(),
      m_ngg_desc() {}

GameRenderPass::~GameRenderPass() { Finalize(); }

ErrorCode GameRenderPass::Initialize(const InitConfig& config, const ElapsedTimeFunc& elapsed_time,
                                     const FileLoaderFactory& file_loader) {
    m_init_config = config;
    m_elapsed_time = elapsed_time;
    RenderPass::Initialize();

    TaskSystemDesc desc = {0x100, 0x20, 0x20, 0x10, 0};
    m_task_system = Eva::IEmTaskSystem::Instantiate(nullptr, -1, nullptr, &desc);
    m_state_mgr = GameRenderPassStateMgr::Instantiate(nullptr, -1, nullptr);

    m_singletons = XG_NEW SingletonObjList(32);
    addSingleton<DynToonRendererInterface>(m_singletons);
    addSingleton<SceneDynToonLightManager>(m_singletons);
    addSingleton<SceneSSPLManager>(m_singletons);
    addSingleton<PostFxInterface>(m_singletons);
    addSingleton<PortraitManager>(m_singletons);
    addSingleton<DecalManager>(m_singletons);
    addSingleton<MassiveParticlesInterface>(m_singletons);

    MassiveParticlesInterface::GetInstancePtr()->SetFileLoader(file_loader);
    m_color_palette_manager.Initialize();
    createCanvas(0, 0);

    DisposableBufferManager::InitializeDesc buffer_desc;
    buffer_desc.request_num =
        (unsigned int)(*Afx::IFramework::GetInstance()->DoGetProfile())["System/Job/ConcurrencyLevel"].GetInt();
    m_disposable_buffer_manager.Initialize(buffer_desc);
    m_initialized = 1;
    return kErrorCode_Success;
}

inline void GameRenderPass::InitializeDynToonLight() {
    SceneDynToonLightManager* manager = SceneDynToonLightManager::GetInstancePtr();
    if (!manager) return;
    SceneDynToonLightManager::InitParam param;
    param.num = EmDraw::GetInstance()->GetContextNum() + 8;
    manager->Initialize(param);
    m_dyntoon_light_initialized = 1;
}

inline void GameRenderPass::InitializeMassiveParticles() {
    if (MassiveParticlesInterface* massive = MassiveParticlesInterface::GetInstancePtr()) {
        massive->Initialize();
        m_massive_particles_initialized = 1;
    }
}

ErrorCode GameRenderPass::Initialize() {
    InitConfig config;
    Initialize(config, ElapsedTimeFunc(), FileLoaderFactory());
    InitializeDynToonRenderer();
    InitializeDynToonLight();

    Afx::IFramework* framework = Afx::IFramework::GetInstance();
    float frame_rate = (float)(*framework->DoGetProfile())["System/FrameRate"].GetFloat();
    unsigned int concurrency = (unsigned int)(*framework->DoGetProfile())["System/Job/ConcurrencyLevel"].GetInt();
    InitializePostFx(frame_rate, 1);
    InitializeMassiveParticles();

    DisposableBufferManager::InitializeDesc buffer_desc;
    buffer_desc.request_num = concurrency;
    return m_disposable_buffer_manager.Initialize(buffer_desc);
}

void GameRenderPass::Finalize() {
    m_disposable_buffer_manager.Finalize();
    FinalizeSSPL();
    FinalizeDynToonLight();
    FinalizeDynToonRenderer();
    FinalizeMassiveParticles();
    FinalizePostFx();
    FinalizePortrait();
    m_color_palette_manager.Finalize();
    releaseCanvas(1);

    if (SingletonObjList* singletons = m_singletons) {
        for (int i = static_cast<int>(singletons->size()) - 1; i >= 0; --i) {
            if (singletons->at(i)) delete singletons->at(i);
            singletons->at(i) = nullptr;
        }
        delete singletons;
        m_singletons = nullptr;
    }
    if (GameRenderPassStateMgr* state_mgr = m_state_mgr) {
        delete state_mgr;
        m_state_mgr = nullptr;
    }
    if (m_task_system) {
        m_task_system->Uninstantiate();
        m_task_system = nullptr;
    }
    RenderPass::Finalize();
    m_init_config = InitConfig();
    m_initialized = 0;
}

void GameRenderPass::RegistRenderCallback(RenderPass::IRenderingFunctor* functor) {
    if (!m_initialized) return;
    if (Scene* scene = Scene::GetInstancePtr()) scene->SetRenderingFunctor(functor, 0);
}

void GameRenderPass::UnregistRenderCallback() {
    if (m_initialized) Scene::GetInstancePtr()->ResetRenderingFunctor();
}

void GameRenderPass::BeginRenderPass() {
    if (!m_initialized) return;
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    RenderPass::BeginFrame(context, getInitialFrameArg());
}

void GameRenderPass::EndRenderPass() {
    if (m_initialized) RenderPass::EndFrame(EmDraw::GetInstance()->GetContext(0));
}

void GameRenderPass::OnUpdate() {}

void GameRenderPass::OnRender() { Execute(); }

void GameRenderPass::OnSync() { m_disposable_buffer_manager.OnSync(); }

void GameRenderPass::OnSyncUpdate() {}

void GameRenderPass::OnSyncRender() {
    if (PostFxInterface* postfx = PostFxInterface::GetInstancePtr()) postfx->OnSyncRender();
}

void GameRenderPass::OnLostDevice() {
    if (m_portrait_initialized) PortraitManager::GetInstancePtr()->OnLostDevice();
    if (m_postfx_initialized) {
        PostFxInterface* postfx = PostFxInterface::GetInstancePtr();
        postfx->SaveStates();
        postfx->Finalize(1);
    }
    if (m_dyntoon_renderer_initialized) DynToonRendererInterface::GetInstancePtr()->OnLostDevice();
}

void GameRenderPass::OnResetDevice() {
    PostFxInterface* postfx = PostFxInterface::GetInstancePtr();
    if (m_dyntoon_renderer_initialized) DynToonRendererInterface::GetInstancePtr()->OnResetDevice();
    if (m_postfx_initialized) {
        postfx->Initialize(m_postfx_config);
        postfx->RestoreStates();
    }
    if (m_portrait_initialized) PortraitManager::GetInstancePtr()->OnResetDevice();
}

void GameRenderPass::Restart() {
    if (!m_started) return;
    unsigned int screen_num = m_screen_num;
    Stop();
    Start(screen_num);
}

int GameRenderPass::NeedsRestart() {
    if (m_started) {
        GameRenderPassState state;
        m_state_mgr->GetCurrentState(state);
        if (m_initial_state.unk00 != state.unk00 || m_initial_state.unk20 != state.unk20 ||
            m_initial_state.unk04 != state.unk04 || m_initial_state.unk08 != state.unk08 ||
            m_initial_state.unk0c != state.unk0c || m_initial_state.unk10 != state.unk10 ||
            m_initial_state.unk14 != state.unk14 || m_initial_state.unk18 != state.unk18 ||
            m_initial_state.unk28 != state.unk28 || m_initial_state.unk30 != state.unk30 ||
            m_initial_state.divided != state.divided || m_initial_state.unk48 != state.unk48 ||
            m_initial_state.unk4c != state.unk4c || m_initial_state.unk50 != state.unk50 ||
            m_initial_state.unk54 != state.unk54 || m_initial_state.unk58 != state.unk58 ||
            m_initial_state.unk5c != state.unk5c) {
            return 1;
        }
    }
    return 0;
}


unsigned int GameRenderPass::FlipDividedScreenFrame() {
    if (!m_started) return 0;
    ScreenDivisionParam division;
    division.num = 1;
    division.angle = 1.5707964f;
    Scene::GetInstancePtr()->GetScreenDivision(division);
    m_state_mgr->UpdateScreenState(division.num, division.angle);

    GameRenderPassState state;
    m_state_mgr->GetCurrentState(state);
    PostFxInterface* postfx = PostFxInterface::GetInstancePtr();
    unsigned int screen = m_state_mgr->GetScreenCurrentScreenIndex();
    postfx->SetScreenNum(m_state_mgr->GetRenderingScreenNum());
    postfx->SetActiveScreen(screen);
    postfx->SetBufferIndexAssignedScreen(screen, m_state_mgr->GetScreenCurrentRenderTargetIndex());
    Scene::GetInstancePtr()->ChangeSceneParameter(screen);
    return m_state_mgr->GetScreenCurrentScreenIndex();
}

int GameRenderPass::IsRenderingEnable() {
    GameRenderPass* grp = GetInstancePtr();
    if (!grp) return 0;
    GameRenderPassStateMgr* state_mgr = grp->m_state_mgr;
    if (!state_mgr) return 0;
    GameRenderPassState state;
    state_mgr->GetCurrentState(state);
    return state.unk44 == 0;
}


void GameRenderPass::InitializeSSPL() {
    if (SceneSSPLManager* manager = SceneSSPLManager::GetInstancePtr()) {
        manager->Initialize();
        m_sspl_initialized = 1;
    }
}

void GameRenderPass::InitializeDecal() {
    if (DecalManager* manager = DecalManager::GetInstancePtr()) {
        m_decal_config.sub_scene = 0x1e;
        manager->Initialize(m_decal_config);
        m_decal_initialized = 1;
    }
}

void GameRenderPass::FinalizeDecal() {
    m_decal_initialized = 0;
    DecalManager* manager = DecalManager::GetInstancePtr();
    if (manager && manager->IsInitialized()) manager->Finalize();
}


int GameRenderPass::BuildInstancedVertexDeclarations() {
    std::vector<Eva::EmInstancedVertexDeclDesign> designs;
    Eva::EmInstancedVertexDeclDesign design = {};
    Eva::EmInstancedVertexElement element = {0xd, 0, true};
    design.elements.insert(design.elements.begin(), element);
    designs.push_back(design);
    return Eva::EmVsDeclContainer::GetInstance()->BuildInstancedVertexDeclarations(designs) >= 0;
}

void GameRenderPass::GetInitConfig(InitConfig& config) const { config = m_init_config; }

void GameRenderPass::GetMenuLoadVSConfig(MenuLoadVSConfig& config) const { config = m_menu_load_vs_config; }

float GameRenderPass::GetFrameRate() {
    GameRenderPassState state;
    m_state_mgr->GetCurrentState(state);
    return state.frame_rate;
}

void GameRenderPass::SetFrameRate(float rate) {
    GameRenderPassStateMgr* state_mgr = m_state_mgr;
    GameRenderPassState state;
    state_mgr->GetCurrentState(state);
    state.frame_rate = rate;
    state_mgr->UpdateState(state);
    DynamicResolutionMgr::Parameters params;
    m_dynamic_resolution_mgr.GetParameters(params);
    params.frame_rate = rate;
    m_dynamic_resolution_mgr.SetParameters(params);
    PostFxInterface::GetInstancePtr()->SetFramePerSec(rate);
}

void GameRenderPass::AppendRenderingLoad(unsigned int load) {
    m_dynamic_resolution_mgr.AppendNextLoad(load, m_state_mgr->GetScreenCurrentScreenIndex());
}

void GameRenderPass::ResetResolution() {
    m_dynamic_resolution_mgr.ResetLevel(m_state_mgr->GetScreenCurrentScreenIndex(), 0);
}

float GameRenderPass::GetScreenBias(unsigned int size, unsigned int screen_size) {
    return (float)screen_size / (float)size;
}

unsigned int GameRenderPass::GetDevidedScreenIndex() { return m_state_mgr->GetScreenCurrentScreenIndex(); }


void GameRenderPass::ResetGameRenderPassState() {
    if (GameRenderPassStateMgr* state_mgr = m_state_mgr) {
        state_mgr->UpdateState(GameRenderPassState());
        state_mgr->UpdateScreenState(1, 1.5707964f);
    }
}

void GameRenderPass::GetCurFrameGameRenderPassState(GameRenderPassState& state) const { state = m_current_state; }

void GameRenderPass::GetCurFrameGameRenderPassTargetState(GameRenderPassTargetState& state) const {
    state = m_current_target_state;
}

PostFx::PostFxStateMgrYebis* GameRenderPass::GetPostFxStateMgr() const {
    if (m_postfx_initialized) {
        if (PostFxInterface* postfx = PostFxInterface::GetInstancePtr()) return postfx->GetStateMgr();
    }
    return nullptr;
}

SceneColorPaletteManager& GameRenderPass::GetColorPaletteManager() { return m_color_palette_manager; }

DisposableBufferManager& GameRenderPass::GetDisposableBufferManager() { return m_disposable_buffer_manager; }

DynamicResolutionMgr& GameRenderPass::GetDynamicResolutionManager() { return m_dynamic_resolution_mgr; }

MainFrameCapture& GameRenderPass::GetMainFrameCapture() { return m_main_frame_capture; }

// An orthographic projection, built like XMMatrixOrthographicOffCenterLH.
static inline void orthoOffCenter(Eva::EmMatrix& m, float left, float right, float bottom, float top, float near_z,
                                  float far_z) {
    float rw = 1.0f / (right - left);
    float rh = 1.0f / (top - bottom);
    float range = 1.0f / (far_z - near_z);
    m.m[0][0] = rw + rw;
    m.m[1][1] = rh + rh;
    m.m[2][2] = range;
    m.m[3][0] = -(left + right) * rw;
    m.m[3][1] = -(top + bottom) * rh;
    m.m[3][2] = -range * near_z;
}

void GameRenderPass::DrawRectangleScreenViewPos(EmDrawContext* context, float unk0, float unk1, float width,
                                                float height, float x, float y) {
    struct Vertex {
        float position[3];
        float view[3];
        float texcoord[2];
    };
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    Eva::EmVsDeclContainer::GetInstance()->ApplyVertexDeclaration(context, 0xd, -1);
    Vertex* vertices = (Vertex*)device->AllocCommandBuffer(0x80, 0x10);
    float right = x + width;
    float bottom = y + height;

    EmShaderContext* shader = context->GetShaderContext();
    Eva::EmMatrix projection;
    Eva::EmMatrix view;
    shader->GetProjectionMatrix(projection);
    shader->GetViewMatrix(view);
    float near_clip, far_clip;
    shader->GetNearFar(near_clip, far_clip);
    float screen[4] = {width, height, near_clip, far_clip};
    device->SetVertexShaderConstantF(0x2b, screen, 1);

    InverseMatrix(projection, projection);
    __m128 one = _mm_set1_ps(1.0f);
    __m128 minus_one = _mm_set1_ps(-1.0f);
    __m128 z = _mm_mul_ps(_mm_setzero_ps(), projection.r[2]);
    __m128 corners[4];
    corners[0] = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(projection.r[1], one), _mm_mul_ps(projection.r[0], minus_one)), z), projection.r[3]);
    corners[1] = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(projection.r[0], one), _mm_mul_ps(projection.r[1], one)), z), projection.r[3]);
    corners[2] = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(projection.r[1], minus_one), _mm_mul_ps(projection.r[0], minus_one)), z), projection.r[3]);
    corners[3] = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(projection.r[1], minus_one), _mm_mul_ps(projection.r[0], one)), z), projection.r[3]);
    for (int i = 0; i < 4; ++i) {
        Eva::EmVector c;
        c.v = corners[i];
        corners[i] = _mm_div_ps(c.v, _mm_set1_ps(c.w * near_clip));
    }
    const float px[4] = {x, right, x, right};
    const float py[4] = {y, y, bottom, bottom};
    for (int i = 0; i < 4; ++i) {
        Eva::EmVector c;
        c.v = corners[i];
        vertices[i].position[0] = px[i];
        vertices[i].position[1] = py[i];
        vertices[i].position[2] = 0.0f;
        vertices[i].view[0] = c.x;
        vertices[i].view[1] = c.y;
        vertices[i].view[2] = c.z;
        vertices[i].texcoord[0] = (float)(i & 1);
        vertices[i].texcoord[1] = (float)(i >> 1);
    }

    Eva::EmMatrix m;
    m.Row(0) = Eva::EmMathConst::mIdentity.Row(0);
    m.Row(1) = Eva::EmMathConst::mIdentity.Row(1);
    m.Row(2) = Eva::EmMathConst::mIdentity.Row(2);
    m.Row(3) = Eva::EmMathConst::mIdentity.Row(3);
    orthoOffCenter(m, 0.0f, width, height, 0.0f, 0.0f, 1.0f);
    _MM_TRANSPOSE4_PS(m.r[0], m.r[1], m.r[2], m.r[3]);
    device->SetVertexShaderConstantF(0, &m.m[0][0], 4);
    device->DrawPrimitiveDirect((Eva::EmPrimitiveType)5, 2, vertices, sizeof(Vertex));
}

void GameRenderPass::OnPreDistortionUserFunc(EmDrawContext* context) {
    if (Scene* scene = Scene::GetInstancePtr()) scene->ApplySystemTimeShaderConstant(context);
}

void GameRenderPass::onRenderFirst(EmDrawContext* context) {
    if (PostFxInterface* postfx = PostFxInterface::GetInstancePtr()) postfx->OnRenderFirst(context);
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
