#pragma once
// XG::PostFx::PostFxInterface: the post effect pass (built on YEBIS).
#include "XG/Api.h"
#include "XG/Monitor.h"
#include "XG/Singleton.h"
#include "Eva/EmShaderContext.h"

namespace PPFX {
class IPfxContext_Dx11;
}  // namespace PPFX

namespace XG {
namespace Eva { class EmDrawContext; class EmCamera; }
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
    unsigned char data[0xa0];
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
          unk18(0),
          unk1c(0xffffffff),
          unk20(0xffffffff),
          unk24(1),
          unk28(1),
          unk8c(0),
          unk90(0xffffffff),
          unk94(0xffffffff),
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
    int unk18;                                 // 0x18
    unsigned int unk1c;                        // 0x1c
    unsigned int unk20;                        // 0x20
    int unk24;                                 // 0x24
    int unk28;                                 // 0x28
    unsigned int screen_color[SCREEN_MAX];     // 0x2c
    unsigned int screen_color2[SCREEN_MAX];    // 0x4c
    unsigned int screen_depth[SCREEN_MAX];     // 0x6c
    int unk8c;                                 // 0x8c
    unsigned int unk90;                        // 0x90
    unsigned int unk94;                        // 0x94
    const Eva::EmCamera* (*get_camera)();      // 0x98
    const Eva::EmCamera* (*get_prev_camera)(); // 0xa0
    float frame_rate;                          // 0xa8
    float unkac;                               // 0xac
    float unkb0;                               // 0xb0
    float unkb4;                               // 0xb4
    float unkb8;                               // 0xb8
    float unkbc;                               // 0xbc
};

class RENDERPASS_API PostFxInterface : public Singleton<PostFxInterface> {
public:
    enum PfxContextInitPhase {
        PFX_CONTEXT_INIT_NONE = 0,
        PFX_CONTEXT_INIT_REQUESTED = 1,
        PFX_CONTEXT_INIT_DONE = 2,
    };

    PostFxInterface();
    virtual ~PostFxInterface();

    static void InitializeYebisAllocator();

    void Initialize(const PostFxInitConfig& config);
    void Finalize(int immediate);
    int IsInitialized() const { return m_initialized; }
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
    void UpdateCurFramePostFxState();
    void FeedbackCurFramePostFxState();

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

protected:
    void finalizeImmediate();
    int checkAndResetFinalizeRequested();
    unsigned int getAdditionalOutputBuffer();
    void getPostFxCameraState(PostFxCameraState& out) const { out = m_camera_state; }
    int isClearFeedbackRequested() const;
    int isOutputResultToSystemBuffer() const;
    int isOutputResultToTempBuffer() const;
    void setContextInitPhase(PfxContextInitPhase phase);
    void setCurrentFrameDepthFactorConstant(PostFxDepthFactorShaderConstant* c);
    void setFinalizeRequest(int req);
    int testContextInitPhase(PfxContextInitPhase phase) const;

    static int s_is_initialized_allocator;
    static PostFxMemoryAllocator s_ypfx_mem_allocator;

private:
    PostFxInterface(const PostFxInterface&);
    PostFxInterface& operator=(const PostFxInterface&);

    unsigned char m_unk008[0x08];
    Monitor m_monitor;                                           // 0x010
    int m_initialized;                                           // 0x038
    PfxContextInitPhase m_context_init_phase;                    // 0x03c
    int m_finalize_request;                                      // 0x040
    unsigned char m_unk044[0x184];
    int m_has_result_buffer;                                     // 0x1c8
    unsigned int m_last_result_buffer;                           // 0x1cc
    unsigned int m_last_result_texture;                          // 0x1d0
    int m_output_to_system_flag0;                                // 0x1d4
    int m_output_to_system_flag1;                                // 0x1d8
    unsigned int m_screen_output_cbuffer[8];                     // 0x1dc
    unsigned int m_screen_output_texture[8];                     // 0x1fc
    unsigned int m_screen_output_dbuffer[8];                     // 0x21c
    int m_output_to_temp_flag;                                   // 0x23c
    unsigned int m_last_hud_chara_edge_line_buffer;              // 0x240
    unsigned int m_last_hud_chara_edge_line_texture;             // 0x244
    unsigned char m_unk248[0x28];
    PPFX::IPfxContext_Dx11* m_ybs_pfx_context;                   // 0x270
    unsigned char m_unk278[0x18];
    PostFxStateMgrYebis* m_state_mgr;                            // 0x290
    unsigned char m_unk298[0x10];
    PostFxColorFilterStateMgrYebis* m_color_filter_state_mgr;    // 0x2a8
    unsigned char m_unk2b0[0x10];
    unsigned char m_clear_feedback_requested;                    // 0x2c0
    unsigned char m_unk2c1[0x17];
    float m_frame_per_sec;                                       // 0x2d8
    bool m_rendering_enable;                                     // 0x2dc
    unsigned char m_unk2dd[0x03];
    PostFxCameraState m_camera_state;                            // 0x2e0
    const Eva::EmCamera* (*m_camera_getter)();                   // 0x380
    const Eva::EmCamera* (*m_prev_camera_getter)();              // 0x388
    PostFxDepthFactorShaderConstant* m_current_depth_factor_constant;  // 0x390
    unsigned char m_unk398[0xc28];
    unsigned int m_screen_num;                                   // 0xfc0
    int m_screen_buffer_indices[8];                              // 0xfc4
    unsigned int m_active_screen;                                // 0xfe4
    unsigned char m_unkfe8[0x0c];
    unsigned int m_additional_output_buffer;                     // 0xff4
    unsigned char m_unkff8[0x08];
};

}  // namespace PostFx
}  // namespace XG
