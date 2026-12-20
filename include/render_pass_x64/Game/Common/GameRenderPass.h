#pragma once
// XG::Game::Common::GameRenderPass: the game's render pass. It owns the
// render pass system's lifetime (Start/Stop/Restart), the per-frame state
// handed over from the game thread, and the subsystems that render into it
// (dyn toon, SSPL, post effects, portraits, decals, massive particles).
#include <string.h>
#include <functional>
#include <memory>
#include <xmmintrin.h>
#include "Game/Common/DisposableBufferManager.h"
#include "XG/Api.h"
#include "XG/ErrorCode.h"
#include "XG/Singleton.h"
#include "Eva/EmMath.h"
#include "Game/Common/DecalManager.h"
#include "Game/Common/DynamicResolutionMgr.h"
#include "Game/Common/FileLoaderInterface.h"
#include "Game/Common/GameRenderPassStateMgr.h"
#include "Game/Common/MainFrameCapture.h"
#include "Game/Common/PortraitManager.h"
#include "Game/Common/SceneColorPaletteManager.h"
#include "Game/Common/SceneDynToonLightManager.h"
#include "Game/Common/SceneSSPLManager.h"
#include "MassPtcl/MassiveParticlesInterface.h"
#include "PostFx/PostFxInterface.h"
#include "DynToon/DynToonRendererInterface.h"
#include "RenderPass/RenderPass.h"

namespace XG {
class SingletonObjList;
namespace Eva { class EmDrawContext; class IEmTaskSystem; }
namespace PostFx {
struct PostFxState_Yebis;
class IPostFxDataCtrlr_Yebis;
class PostFxDataCtrlr_Yebis;
template <class State, class ICtrlr, class Ctrlr> class PostFxStateMgr;
}  // namespace PostFx
namespace RenderPass {
class IRenderingFunctor;

// The interface the render pass system drives. GameRenderPass's overrides
// are called through the second vtable (this + 8).
class IRenderPass {
public:
    virtual ~IRenderPass() {}
    virtual ErrorCode Initialize() = 0;                                 // [1]
    virtual void Finalize() = 0;                                        // [2]
    virtual void RegistRenderCallback(IRenderingFunctor* functor) = 0;  // [3]
    virtual void UnregistRenderCallback() = 0;                          // [4]
    virtual void BeginRenderPass() = 0;                                 // [5]
    virtual void EndRenderPass() = 0;                                   // [6]
    virtual void OnUpdate() = 0;                                        // [7]
    virtual void OnRender() = 0;                                        // [8]
    virtual void OnSync() = 0;                                          // [9]
    virtual void OnSyncUpdate() = 0;                                    // [10]
    virtual void OnSyncRender() = 0;                                    // [11]
    virtual void OnLostDevice() = 0;                                    // [12]
    virtual void OnResetDevice() = 0;                                   // [13]
};
}  // namespace RenderPass
namespace Game {
namespace Common {

// GUESS: values are not named yet. Non-zero ids index a canvas table.
enum CanvasId { };
// GUESS: values are not named yet; there are 23.
enum RenderPassSubSceneId { };

class RENDERPASS_API GameRenderPass : public Singleton<GameRenderPass>, public RenderPass::IRenderPass {
public:
    // GUESS: the base. Something zeroes the first field apart from the rest:
    // the zero is never merged with the other defaults.
    struct InitConfigBase {
        InitConfigBase() { memset(this, 0, sizeof(*this)); }
        int unk00;
    };

    // GUESS: names. Finalize resets it to the defaults.
    struct InitConfig : InitConfigBase {
        InitConfig() : unk04(-1), canvas_config(1), unk0c(1) {}
        int unk04;
        int canvas_config;  // 0x08 what createCanvas builds
        int unk0c;
    };

    // GUESS: names. The canvases of the menu loading screen, -1 when unused.
    // The arrays follow from the stack cookie of its inlined copy in DBXV2
    // (LoadVs::DrawPlayers).
    struct MenuLoadVSConfig {
        MenuLoadVSConfig() {
            color_a[0] = color_a[1] = color_a[2] = color_a[3] = color_a[4] = color_a[5] =
                color_b[0] = color_b[1] = color_b[2] = color_b[3] = color_b[4] = color_b[5] =
                depth = c13 = c14 = 0xffffffff;
        }
        unsigned int color_a[6];
        unsigned int color_b[6];
        unsigned int depth;
        unsigned int c13;
        unsigned int c14;
    };

    // GUESS: names. Start fills in the defaults unless the game set them.
    struct NGGDesc {
        NGGDesc()
            : enable(false), unk04(0), unk08(0), unk0c(0.0f), unk10(0), unk14(0), unk18(0), unk1c(0),
              unk24(0), unk28(0.0f), unk2c(0.0f), unk30(0.0f), unk34(0.0f), unk38(0.0f), unk3c(0.0f), unk40(0.0f),
              unk44(0.0f), unk48(0.0f) {}
        bool enable;   // 0x00
        int unk04;
        int unk08;
        float unk0c;
        int unk10;
        int unk14;
        int unk18;
        int unk1c;
        int unk20;
        int unk24;
        float unk28;
        float unk2c;
        float unk30;
        float unk34;
        float unk38;
        float unk3c;
        float unk40;
        float unk44;
        float unk48;
    };

    // GUESS: names. SceneSSPLManager copies the first 16 bytes of the
    // current state and checks only `enable`.
    struct SSPLConfig {
        union {
            __m128 v;
            struct {
                int enable;
                int unk04;
                int unk08;
                int unk0c;
            };
        };
    };

    typedef std::function<float()> ElapsedTimeFunc;
    typedef std::function<std::unique_ptr<FileLoaderInterface>(int)> FileLoaderFactory;

    GameRenderPass();
    virtual ~GameRenderPass();

    ErrorCode Initialize(const InitConfig& config, const ElapsedTimeFunc& elapsed_time,
                         const FileLoaderFactory& file_loader);
    virtual ErrorCode Initialize();
    virtual void Finalize();
    virtual void RegistRenderCallback(RenderPass::IRenderingFunctor* functor);
    virtual void UnregistRenderCallback();
    virtual void BeginRenderPass();
    virtual void EndRenderPass();
    virtual void OnUpdate();
    virtual void OnRender();
    virtual void OnSync();
    virtual void OnSyncUpdate();
    virtual void OnSyncRender();
    virtual void OnLostDevice();
    virtual void OnResetDevice();

    void Start(unsigned int screen_num);
    void Stop();
    void Restart();
    int NeedsRestart();
    void Execute();
    void BeginRender(int mirror);
    void EndRender();
    void MirrorDrawContext();
    void SwapShadowMaps();
    unsigned int FlipDividedScreenFrame();
    void CallRenderPassSubSceneProcedure(Eva::EmDrawContext* context, RenderPassSubSceneId id,
                                         void (*proc)(Eva::EmDrawContext*, void*), void* user);
    static int IsRenderingEnable();

    void InitializeDynToonRenderer();
    void FinalizeDynToonRenderer();
    void InitializeDynToonLight();
    void FinalizeDynToonLight() {
        m_dyntoon_light_initialized = 0;
        SceneDynToonLightManager* manager = SceneDynToonLightManager::GetInstancePtr();
        if (manager && manager->IsInitialized()) manager->Finalize();
    }
    void InitializeSSPL();
    void FinalizeSSPL() {
        m_sspl_initialized = 0;
        SceneSSPLManager* manager = SceneSSPLManager::GetInstancePtr();
        if (manager && manager->IsInitialized()) manager->Finalize();
    }
    void InitializePostFx(float frame_rate, unsigned int flags);
    void FinalizePostFx();
    void InitializePortrait();
    void FinalizePortrait();
    void InitializeMenuLoadVS();
    void FinalizeMenuLoadVS();
    void InitializeDecal();
    void FinalizeDecal();
    void InitializeMassiveParticles();
    void FinalizeMassiveParticles() {
        m_massive_particles_initialized = 0;
        if (MassPtcl::MassiveParticlesInterface* massive = MassPtcl::MassiveParticlesInterface::GetInstancePtr()) {
            massive->Finalize();
        }
    }
    int BuildInstancedVertexDeclarations();

    void GetInitConfig(InitConfig& config) const;
    void GetMenuLoadVSConfig(MenuLoadVSConfig& config) const;
    // GUESS: by-value form; DBXV2 expands a copy of the whole config.
    MenuLoadVSConfig GetMenuLoadVSConfig() const { return m_menu_load_vs_config; }
    NGGDesc GetNGGDesc() const { return m_ngg_desc; }
    void SetNGGDesc(const NGGDesc& desc) { m_ngg_desc = desc; }
    float GetElapsedTime() const;
    float GetFrameRate();
    void SetFrameRate(float rate);
    void AppendRenderingLoad(unsigned int load);
    void ResetResolution();
    static float GetScreenBias(unsigned int size, unsigned int screen_size);
    unsigned int GetDevidedScreenIndex();
    GameRenderPassStateMgr* GetGRPStateMgr() { return m_state_mgr; }
    void ResetGameRenderPassState();
    int HasInitialGameRenderPassState() const { return m_has_initial_state; }
    void GetInitialGameRenderPassState(GameRenderPassState& state) const { state = m_initial_state; }
    void GetCurFrameGameRenderPassState(GameRenderPassState& state) const;
    void GetCurFrameGameRenderPassTargetState(GameRenderPassTargetState& state) const;
    PostFx::PostFxStateMgr<PostFx::PostFxState_Yebis, PostFx::IPostFxDataCtrlr_Yebis, PostFx::PostFxDataCtrlr_Yebis>*
    GetPostFxStateMgr() const;
    int IsPostFxInitialized() const { return m_postfx_initialized; }
    SceneColorPaletteManager& GetColorPaletteManager();
    DisposableBufferManager& GetDisposableBufferManager();
    DisposableBufferManager& DisposableBufferMgr() { return m_disposable_buffer_manager; }
    DynamicResolutionMgr& GetDynamicResolutionManager();
    MainFrameCapture& GetMainFrameCapture();
    unsigned int GetTextureHandle(CanvasId id);

    SSPLConfig GetSSPLConfig() const { return *reinterpret_cast<const SSPLConfig*>(&m_current_state); }  // GUESS: name
    // GUESS: names. The sub scene procedures copy these 16 bytes of the
    // current (target) state and check one word of them.
    SSPLConfig GetCurrentState10() const { return *reinterpret_cast<const SSPLConfig*>(&m_current_state.unk10); }
    SSPLConfig GetCurrentTargetState10() const {
        return *reinterpret_cast<const SSPLConfig*>(&m_current_target_state.unk10);
    }
    GameRenderPassTargetState GetCurrentTargetStateCopy() const { return m_current_target_state; }  // GUESS: name
    // GUESS: name. x is the edge width the portrait edge filter uses.
    const Eva::EmVector& GetPortraitEdge() const {
        return *reinterpret_cast<const Eva::EmVector*>(&m_current_target_state);
    }

    static void DrawRectangleScreenViewPos(Eva::EmDrawContext* context, float x, float y, float w, float h,
                                           float u, float v);
    static void OnPreDistortionUserFunc(Eva::EmDrawContext* context);

protected:
    void onRenderFirst(Eva::EmDrawContext* context);
    void clear() { RenderPass::ClearTaskStates(); }
    void make(unsigned int screen_num) {
        clear();
        GameRenderPassState state;
        GetInstancePtr()->GetInitialGameRenderPassState(state);
        if (state.unk50) {
            RenderPass::MakeMenuTaskStates(screen_num);
        } else {
            RenderPass::MakeCommonTaskStates();
            RenderPass::MakeSceneTaskStates(screen_num);
            RenderPass::MakePostTaskStates(screen_num);
        }
    }
    void createCanvas(unsigned int screen_num, unsigned int arg);
    void releaseCanvas(int arg);
    void createSampler();
    void destroySampler() { RenderPass::DestroySamplers(); }

private:
    GameRenderPass(const GameRenderPass&);
    GameRenderPass& operator=(const GameRenderPass&);

    InitConfig m_init_config;                                        // 0x010
    ElapsedTimeFunc m_elapsed_time;                                  // 0x020
    int m_initialized;                                               // 0x060
    unsigned int m_screen_num;                                       // 0x064 the Start argument
    int m_dyntoon_renderer_initialized;                              // 0x068
    DynToon::DynToonRendererInterface::InitConfig m_dyntoon_config;  // 0x06c
    int m_dyntoon_light_initialized;                                 // 0x074
    int m_sspl_initialized;                                          // 0x078
    int m_postfx_initialized;                                        // 0x07c
    PostFx::PostFxInitConfig m_postfx_config;                        // 0x080
    int m_menu_load_vs_initialized;                                  // 0x140
    MenuLoadVSConfig m_menu_load_vs_config;                          // 0x144
    int m_portrait_initialized;                                      // 0x180
    PortraitInitConfig m_portrait_config;                            // 0x190
    int m_decal_initialized;                                         // 0xf90
    DecalManager::InitConfig m_decal_config;                         // 0xf94
    int m_massive_particles_initialized;                             // 0xf98
    int m_started;                                                   // 0xf9c
    Eva::IEmTaskSystem* m_task_system;                               // 0xfa0
    SingletonObjList* m_singletons;                                  // 0xfa8 the subsystems Initialize creates
    GameRenderPassStateMgr* m_state_mgr;                             // 0xfb0
    GameRenderPassState m_initial_state;                             // 0xfb8 the state at Start
    int m_has_initial_state;                                         // 0x101c
    GameRenderPassState m_current_state;                             // 0x1020
    GameRenderPassTargetState m_current_target_state;                // 0x1090
    MainFrameCapture m_main_frame_capture;                           // 0x1110
    SceneColorPaletteManager m_color_palette_manager;                // 0x1120
    DisposableBufferManager m_disposable_buffer_manager;             // 0x1538
    DynamicResolutionMgr m_dynamic_resolution_mgr;                   // 0x1550
    NGGDesc m_ngg_desc;                                              // 0x18e8
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
