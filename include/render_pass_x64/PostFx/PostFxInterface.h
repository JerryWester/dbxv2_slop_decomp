#pragma once
// XG::PostFx::PostFxInterface: the post effect pass (built on YEBIS). Only
// what the decompiled callers use is declared so far.
#include "XG/Api.h"
#include "XG/Singleton.h"
#include "Eva/EmShaderContext.h"

namespace XG {
namespace Eva { class EmDrawContext; class EmCamera; }
namespace PostFx {
struct PostFxState_Yebis;
class IPostFxDataCtrlr_Yebis;
class PostFxDataCtrlr_Yebis;
template <class State, class ICtrlr, class Ctrlr> class PostFxStateMgr;
typedef PostFxStateMgr<PostFxState_Yebis, IPostFxDataCtrlr_Yebis, PostFxDataCtrlr_Yebis> PostFxStateMgrYebis;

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
    PostFxInterface();
    virtual ~PostFxInterface();

    void Initialize(const PostFxInitConfig& config);
    void Finalize(int immediate);
    int IsInitialized() const { return m_initialized; }
    int SaveStates();
    int RestoreStates();
    void OnRenderFirst(Eva::EmDrawContext* context);
    void OnSyncRender();
    void SetScreenNum(unsigned int num);
    void SetActiveScreen(unsigned int screen);
    void SetBufferIndexAssignedScreen(unsigned int screen, unsigned int index);
    void SetFramePerSec(float fps);
    void UpdateCurFramePostFxState();
    void FeedbackCurFramePostFxState();
    PostFxStateMgrYebis* GetStateMgr() const { return m_state_mgr; }  // GUESS: name
    int UsesOptimizedDepthFactor() const;
    void SetDepthMapDepthFactorShaderConstant(Eva::EmDrawContext* context, Eva::EmPshConst reg);

private:
    PostFxInterface(const PostFxInterface&);
    PostFxInterface& operator=(const PostFxInterface&);

    unsigned char m_unk008[0x30];
    int m_initialized;  // 0x38
    unsigned char m_unk03c[0x254];
    PostFxStateMgrYebis* m_state_mgr;  // 0x290
    unsigned char m_unk298[0xd68];
};

}  // namespace PostFx
}  // namespace XG
