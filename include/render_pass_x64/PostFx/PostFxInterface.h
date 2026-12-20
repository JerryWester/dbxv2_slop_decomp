#pragma once
// XG::PostFx::PostFxInterface: the post effect pass (built on YEBIS).
#include <cstring>
#include "XG/Api.h"
#include "XG/Monitor.h"
#include "XG/Singleton.h"
#include "Eva/EmShaderContext.h"
#include "PostFx/PostFxState.h"

namespace PPFX {
class IPfxContext_Dx11 {
public:
    virtual void vf00() = 0;
    virtual void vf01() = 0;  // +0x08 release (finalizeImmediate 0x18006e350)
};
}  // namespace PPFX

namespace XG {
namespace Eva { class EmDrawContext; class EmCamera; class EmTask; }
namespace RenderPass { enum SubScenePriority; }
namespace PostFx {
struct PostFxState_Yebis;
struct PostFxColorFilterState_Yebis;
class IPostFxDataCtrlr_Yebis;
class PostFxDataCtrlr_Yebis;
class PostFxNullDataCtrlr_Yebis;
class PostFxMemoryAllocator;
template <class State, class ICtrlr, class Ctrlr> class PostFxStateMgr;
typedef PostFxStateMgr<PostFxState_Yebis, IPostFxDataCtrlr_Yebis, PostFxDataCtrlr_Yebis> PostFxStateMgrYebis;
typedef PostFxStateMgr<PostFxColorFilterState_Yebis, IPostFxDataCtrlr_Yebis, PostFxNullDataCtrlr_Yebis>
    PostFxColorFilterStateMgrYebis;

struct PostFxCameraState {
    PostFxCameraState()
        : near_clip(0.0f), far_clip(0.0f), fovy(0.0f), aspect(1.0f),
          prev_near_clip(0.0f), prev_far_clip(0.0f), prev_fovy(0.0f), prev_aspect(1.0f) {}
    float near_clip, far_clip, fovy, aspect;              // 0x00
    float prev_near_clip, prev_far_clip, prev_fovy, prev_aspect;  // 0x10
    Eva::EmMatrix view_matrix;                            // 0x20
    Eva::EmMatrix prev_view_matrix;                       // 0x60
};
static_assert(sizeof(PostFxCameraState) == 0xa0, "PostFxCameraState");

struct PostFxContextInitDescInner {
    PostFxContextInitDescInner();  // sub_18006b230
    unsigned int unk00;            // 0x00 (set to config.flags in Initialize)
    unsigned char unk04[0x44];     // 0x04
    unsigned int unk48;            // 0x48 (set to 1920 / 0x780 in Initialize)
    unsigned char unk4c[0xcc];     // 0x4c
};
static_assert(sizeof(PostFxContextInitDescInner) == 0x118, "PostFxContextInitDescInner");

struct PostFxContextInitDescDev {
    PostFxContextInitDescDev() { std::memset(this, 0, sizeof(*this)); }
    unsigned long long p0;
    unsigned long long p1;
    unsigned long long p2;
};
static_assert(sizeof(PostFxContextInitDescDev) == 0x18, "PostFxContextInitDescDev");

struct PostFxContextInitDescAligned {
    PostFxContextInitDescAligned()
        : unk130(0),
          frame_rate(60.0f),
          unk138(nullptr),
          unk140(0),
          unk144(0),
          unk148(nullptr),
          unk150(0),
          unk154(0),
          unk158(nullptr),
          unk160(0),
          unk164(0) {}
    PostFxContextInitDescDev dev_desc;  // 0x00
    PostFxContextInitDescInner inner;   // 0x18
    unsigned int unk130;                // 0x130
    float frame_rate;                   // 0x134
    void* unk138;                       // 0x138
    unsigned int unk140;                // 0x140
    unsigned int unk144;                // 0x144
    void* unk148;                       // 0x148
    unsigned int unk150;                // 0x150
    unsigned int unk154;                // 0x154
    void* unk158;                       // 0x158
    unsigned int unk160;                // 0x160
    unsigned int unk164;                // 0x164
};
static_assert(sizeof(PostFxContextInitDescAligned) == 0x168, "PostFxContextInitDescAligned");

struct PostFxRuntimeState_Yebis {
    PostFxRuntimeState_Yebis()
        : tex_buf(nullptr),
          tex_width(0),
          tex_height(0),
          clear_feedback_requested(0),
          uses_opt_depth_factor(0),
          ctrlr_data_ptr(nullptr),
          ctrlr_data_count(0),
          frame_per_sec(60.0f),
          rendering_enable(true) {}
    void* tex_buf;                           // 0x00 (+0x2b0)
    unsigned int tex_width;                  // 0x08 (+0x2b8)
    unsigned int tex_height;                 // 0x0c (+0x2bc)
    unsigned char clear_feedback_requested;  // 0x10 (+0x2c0)
    unsigned char uses_opt_depth_factor;     // 0x11 (+0x2c1)
    unsigned char pad12[6];                  // 0x12 (+0x2c2)
    void* ctrlr_data_ptr;                    // 0x18 (+0x2c8)
    unsigned int ctrlr_data_count;           // 0x20 (+0x2d0)
    unsigned int pad24;                      // 0x24 (+0x2d4)
    float frame_per_sec;                     // 0x28 (+0x2d8)
    bool rendering_enable;                   // 0x2c (+0x2dc)
    unsigned char pad2d[3];                  // 0x2d (+0x2dd)
};
static_assert(sizeof(PostFxRuntimeState_Yebis) == 0x30, "PostFxRuntimeState_Yebis");

class PostFxInterfaceLayoutFixer {
public:
    virtual ~PostFxInterfaceLayoutFixer() {}
};

struct PostFxDepthFactorShaderConstant {
    float data[4];
};

// What PostFxInterface::Initialize builds the pass from. 0xc0 bytes.
// GUESS: names; canvases are -1 when unused.
struct PostFxInitConfig {
    PostFxInitConfig()
        : color_canvas(0xffffffff),
          unk04(0xffffffff),
          unk08(0xffffffff),
          unk0c(0xffffffff),
          depth_canvas(0xffffffff),
          flags(1),
          has_result_buffer(0),
          last_result_buffer(0xffffffff),
          last_result_texture(0xffffffff),
          output_to_system_flag0(1),
          output_to_system_flag1(1),
          output_to_temp_flag(0),
          last_hud_chara_edge_line_buffer(0xffffffff),
          last_hud_chara_edge_line_texture(0xffffffff),
          get_camera(nullptr),
          get_prev_camera(nullptr),
          frame_rate(60.0f),
          unkac(0.0f),
          unkb0(1.0f),
          unkb4(0.0f),
          unkb8(1.0f),
          unkbc(1.0f) {
        for (int i = 0; i < SCREEN_MAX; ++i) {
            screen_color[i] = 0xffffffff;
            screen_color2[i] = 0xffffffff;
            screen_depth[i] = 0xffffffff;
        }
    }
    PostFxInitConfig& operator=(const PostFxInitConfig& other);  // out of line in the DLL

    // GUESS: an inline setter; the callers check the index against the array size.
    void SetScreenCanvases(unsigned int screen, unsigned int color, unsigned int depth) {
        if (screen < SCREEN_MAX) {
            screen_color[screen] = color;
            screen_color2[screen] = color;
            screen_depth[screen] = depth;
        }
    }

    static const unsigned int SCREEN_MAX = 8;

    unsigned int color_canvas;                 // 0x00
    unsigned int unk04;                        // 0x04
    unsigned int unk08;                        // 0x08
    unsigned int unk0c;                        // 0x0c
    unsigned int depth_canvas;                 // 0x10
    unsigned int flags;                        // 0x14
    union { int has_result_buffer; int unk18; };                                    // 0x18 (inferred)
    union { unsigned int last_result_buffer; unsigned int unk1c; };                 // 0x1c (inferred)
    union { unsigned int last_result_texture; unsigned int unk20; };                // 0x20 (inferred)
    union { int output_to_system_flag0; int unk24; };                               // 0x24 (inferred)
    union { int output_to_system_flag1; int unk28; };                               // 0x28 (inferred)
    unsigned int screen_color[SCREEN_MAX];     // 0x2c
    unsigned int screen_color2[SCREEN_MAX];    // 0x4c
    unsigned int screen_depth[SCREEN_MAX];     // 0x6c
    union { int output_to_temp_flag; int unk8c; };                                  // 0x8c (inferred)
    union { unsigned int last_hud_chara_edge_line_buffer; unsigned int unk90; };    // 0x90 (inferred)
    union { unsigned int last_hud_chara_edge_line_texture; unsigned int unk94; };   // 0x94 (inferred)
    const Eva::EmCamera* (*get_camera)();      // 0x98
    const Eva::EmCamera* (*get_prev_camera)(); // 0xa0
    float frame_rate;                          // 0xa8
    float unkac;                               // 0xac
    float unkb0;                               // 0xb0
    float unkb4;                               // 0xb4
    float unkb8;                               // 0xb8
    float unkbc;                               // 0xbc
};
static_assert(sizeof(PostFxInitConfig) == 0xc0, "PostFxInitConfig");

struct __declspec(align(16)) PostFxStateBufferAligned {
    PostFxInitConfig init_config;                              // 0x000
    PostFxState_Yebis cur_state;                               // 0x0c0
    PostFxColorFilterState_Yebis color_filter;                 // 0x230
    PostFxState_Yebis prev_state;                              // 0x280
    PostFxCameraState camera_state;                            // 0x3f0
    PostFxRuntimeState_Yebis runtime_state;                    // 0x490
    PostFxDepthFactorShaderConstant* depth_factor_constant;    // 0x4c0
    unsigned long long pad4c8;                                 // 0x4c8
};
static_assert(sizeof(PostFxStateBufferAligned) == 0x4d0, "PostFxStateBufferAligned");

class RENDERPASS_API PostFxInterface : public Singleton<PostFxInterface>, public PostFxInterfaceLayoutFixer {
public:
    enum PfxContextInitPhase {
        PFX_CONTEXT_INIT_NONE = 0,
        PFX_CONTEXT_INIT_REQUESTED = 1,
        PFX_CONTEXT_INIT_DONE = 2,
    };

    enum PfxCoordinateSys {
        PFX_COORD_WORLD = 0,
        PFX_COORD_VIEW = 1,
        PFX_COORD_CLIP = 2,
    };

    PostFxInterface();
    virtual ~PostFxInterface();

    static void InitializeYebisAllocator();

    void Initialize(const PostFxInitConfig& config);
    void Finalize(int immediate);
    int IsInitialized() const { return m_initialized; }
    void GetCurFrameYebisPostFxState(PostFxState_Yebis& out) const {
        out = m_cur_frame_states[m_active_screen];
    }
    void GetCurFrameYebisPostFxState(PostFxState_Yebis& out, unsigned int screen) const {
        out = m_cur_frame_states[screen];
    }
    void GetPrevFrameYebisPostFxState(PostFxState_Yebis& out) const {
        out = m_prev_frame_states[m_active_screen];
    }
    void GetPrevFrameYebisPostFxState(PostFxState_Yebis& out, unsigned int screen) const {
        out = m_prev_frame_states[screen];
    }
    void GetPostFxColorFilterState(PostFxColorFilterState_Yebis& out, unsigned int index) {
        if (m_color_filter_state_mgr->m_states && index < m_color_filter_state_mgr->m_screen_num) {
            out = m_color_filter_state_mgr->m_states[index];
        }
    }
    void FeedbackCurFramePostFxState() {
        for (unsigned int i = 0; i < m_init_config.flags; ++i) {
            if (m_state_mgr->m_states && i < m_state_mgr->m_screen_num) {
                m_state_mgr->m_states[i] = m_cur_frame_states[i];
            }
        }
    }
    void UpdateCurFramePostFxState() {
        for (unsigned int i = 0; i < m_init_config.flags; ++i) {
            m_prev_frame_states[i] = m_cur_frame_states[i];
            if (m_state_mgr->m_states && i < m_state_mgr->m_screen_num) {
                m_cur_frame_states[i] = m_state_mgr->m_states[i];
            }
        }
    }

    int IsContextInitialized() const;
    int IsPostFxResultTextureAvailable() const;
    int IsRenderingEnable();
    void SetRenderingEnable(int enable);
    int SaveStates();
    int RestoreStates();
    void OnRenderFirst(Eva::EmDrawContext* context);
    void OnSyncRender();
    void SetScreenNum(unsigned int num);
    void SetActiveScreen(unsigned int screen);
    unsigned int GetActiveScreen();
    void SetBufferIndexAssignedScreen(unsigned int screen, unsigned int index);
    void SetAdditionalOutputColorBuffer(unsigned int buf);
    void SetFramePerSec(float fps);

    unsigned int GetLastHudCharaEdgeLineBuffer() const;
    unsigned int GetLastHudCharaEdgeLineTexture() const;
    unsigned int GetLastPostFxResultBuffer() const;
    unsigned int GetLastPostFxResultTexture() const;
    unsigned int GetScreenOutputCBuffer(unsigned int screen) const;
    unsigned int GetScreenOutputCBuffer() const;
    unsigned int GetScreenOutputDBuffer(unsigned int screen) const;
    unsigned int GetScreenOutputDBuffer() const;
    unsigned int GetScreenOutputTexture(unsigned int screen) const;
    unsigned int GetScreenOutputTexture() const;
    int SetLastHudCharaEdgeLineAsTexture(Eva::EmDrawContext* context, unsigned int slot) const;
    int SetLastPostFxResultAsTexture(Eva::EmDrawContext* context, unsigned int slot) const;

    PPFX::IPfxContext_Dx11* GetYbsPFXContext() { return m_ybs_pfx_context; }
    PostFxStateMgrYebis* GetYebisPostFxStateMgr() { return m_state_mgr; }
    PostFxColorFilterStateMgrYebis* GetYebisPostFxColorFilterStateMgr() { return m_color_filter_state_mgr; }
    PostFxStateMgrYebis* GetStateMgr() const { return m_state_mgr; }  // alias used by GameRenderPass

    void SetPostFxCameraGetterCallback(const Eva::EmCamera* (*cb)()) { m_camera_getter = cb; }
    void SetPostFxPrevCameraGetterCallback(const Eva::EmCamera* (*cb)()) { m_prev_camera_getter = cb; }

    int UsesOptimizedDepthFactor() const;
    int UsesVelocity() const;
    void SetDepthMapDepthFactorShaderConstant(Eva::EmDrawContext* context, Eva::EmPshConst reg);
    void SetVelocityMapShaderConstant(Eva::EmDrawContext* context, Eva::EmVshConst reg);
    void MakePostFxRenderPassTaskState(int update_arg, int render_arg, RenderPass::SubScenePriority update_prio,
                                       RenderPass::SubScenePriority render_prio,
                                       RenderPass::SubScenePriority distortion_prio,
                                       void (*pre_distortion_cb)(Eva::EmDrawContext*));

protected:
    void finalizeImmediate();
    int checkAndResetFinalizeRequested();
    unsigned int getAdditionalOutputBuffer();
    void getPostFxCameraState(PostFxCameraState& out) const { out = m_camera_state; }
    int isClearFeedbackRequested() const;
    int isOutputResultToSystemBuffer() const;
    int isOutputResultToTempBuffer() const;
    void modifyCurFrameYebisPostFxState(const PostFxState_Yebis& state, unsigned int screen) {
        m_cur_frame_states[screen] = state;
    }
    void setContextInitPhase(PfxContextInitPhase phase);
    void setCurrentFrameDepthFactorConstant(PostFxDepthFactorShaderConstant* c);
    void setFinalizeRequest(int req);
    int testContextInitPhase(PfxContextInitPhase phase) const;
    void updatePostFxCameraState();
    void updateYebisPfxState();
    void setupCommandParamInitContext(PostFxContextInitDescAligned* out, Eva::EmDrawContext* context);
    void setupCommandParamApplyState(PostFxStateBufferAligned* out, Eva::EmDrawContext* context);
    static float calcDepthFactorRangeNear(const PostFxCameraState& camera, const PostFxState_Yebis& state);
    static void calcDepthMapDepthFactorShaderConstant(PostFxDepthFactorShaderConstant* out,
                                                      PPFX::IPfxContext_Dx11* context);
    static void convertToClipCoordinate(Eva::EmVector& out, const Eva::EmVector& in, PfxCoordinateSys coord_sys,
                                        const PostFxCameraState& camera);
    static void initializeContext(PPFX::IPfxContext_Dx11* context, const PostFxContextInitDescAligned& desc);
    static void applyYebisPfxState(PPFX::IPfxContext_Dx11* context, const PostFxInitConfig& config,
                                   const PostFxState_Yebis& cur_state,
                                   const PostFxColorFilterState_Yebis& color_filter,
                                   const PostFxState_Yebis& prev_state, const PostFxCameraState& camera_state,
                                   const PostFxRuntimeState_Yebis& runtime_state);
    static unsigned int ge_cmd_YbsPfxInitContext(const unsigned long long* data);
    static unsigned int ge_cmd_YbsPfxApplyState(const unsigned long long* data);
    static unsigned int ge_cmd_YbsPfxApplyEffects(const unsigned long long* data);
    static unsigned int ge_cmd_YbsPfxSetActiveView(const unsigned long long* data);
    static unsigned int ge_cmd_YbsPfxSetDestination(const unsigned long long* data);
    static void updatePostFx(Eva::EmTask& task);
    static void renderPreDistortion(Eva::EmTask& task);
    static void renderDistortionGround(Eva::EmTask& task);
    static void renderPostFx(Eva::EmTask& task);
    static void renderSyncFinalOutputAndAdditionalOutput(Eva::EmTask& task);

    static int s_is_initialized_allocator;
    static PostFxMemoryAllocator s_ypfx_mem_allocator;

private:
    PostFxInterface(const PostFxInterface&);
    PostFxInterface& operator=(const PostFxInterface&);

    Monitor m_monitor;                                           // 0x010
    int m_initialized;                                           // 0x038
    PfxContextInitPhase m_context_init_phase;                    // 0x03c
    int m_finalize_request;                                      // 0x040
    unsigned char m_unk044[0x04];
    PostFxContextInitDescAligned m_context_init_desc;            // 0x048 (0x168 bytes)
    PostFxInitConfig m_init_config;                              // 0x1b0 (0xc0 bytes)
    PPFX::IPfxContext_Dx11* m_ybs_pfx_context;                   // 0x270
    unsigned int m_cmd_init_context;                             // 0x278 (ge_cmd_YbsPfxInitContext)
    unsigned int m_cmd_apply_state;                              // 0x27c (ge_cmd_YbsPfxApplyState)
    unsigned int m_cmd_apply_effects;                            // 0x280 (ge_cmd_YbsPfxApplyEffects)
    unsigned int m_cmd_set_destination;                          // 0x284 (ge_cmd_YbsPfxSetDestination)
    unsigned int m_cmd_set_active_view;                          // 0x288 (ge_cmd_YbsPfxSetActiveView)
    unsigned int m_unk28c;                                       // 0x28c
    PostFxStateMgrYebis* m_state_mgr;                            // 0x290
    PostFxState_Yebis* m_prev_frame_states;                      // 0x298
    PostFxState_Yebis* m_cur_frame_states;                       // 0x2a0
    PostFxColorFilterStateMgrYebis* m_color_filter_state_mgr;    // 0x2a8
    PostFxRuntimeState_Yebis m_runtime_state;                    // 0x2b0 (0x30 bytes)
    PostFxCameraState m_camera_state;                            // 0x2e0
    const Eva::EmCamera* (*m_camera_getter)();                   // 0x380
    const Eva::EmCamera* (*m_prev_camera_getter)();              // 0x388
    PostFxDepthFactorShaderConstant* m_current_depth_factor_constant;  // 0x390
    unsigned char m_unk398[0x08];
    PostFxState_Yebis m_saved_states[8];                         // 0x3a0 (8 * 0x170 = 0xb80)
    PostFxCameraState m_saved_camera_state;                      // 0xf20 (0xa0)
    unsigned int m_screen_num;                                   // 0xfc0
    int m_screen_buffer_indices[8];                              // 0xfc4
    unsigned int m_active_screen;                                // 0xfe4
    unsigned int m_samplers[3];                                  // 0xfe8
    unsigned int m_additional_output_buffer;                     // 0xff4
    unsigned char m_unkff8[0x08];
};
static_assert(sizeof(PostFxInterface) == 0x1000, "PostFxInterface");

}  // namespace PostFx
}  // namespace XG
