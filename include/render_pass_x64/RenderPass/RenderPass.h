#pragma once
// Free functions of namespace XG::RenderPass (render_pass_x64.dll exports).
#include "XG/Api.h"
#include "GE/Resource.h"
#include "Eva/EmDrawContext.h"
#include <cstring>

namespace XG {
namespace Game { namespace Common {
class MainFrameCapture;
class SceneColorPaletteManager;
enum RenderColorBufferId : int;
enum RenderDepthBufferId : int;
} }
namespace Eva {
struct EmCanvasDesc;
struct EmViewportRange;
class EmDrawContext;
class EmTask;
class IEmTaskSystem;
enum EmResult : int;
enum EmCmpType : int;
}
namespace RenderPass {

struct RenderTaskWork {
    int state_index;                    // 0x00: index for GetTaskState
};

// Non-POD four scalar floats (no array): retail RenderMainFrameCapture has no /GS cookie.
// GUESS: field names from GetScreenSizeByMode.
struct PostParam {
    PostParam() : mode(1), width(0.0f), height(0.0f), target_width(0.0f), target_height(0.0f) {}
    int mode;                           // 0x00
    float width;                        // 0x04
    float height;                       // 0x08
    float target_width;                 // 0x0c
    float target_height;                // 0x10
};

// GUESS: names. One pass of the blur of the low resolution effects.
struct LowRezBlurParam {
    PostParam post;                     // 0x00
    float offset_u;                     // 0x14
    float offset_v;                     // 0x18
};

// A task the render pass runs: function, name for the profiler, argument. GUESS names.
struct TaskEntry {
    void Set(void (*func_)(Eva::EmTask&), const char* name_, int arg_, int priority_, int unk18_) {
        func = func_;
        name = name_;
        arg = arg_;
        priority = priority_;
        unk18 = unk18_;
    }
    void (*func)(Eva::EmTask& task);    // 0x00
    const char* name;                   // 0x08
    int arg;                            // 0x10
    int priority;                       // 0x14 GUESS: a SubScenePriority
    int unk18;                          // 0x18
    int unk1c;                          // 0x1c, cleared by GetNextTaskState
};

// What a task renders into (State flag 1). GUESS: field names.
// StateBlock construction establishes invalid defaults for all three handles.
struct TargetDesc {
    TargetDesc() : unk00(0), unk04(0), unk08(0), color(0xffffffff), unk10(0xffffffff), depth(0xffffffff) {}
    int unk00;                          // 0x00
    int unk04;                          // 0x04
    int unk08;                          // 0x08
    unsigned int color;                 // 0x0c canvas
    unsigned int unk10;                 // 0x10
    unsigned int depth;                 // 0x14 canvas
};

// Sampler modes of a texture. The names are GUESSES after the Direct3D values,
// but the types are enums for certain: the compiler merges the default values
// of an entry into one vector store only when the members are enums.
enum TextureAddress { TextureAddress_Wrap = 1, TextureAddress_Mirror = 2, TextureAddress_Clamp = 3 };
enum TextureFilter { TextureFilter_None = 0, TextureFilter_Point = 1, TextureFilter_Linear = 2 };

// The canvases a task reads as textures (State flag 4), with the sampler
// state of each. GUESS: names.
struct TextureDesc {
    struct Entry {
        Entry() : canvas(0xffffffff), unk04(0), address_u(TextureAddress_Wrap), address_v(TextureAddress_Wrap),
                  filter_min(TextureFilter_Linear), filter_mag(TextureFilter_Linear),
                  filter_mip(TextureFilter_Linear) {}
        explicit Entry(unsigned int canvas_)
            : canvas(canvas_), unk04(0), address_u(TextureAddress_Wrap), address_v(TextureAddress_Wrap),
                  filter_min(TextureFilter_Linear), filter_mag(TextureFilter_Linear), filter_mip(TextureFilter_Linear) {}
        unsigned int canvas;            // 0x00
        unsigned int unk04;             // 0x04 the texture slot
        TextureAddress address_u;       // 0x08
        TextureAddress address_v;       // 0x0c
        TextureFilter filter_min;       // 0x10
        TextureFilter filter_mag;       // 0x14
        TextureFilter filter_mip;       // 0x18
    };

    // MakeTask (0x180017a80) initializes the eight entries inline.
    TextureDesc() { unk00 = 0; unk04 = 0; num = 0; }
    void Add(const Entry& entry) { entries[num++] = entry; }

    int unk00;                          // 0x00
    int unk04;                          // 0x04
    unsigned int num;                   // 0x08
    Entry entries[8];                   // 0x0c
};

// How a task clears its target first (State flag 2). GUESS: names.
struct ClearDesc {
    // GUESS: the defaults; callers replace the color and the flags.
    ClearDesc() {
        unk00 = 0;
        color = 0;
        depth = 1.0f;
        flags = 0x3f;
    }
    // StateBlock construction (0x180074f50) stores depth before flags.
    ClearDesc(int unk00_, unsigned int color_, unsigned int flags_, float depth_) {
        unk00 = unk00_;
        color = color_;
        depth = depth_;
        flags = flags_;
    }
    int unk00;                          // 0x00
    unsigned int color;                 // 0x04
    unsigned int flags;                 // 0x08
    float depth;                        // 0x0c
};

// Stencil state of a task (State render flag 2). GUESS: names and meaning.
// Callers set the enable flag, the reference, the compare function, both masks
// and the pass operation. Only the defaults of unk14 and unk18 are confirmed.
// The member types are those of EmGeDeviceContext::SetStencilTestFunc and
// SetStencilOperation, which take them.
struct DepthStencilDesc {
    DepthStencilDesc()
        : unk00(0), unk04(0), unk08((Eva::EmCmpType)8), unk0c(0xff), unk10(0xff), unk14((Eva::EmStencilOp)1),
          unk18((Eva::EmStencilOp)1), unk1c((Eva::EmStencilOp)1) {}
    // The pool of task states starts with both masks full (0x180001180).
    explicit DepthStencilDesc(unsigned int mask)
        : unk00(0), unk04(0), unk08((Eva::EmCmpType)8), unk0c(mask), unk10(mask), unk14((Eva::EmStencilOp)1),
          unk18((Eva::EmStencilOp)1), unk1c((Eva::EmStencilOp)1) {}
    int unk00;
    int unk04;                          // reference
    Eva::EmCmpType unk08;               // compare function
    unsigned int unk0c;                 // read mask
    unsigned int unk10;                 // write mask
    Eva::EmStencilOp unk14;
    Eva::EmStencilOp unk18;
    Eva::EmStencilOp unk1c;
};

// The state of State render flag 1. GUESS: names; only zeroes are stored so far.
struct RasterDesc {
    RasterDesc() : unk00(0), unk04(0) {}
    int unk00;
    int unk04;
};

// Color write masks of a task (State render flag 0x10). GUESS: names.
struct WriteMaskDesc {
    int unk00;
    int unk04;
};

// GUESS: original block type name. Two 0x15c-byte blocks occupy each State.
class StateBlock {
public:
    StateBlock();                      // sub_180074f50

    // GUESS: names of the inline setters.
    void SetTarget(const TargetDesc& target) {
        m_flags |= 1;
        m_target = target;
    }
    void SetClear(const ClearDesc& clear) {
        m_flags |= 2;
        m_clear = clear;
    }
    void SetTextures(const TextureDesc& textures) {
        m_flags |= 4;
        m_textures = textures;
    }

    unsigned int m_flags;               // 0x000 which of the descs below are set
    TargetDesc m_target;                // 0x004
    TextureDesc m_textures;             // 0x01c
    ClearDesc m_clear;                  // 0x108
    struct ViewportDefaults {
        ViewportDefaults() : x(0), y(0), width(1280), height(720), min_depth(0.0f), max_depth(1.0f) {}
        int x, y;
        unsigned int width, height;
        float min_depth, max_depth;
    } m_viewport;                      // 0x118
    unsigned int m_unk130;              // left uninitialized by the constructor
    unsigned int m_unk134;
    unsigned int m_unk138;
    unsigned int m_samplers[8];         // 0x13c made from m_textures

    // Makes the samplers of m_textures. The scene states call it on the second
    // block of a State too, so it belongs to the block (sub_1800717f0).
    void CreateSamplers();
    // Sets the targets, viewport and textures and clears. GUESS: name.
    void Apply(Eva::EmDrawContext* context);
};

// The second block of a State. The initializer of the pool (0x180001180) calls
// the constructor of StateBlock for it.
struct SecondaryStateBlock {
    StateBlock m_secondary;             // 0x15c in State
};

// The render states of a task. GUESS: names. The setters are members of an
// object of their own: the callers' stores keep that order.
class RenderStateBlock {
public:
    RenderStateBlock() : m_raster(), m_depth_stencil(0xffffffff), m_blend(0x1220122), m_unk2e8(2) {
        m_write_mask.unk00 = 0xf;
        m_write_mask.unk04 = 0xf;
    }
    void SetRaster(const RasterDesc& raster) {
        m_render_flags |= 1;
        m_raster = raster;
    }
    void SetDepthStencil(const DepthStencilDesc& depth_stencil) {
        m_render_flags |= 2;
        m_depth_stencil = depth_stencil;
    }
    void SetBlend(unsigned int blend) {
        m_render_flags |= 4;
        m_blend = blend;
    }
    void SetUnk2e8(int value) {
        m_render_flags |= 8;
        m_unk2e8 = value;
    }
    void SetWriteMask(const WriteMaskDesc& mask) {
        m_render_flags |= 0x10;
        m_write_mask = mask;
    }

    // Offsets are those in State.
    unsigned int m_render_flags;        // 0x2b8 which of the states below are set
    union {
        int m_unk2bc[2];                // 0x2bc
        RasterDesc m_raster;            // 0x2bc
    };
    DepthStencilDesc m_depth_stencil;   // 0x2c4
    unsigned int m_blend;               // 0x2e4
    int m_unk2e8;
    WriteMaskDesc m_write_mask;         // 0x2ec
    unsigned int m_unk2f4;
};

// Per-task render state. Only the fields used so far are named.
class State : public StateBlock, public SecondaryStateBlock, public RenderStateBlock {
public:
    inline State();                     // in TaskStatePool.h, expanded in 0x180001180

    // GUESS: names. Apply and restore this state around a task's drawing
    // (BeginRender/EndRender forward to them).
    void Begin(Eva::EmDrawContext* context);
    void End(Eva::EmDrawContext* context);
    // The targets EndRender restores for the tasks that follow. GUESS: name.
    StateBlock& SecondaryBlock() { return m_secondary; }

    int m_state_index;                  // 0x2f8, assigned by GetNextTaskState
    unsigned int m_unk2fc;
    TaskEntry m_task;                   // 0x300 (0x20 bytes) set by the Make*RenderPassTaskState functions
    union {
        Game::Common::MainFrameCapture* m_main_frame_capture;  // 0x320
        Game::Common::SceneColorPaletteManager* m_color_palette;  // 0x320
        struct {
            PostParam m_post;           // 0x320
            int m_unk334;               // 0x334
        };
        LowRezBlurParam m_low_rez_blur;  // 0x320
        void (*m_pre_distortion_cb)(Eva::EmDrawContext*);  // 0x320
        struct {
            void* context;              // 0x320
            unsigned int cmd_id;        // 0x328
            int skip_target;            // 0x32c
            unsigned int cmd_active_view; // 0x330
        } m_postfx;
    };
    unsigned char m_unk340[0x60];        // 0x340..0x3a0, pool stride
};

// GUESS: values are not named yet.
enum SubScenePriority { };

// A named canvas created by the render pass.
class RENDERPASS_API CanvasInfo {
public:
    CanvasInfo();
    unsigned int GetHandle();
    void SetName(const char* name);

    char m_name[32];                    // 0x00
    unsigned int m_handle;              // 0x20 EmCanvasPortfolio handle
};

inline CanvasInfo::CanvasInfo() {
    m_name[0] = '\0';
    m_handle = 0xffffffff;
}

#pragma warning(push)
#pragma warning(disable : 4996)
inline void CanvasInfo::SetName(const char* name) {
    std::strncpy(m_name, name, sizeof(m_name));
}
#pragma warning(pop)

// The canvases of the render pass by color and depth buffer id.
class RENDERPASS_API CanvasInfoList {
public:
    ~CanvasInfoList() { Release(); }
    void Create(int color_count, int depth_count);
    void Release();
    CanvasInfo* GetColorBufferInfo(unsigned int id);
    unsigned int GetColorBufferInfoNum();
    CanvasInfo* GetDepthBufferInfo(unsigned int id);
    unsigned int GetDepthBufferInfoNum();
    void SetColorBufferInfo(unsigned int id, const CanvasInfo& info);
    void SetDepthBufferInfo(unsigned int id, const CanvasInfo& info);

private:
    struct BufferInfo;
    BufferInfo* m_color = nullptr;
    BufferInfo* m_depth = nullptr;
};

class RENDERPASS_API CanvasHelperBase {
public:
    CanvasHelperBase(const CanvasHelperBase& other);
    CanvasHelperBase& operator=(const CanvasHelperBase& other);

    virtual void Release(bool release_resources) = 0;
    CanvasInfoList* GetCanvasInfoList();

    CanvasInfoList m_list;              // 0x08

protected:
    CanvasHelperBase();
    virtual ~CanvasHelperBase();
};

inline CanvasHelperBase::CanvasHelperBase() = default;
inline CanvasHelperBase::CanvasHelperBase(const CanvasHelperBase& other) = default;
inline CanvasHelperBase::~CanvasHelperBase() = default;

template <class ColorBufferId, class DepthBufferId>
class CanvasHelper : public CanvasHelperBase {
public:
    CanvasHelper();
    CanvasHelper(const CanvasHelper& other);
    ~CanvasHelper() override;

    void Create(ColorBufferId color_count, DepthBufferId depth_count);
    void Release(bool direct) override;
    Eva::EmResult Add(ColorBufferId id, const char* name, const Eva::EmCanvasDesc& desc);
    Eva::EmResult Add(DepthBufferId id, const char* name, const Eva::EmCanvasDesc& desc);
    unsigned int GetHandleCB(ColorBufferId id);
    unsigned int GetHandleDB(DepthBufferId id);
    Eva::EmResult Swap(unsigned int handle, const Eva::EmCanvasDesc& desc);
};

// GUESS: name of the render pass's canvas helper global.
extern CanvasHelper<Game::Common::RenderColorBufferId, Game::Common::RenderDepthBufferId> g_canvas_helper;

// GUESS: names. The handle of a canvas, -1 when it was not created.
inline unsigned int GetColorBufferHandle(unsigned int id) {
    CanvasInfo* info = g_canvas_helper.m_list.GetColorBufferInfo(id);
    return info ? info->m_handle : 0xffffffff;
}
inline unsigned int GetDepthBufferHandle(unsigned int id) {
    CanvasInfo* info = g_canvas_helper.m_list.GetDepthBufferInfo(id);
    return info ? info->m_handle : 0xffffffff;
}

// Not exported. GUESS: names and what they do.
void Initialize();                                                  // creates the task state pool
void Finalize();
void ClearTaskStates();
void Start(Eva::IEmTaskSystem* task_system, unsigned int a, unsigned int b, unsigned int c);
void Stop(Eva::IEmTaskSystem* task_system);
void BeginFrame(Eva::EmDrawContext* context, unsigned int arg);
void EndFrame(Eva::EmDrawContext* context);
void DestroySamplers();
CanvasHelperBase* GetCanvasHelper();
void SetCanvasHelper(CanvasHelperBase* helper);
void SetLodViewportTextureEnable(int enable);
void CreateCanvases(int config, unsigned int width, unsigned int height);
void MakeCommonTaskStates(unsigned int screen_num);
void MakeSceneTaskStates(unsigned int screen_num);
void MakePostTaskStates(unsigned int screen_num);
void MakeMenuTaskStates(unsigned int screen_num);
// The scene image for the reflections (sub_18002ec30).
void MakeSSReflexImageTaskState(int arg, int priority, unsigned int source, unsigned int target_id, float width,
                                float height);
// Applies the state's targets and clears them.
void taskProcChangeRenderTarget(Eva::EmTask& task);
void taskProcSSReflectionMerge(Eva::EmTask& task);
void taskProcLowRezBlur(Eva::EmTask& task);
void taskProcDepthToDepth(Eva::EmTask& task);

// A sampler the render pass creates at Start. GUESS: names.
struct SamplerSetting {
    unsigned int address_u;
    unsigned int address_v;
    unsigned int filter_min;
    unsigned int filter_mag;
    unsigned int filter_mip;
};
extern SamplerSetting g_sampler_settings[4];

// A sampler description from the values of a SamplerSetting. GUESS: name.
struct SamplerDesc : GE::SamplerCreationDesc {
    SamplerDesc(unsigned int address_u, unsigned int address_v, unsigned int filter_min, unsigned int filter_mag,
                unsigned int filter_mip);
};
void ClearSamplerSettings();
void AddSampler(const SamplerDesc& desc);
// GUESS: name and arguments. Binds one of the render pass's
// samplers to a texture slot.
void SetSampler(Eva::EmDrawContext* context, unsigned int slot, unsigned int sampler, unsigned int count);

// The color filter of the last pass. GUESS: names.
struct ColorFilterParam {
    ColorFilterParam();
    int enable;    // 0x00
    float unk04;
    float unk08;
    float unk0c;
    float unk10;
    float unk14;
    float unk18;
    float unk1c;
    float unk20;
    float unk24;
    float unk28;
};
extern ColorFilterParam g_color_filter;  // dat_181663168

// Index of a render pass technique (see GetTechIndex). Values are not named yet.
enum RenderTechniqueId { };

RENDERPASS_API int GetLodViewportEnable();
RENDERPASS_API void GetLodViewportScale(float& x, float& y);
RENDERPASS_API int GetLodViewportTextureEnable();
RENDERPASS_API unsigned int GetRenderLodLevel();
RENDERPASS_API int GetRenderLodLowRezEnable();
RENDERPASS_API int GetTechIndex(RenderTechniqueId id);
RENDERPASS_API State* GetTaskState(int index);
RENDERPASS_API State* GetNextTaskState();
RENDERPASS_API void BeginRender(Eva::EmDrawContext* context, RenderTaskWork* work);
RENDERPASS_API void EndRender(Eva::EmDrawContext* context, RenderTaskWork* work);
RENDERPASS_API int IsRenderFlag(unsigned int flag);
RENDERPASS_API void GetScreenSize(unsigned int& width, unsigned int& height);
RENDERPASS_API void GetScreenSize(float& width, float& height);
RENDERPASS_API void GetScreenSizeByMode(float& x, float& y, float& w, float& h, PostParam* param);
// GUESS: name. A shared task procedure that blends a low resolution pass in.
void TaskProcBlendLowRez(Eva::EmTask& task);
// Rectangle helpers (DrawRectangle.cpp): a width x height quad at (x, y) in
// pixels of a screen_width x screen_height target, drawn as a triangle strip
// with an orthographic pixel projection.
RENDERPASS_API void DrawRectangleBase(Eva::EmDrawContext* context, float screen_width, float screen_height,
                                      float width, float height, float x, float y);
RENDERPASS_API void DrawRectangleBaseDebug(Eva::EmDrawContext* context, float screen_width, float screen_height,
                                           float width, float height, float x, float y);
RENDERPASS_API void DrawRectangleBaseDepthControl(Eva::EmDrawContext* context, float screen_width,
                                                  float screen_height, float width, float height, float x, float y,
                                                  int z_enable, int z_write);
RENDERPASS_API void DrawRectangleBaseUV2Scale1(Eva::EmDrawContext* context, float screen_width, float screen_height,
                                               float width, float height, float x, float y);
RENDERPASS_API void DrawRectangleBaseUV2Scale2(Eva::EmDrawContext* context, float screen_width, float screen_height,
                                               float width, float height, float x, float y);
RENDERPASS_API void DrawRectangleBaseUV2Scale2LowRez(Eva::EmDrawContext* context, float screen_width,
                                                     float screen_height, float width, float height, float x, float y);
RENDERPASS_API void DrawRectangleBaseZTest(Eva::EmDrawContext* context, float screen_width, float screen_height,
                                           float width, float height, float x, float y, Eva::EmCmpType cmp);
RENDERPASS_API void DrawRectangleBaseZTestWrite(Eva::EmDrawContext* context, float screen_width, float screen_height,
                                                float width, float height, float x, float y, Eva::EmCmpType cmp);
RENDERPASS_API void DrawRectangleBaseZWrite(Eva::EmDrawContext* context, float screen_width, float screen_height,
                                            float width, float height, float x, float y);
RENDERPASS_API void DrawRectangleColor(Eva::EmDrawContext* context, float screen_width, float screen_height,
                                       float width, float height, float x, float y, unsigned int color);
RENDERPASS_API void DrawRectangleOffsetUV(Eva::EmDrawContext* context, float screen_width, float screen_height,
                                          float width, float height, float offset_u, float offset_v, float x, float y);
RENDERPASS_API void DrawRectangleOffsetUVEdge(Eva::EmDrawContext* context, float screen_width, float screen_height,
                                              float width, float height, float offset_u, float offset_v, float x,
                                              float y);
RENDERPASS_API void DrawRectanglePosition(Eva::EmDrawContext* context, float screen_width, float screen_height,
                                          float width, float height);
RENDERPASS_API void DrawRectanglePositionDepth(Eva::EmDrawContext* context, float screen_width, float screen_height,
                                               float width, float height, float depth, int z_enable, int z_write);
RENDERPASS_API void MakeDefaultViewport(Eva::EmViewportRange& viewport, unsigned int x, unsigned int y,
                                        unsigned int width, unsigned int height);
// A quad given corner by corner: positions (scaled to the screen rectangle)
// then texture coordinates. GUESS: argument names.
RENDERPASS_API void DrawRectangleFine(Eva::EmDrawContext* context, float x, float y, float x0, float y0, float x1,
                                      float y1, float x2, float y2, float x3, float y3, float u0, float v0, float u1,
                                      float v1, float u2, float v2, float u3, float v3, float z, float w);

}  // namespace RenderPass
}  // namespace XG
