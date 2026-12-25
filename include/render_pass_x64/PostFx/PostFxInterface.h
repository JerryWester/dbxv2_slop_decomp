#pragma once
// XG::PostFx::PostFxInterface: the post effect pass (built on YEBIS).
#include <cstring>
#include "XG/Api.h"
#include "XG/Monitor.h"
#include "XG/Singleton.h"
#include "Eva/EmShaderContext.h"
#include "PostFx/PostFxState.h"

namespace PPFX {
// The allocator interface of the middleware, from the RTTI and the vtable of
// PostFxMemoryAllocator. GUESS: the meaning of the slots.
class CPfxMemoryAllocator {
public:
    CPfxMemoryAllocator();                            // 0x18007a4c0, middleware, not read
    virtual void vf00();                              // 0x18007a520, middleware, not read
    virtual void* Alloc(unsigned __int64 size) = 0;   // +0x08
    virtual void Free(void* p) = 0;                   // +0x10
};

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

// Lets the middleware allocate from the heap of the engine. GUESS: names of
// the two functions.
class PostFxMemoryAllocator : public PPFX::CPfxMemoryAllocator {
public:
    PostFxMemoryAllocator() {}
    void* Alloc(unsigned __int64 size) override;  // 0x18006b1d0
    void Free(void* p) override;                  // folded: 0x180021660
    virtual ~PostFxMemoryAllocator() {}           // in ??_G 0x18006b1f0
};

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

// GUESS: fields; only the values the constructor 0x18006b230 stores are known.
struct PostFxContextInitDescInner {
    struct Range {
        Range() { Set(-1, -1); }
        void Set(int first_, int last_) {
            first = first_;
            last = last_;
        }
        int first, last;
    };

    PostFxContextInitDescInner() {
        unk00 = 1;
        unk04 = 0;
        unk08 = nullptr;
        unk10 = nullptr;
        unk18 = nullptr;
        unk20 = nullptr;
        unk28 = nullptr;
        unk30 = true;
        unk34 = -1;
        unk38 = 1;
        unk3c = 0;
        unk40 = 0;
        unk44 = 0;
        unk48 = 0;
        unk4c = 0;
        unk50 = nullptr;
        unk58 = nullptr;
        unk60 = 0.25f;
        unk64 = 0.0f;
        unk68 = true;
        unk69 = true;
        unk6c = 8;
        unk70 = 0.25f;
        unk74 = 0.0f;
        unk78 = 1;
        unk7c = 0;
        unk80 = nullptr;
        unk88 = -1;
        unk8c = -1;
        unkc8 = 0;
        unkcc = -1;
        unkd0 = 0.85f;
        unkd4 = 0.75f;
        unkd8 = 0.0f;
        unkdc = 1.0f;
        unke0 = 1.0f;
        unke4 = 0.0f;
        unke8 = 0;
        unkec = false;
        for (int i = 0; i < 7; ++i) unk90[i].Set(-1, -1);
        unkf0 = nullptr;
        unkf8 = nullptr;
        unk100 = nullptr;
        unk108 = 0;
        unk10c = 0x100;
        unk110 = false;
        unk114 = 0;
    }

    unsigned int unk00;  // set to config.flags in Initialize
    int unk04;
    void* unk08;
    void* unk10;
    void* unk18;
    void* unk20;
    void* unk28;
    bool unk30;
    int unk34, unk38, unk3c, unk40, unk44;
    unsigned int unk48;  // set to 1920 in Initialize
    int unk4c;
    void* unk50;
    void* unk58;
    float unk60, unk64;
    bool unk68, unk69;
    int unk6c;
    float unk70, unk74;
    int unk78, unk7c;
    void* unk80;
    int unk88, unk8c;
    Range unk90[7];
    int unkc8, unkcc;
    float unkd0, unkd4, unkd8, unkdc, unke0, unke4;
    int unke8;
    bool unkec;
    void* unkf0;
    void* unkf8;
    void* unk100;
    int unk108, unk10c;
    bool unk110;
    int unk114;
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
          ctrlr_data(),
          frame_per_sec(60.0f),
          rendering_enable(true) {}
    void* tex_buf;                           // 0x00 (+0x2b0)
    unsigned int tex_width;                  // 0x08 (+0x2b8)
    unsigned int tex_height;                 // 0x0c (+0x2bc)
    unsigned char clear_feedback_requested;  // 0x10 (+0x2c0)
    unsigned char uses_opt_depth_factor;     // 0x11 (+0x2c1)
    unsigned char pad12[6];                  // 0x12 (+0x2c2)
    PostFxDataList_Yebis ctrlr_data;         // 0x18 (+0x2c8) the elements of the frame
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
    PostFxInitConfig& operator=(const PostFxInitConfig& other);
    void Copy(const PostFxInitConfig& other);  // GUESS: name; the assignment calls it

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
    int has_result_buffer;                                 // 0x18 (inferred)
    unsigned int last_result_buffer;                       // 0x1c (inferred)
    unsigned int last_result_texture;                      // 0x20 (inferred)
    int output_to_system_flag0;                            // 0x24 (inferred)
    int output_to_system_flag1;                            // 0x28 (inferred)
    unsigned int screen_color[SCREEN_MAX];                 // 0x2c
    unsigned int screen_color2[SCREEN_MAX];                // 0x4c
    unsigned int screen_depth[SCREEN_MAX];                 // 0x6c
    int output_to_temp_flag;                               // 0x8c (inferred)
    unsigned int last_hud_chara_edge_line_buffer;          // 0x90 (inferred)
    unsigned int last_hud_chara_edge_line_texture;         // 0x94 (inferred)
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

// GUESS: the values, from the coordinates they are mapped to.
enum PfxRadialBlurCoordinateSys {
    PFX_RADIAL_BLUR_COORD_WORLD = 0,
    PFX_RADIAL_BLUR_COORD_VIEW = 1,
    PFX_RADIAL_BLUR_COORD_CLIP = 2,
};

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
    static void setRadialBlurParam(PPFX::IPfxContext_Dx11* context, PfxRadialBlurCoordinateSys coord_sys,
                                   const Eva::EmVector& center, float angle, const PostFxCameraState& camera);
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
