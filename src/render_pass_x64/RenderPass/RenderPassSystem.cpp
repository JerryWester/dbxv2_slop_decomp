// The core of the render pass: how a task state is applied and restored, the
// samplers and technique table the tasks share, the start of a frame and a few
// task procedures. GUESS: file boundary and the names marked in RenderPass.h.
#include "Afx/IFramework.h"
#include "Eva/EmCamera.h"
#include "Eva/EmCanvas.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmSampler.h"
#include "Eva/EmShader.h"
#include "Eva/EmShaderContext.h"
#include "Eva/EmTask.h"
#include "Game/Common/System/RenderSettings.h"
#include "RenderPass/RenderPass.h"
#include "RenderPass/TaskStatePool.h"

namespace XG {
namespace RenderPass {

using namespace Eva;

// Render pass globals (see TaskState and RenderLod).
extern "C" int dat_1816e5ba8;
extern "C" int dat_1816e5bac;
extern "C" int dat_1816e5ff4;
extern "C" int dat_1816e5ff8;
extern "C" float dat_181663310;
extern "C" float dat_181663314;
extern "C" unsigned int dat_1816e5cb8;
extern "C" int dat_1816e5cbc;
extern "C" unsigned int dat_1816e5ffc;
extern "C" int dat_1816e5cc0[];
extern "C" CanvasHelperBase* dat_1816e6000;
extern "C" unsigned int dat_1816c8a28;  // GUESS: the clear color of ClearDesc::unk00

static const unsigned int INVALID_HANDLE = 0xffffffff;

static inline int techIndex(int id) { return GetTechIndex((RenderTechniqueId)id); }

// ---------------------------------------------------------------------------
// Viewports

// The whole canvas.
void MakeCanvasViewport(EmViewportRange& range, const EmCanvas* canvas) {
    unsigned int width, height;
    canvas->GetPixelSizeRT(width, height);
    range.x = 0;
    range.y = 0;
    range.width = width;
    range.height = height;
    range.min_z = 0.0f;
    range.max_z = 1.0f;
}

// A part of the canvas for the current level of detail.
void MakeCanvasViewportScaled(EmViewportRange& range, const EmCanvas* canvas, float scale_x, float scale_y) {
    unsigned int width, height;
    canvas->GetPixelSizeRT(width, height);
    range.x = 0;
    range.y = 0;
    range.width = (unsigned int)((float)width * scale_x);
    range.height = (unsigned int)((float)height * scale_y);
    range.min_z = 0.0f;
    range.max_z = 1.0f;
}

static __forceinline void clearViewport(EmViewportRange& range) {
    range.x = 0;
    range.y = 0;
    range.width = 0;
    range.height = 0;
    range.min_z = 0.0f;
    range.max_z = 0.0f;
}

static __forceinline bool isCanvas(unsigned int handle) { return handle != 0 && handle != INVALID_HANDLE; }

// Sets the viewport that belongs to a target.
void SetTargetViewport(EmDrawContext* context, const TargetDesc& target, int full_screen) {
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    EmCanvasPortfolio* portfolio = EmCanvasPortfolio::GetInstance();
    if (isCanvas(target.color)) {
        const EmCanvas* canvas = portfolio->GetCanvas(target.color);
        EmDraw* draw = EmDraw::GetInstance();
        EmViewportRange range;
        if (!full_screen) {
            unsigned int width, height;
            draw->GetFullScreenSize(width, height);
            clearViewport(range);
            if (GetLodViewportEnable() && GetRenderLodLevel() &&
                (target.unk04 || (target.unk08 && GetRenderLodLowRezEnable()))) {
                float scale_x, scale_y;
                GetLodViewportScale(scale_x, scale_y);
                MakeCanvasViewportScaled(range, canvas, scale_x, scale_y);
            } else {
                MakeCanvasViewport(range, canvas);
            }
        } else {
            unsigned int width, height;
            draw->GetFullScreenSize(width, height);
            // The depth range is reversed.
            range.x = 0;
            range.y = 0;
            range.width = width;
            range.height = height;
            range.min_z = 1.0f;
            range.max_z = 0.0f;
        }
        device->SetViewport(range);
    }
    if (isCanvas(target.depth)) {
        const EmCanvas* canvas = portfolio->GetCanvas(target.depth);
        EmViewportRange range;
        clearViewport(range);
        unsigned int width, height;
        EmDraw::GetInstance()->GetFullScreenSize(width, height);
        if (!target.color) {
            if (GetLodViewportEnable() && GetRenderLodLevel() &&
                (target.unk04 || (target.unk08 && GetRenderLodLowRezEnable()))) {
                float scale_x, scale_y;
                GetLodViewportScale(scale_x, scale_y);
                MakeCanvasViewportScaled(range, canvas, scale_x, scale_y);
            } else {
                MakeCanvasViewport(range, canvas);
            }
            device->SetViewport(range);
        }
    }
}

// ---------------------------------------------------------------------------
// Task states

static __forceinline void setTargetCanvases(EmDrawContext* context, const TargetDesc& target) {
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    EmCanvasPortfolio* portfolio = EmCanvasPortfolio::GetInstance();
    if (target.color != INVALID_HANDLE) {
        if (target.color) {
            portfolio->GetCanvas(target.color)->SetRenderTarget(context, 0);
            if (target.unk10 != INVALID_HANDLE)
                portfolio->GetCanvas(target.unk10)->SetRenderTarget(context, 1);
            else
                device->SetRenderTarget(1, nullptr);
        } else {
            device->SetRenderTarget(0, nullptr);
        }
    }
    if (target.depth != INVALID_HANDLE) {
        if (target.depth)
            portfolio->GetCanvas(target.depth)->SetDepthStencil(context);
        else
            device->SetDepthStencil(nullptr);
    }
}

static __forceinline void applyTarget(EmDrawContext* context, const TargetDesc& target) {
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    if (target.unk00)
        device->ResetRenderTarget();
    else
        setTargetCanvases(context, target);
    device->ApplyRenderTarget();
}

static __forceinline void applyTargetViewport(EmDrawContext* context, const TargetDesc& target) {
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    Afx::IFramework* framework = Afx::IFramework::GetInstance();
    if (target.unk00) {
        EmViewportRange range;
        clearViewport(range);
        MakeDefaultViewport(range, framework->GetViewportX(), framework->GetViewportY(),
                            framework->GetViewportWidth(), framework->GetViewportHeight());
        device->SetViewport(range);
    } else {
        SetTargetViewport(context, target, 0);
    }
}

void StateBlock::Apply(EmDrawContext* context) {
    if (!m_flags) return;
    EmCanvasPortfolio* portfolio = EmCanvasPortfolio::GetInstance();
    if (m_flags & 0x10000) {
        // The two canvases are looked up and not used.
        context->GetGeDeviceContext();
        EmCanvasPortfolio* canvases = EmCanvasPortfolio::GetInstance();
        if (m_unk134 != INVALID_HANDLE && m_unk138 != INVALID_HANDLE) {
            canvases->GetCanvas(m_unk134);
            canvases->GetCanvas(m_unk138);
        }
    }
    if (m_flags & 1) applyTarget(context, m_target);
    if (m_flags & 1) applyTargetViewport(context, m_target);
    EmViewportRange saved;
    clearViewport(saved);
    if (m_flags & 8) {
        EmGeDeviceContext* device = context->GetGeDeviceContext();
        device->GetViewport(saved);
        device->SetViewport(reinterpret_cast<EmViewportRange&>(m_viewport));
    } else if (m_flags & 0x10) {
        EmGeDeviceContext* device = context->GetGeDeviceContext();
        Afx::IFramework* framework = Afx::IFramework::GetInstance();
        device->GetViewport(saved);
        EmViewportRange range;
        clearViewport(range);
        range.x = 0;
        range.y = 0;
        range.width = framework->GetScreenWidth();
        range.height = framework->GetScreenHeight();
        range.min_z = 0.0f;
        range.max_z = 1.0f;
        device->SetViewport(range);
    }
    if (m_flags & 2) {
        EmGeDeviceContext* device = context->GetGeDeviceContext();
        unsigned int color;
        float depth = 1.0f;
        if (m_clear.unk00) {
            color = dat_1816c8a28;
        } else {
            color = m_clear.color;
            depth = m_clear.depth;
        }
        device->ClearBuffer(m_clear.flags, color, depth, 0);
    }
    if (m_flags & 0x18) context->GetGeDeviceContext()->SetViewport(saved);
    if (m_flags & 4) {
        unsigned int width, height;
        EmDraw::GetInstance()->GetFullScreenSize(width, height);
        int lod_textures = GetLodViewportEnable() && GetRenderLodLevel() &&
                           (m_textures.unk00 || (m_textures.unk04 && GetRenderLodLowRezEnable()));
        SetLodViewportTextureEnable(lod_textures);
        for (unsigned int i = 0; i < m_textures.num; ++i) {
            const TextureDesc::Entry& entry = m_textures.entries[i];
            if (entry.canvas != INVALID_HANDLE) portfolio->SetTexture(context, entry.unk04, entry.canvas);
            EmSamplerMemoryPool* pool = EmSamplerMemoryPool::GetInstance();
            if (pool) pool->SetSampler(context, (GE::ShaderStage)4, entry.unk04, m_samplers[i]);
        }
    }
}

static __forceinline void setBlend(EmGeDeviceContext* device, unsigned int blend) {
    device->SetBlendState(0, reinterpret_cast<const GE::Blend&>(blend));
    device->SetBlendState(1, reinterpret_cast<const GE::Blend&>(blend));
}

void State::Begin(EmDrawContext* context) {
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->SetPriorityScene((EmPriorityScene)0);
    device->SetPrioritySubScene(m_task.priority);
    device->SetPriorityPass((EmPriorityPass)m_task.unk18);
    if (m_task.unk18 == 1 || m_task.unk18 == 3)
        device->SetPriorityUser(m_state_index * 4 + 4);
    else
        device->SetPriorityUser(0u);
    device->ApplyPriority();
    Apply(context);
    if (m_render_flags) {
        EmShaderContext* shader = context->GetShaderContext();
        if (m_render_flags & 1) device->SetZBufferState(m_raster.unk00, m_raster.unk04);
        if (m_render_flags & 2) {
            device->SetStencilBufferState(m_depth_stencil.unk00);
            device->SetStencilTestFunc(m_depth_stencil.unk04, (EmCmpType)m_depth_stencil.unk08,
                                       m_depth_stencil.unk0c, m_depth_stencil.unk10);
            device->SetStencilOperation((EmStencilOp)m_depth_stencil.unk14, (EmStencilOp)m_depth_stencil.unk18,
                                        (EmStencilOp)m_depth_stencil.unk1c);
        }
        if (m_render_flags & 4) {
            device->SetBlendState(0, reinterpret_cast<const GE::Blend&>(m_blend));
            device->SetBlendState(1, reinterpret_cast<const GE::Blend&>(m_blend));
        }
        if (m_render_flags & 8) device->SetCullMode((EmCullMode)m_unk2e8);
        if (m_render_flags & 0x10) {
            device->SetColorBufferMask(m_write_mask.unk00);
            device->SetColorBufferMaskMrt(m_write_mask.unk04, 1);
        }
        if (m_render_flags & 0x20) {
            EmMatrix view, projection;
            shader->GetViewMatrix(view);
            shader->GetProjectionMatrix(projection);
            EmFrustum frustum;
            frustum.SetPerspectiveLH(projection);
            context->SetFrustumCullingEnable(1, &frustum, &view);
        }
        if (m_render_flags & 0x80) shader->SetMrtGlareEnable(1, nullptr, nullptr, nullptr, 0);
        if (m_render_flags & 0x100) shader->SetMrtDepthEnable(1, nullptr, nullptr, 0);
    }
}

void State::End(EmDrawContext* context) {
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    EmShaderContext* shader = context->GetShaderContext();
    if (m_render_flags & 0x40) {
        device->SetPrioritySubScene(m_task.priority);
        device->SetPriorityPass((EmPriorityPass)0xf);
        device->SetPriorityUser(0u);
        device->ApplyPriority();
    }
    if (m_task.unk18 == 1 || m_task.unk18 == 3) {
        device->SetPriorityUser(m_state_index * 4 + 7);
        device->ApplyPriority();
    }
    SecondaryBlock().Apply(context);
    if (m_render_flags) {
        if (m_render_flags & 1) device->SetZBufferState(1, 1);
        if (m_render_flags & 2) {
            device->SetStencilBufferState(0);
            device->SetStencilTestFunc(0, (EmCmpType)8, 0xffffffff, 0xffffffff);
            device->SetStencilOperation((EmStencilOp)1, (EmStencilOp)1, (EmStencilOp)1);
        }
        if (m_render_flags & 4) setBlend(device, 0x1220122);
        if (m_render_flags & 8) device->SetCullMode((EmCullMode)2);
        if (m_render_flags & 0x10) {
            device->SetColorBufferMask(0xf);
            device->SetColorBufferMaskMrt(0xf, 1);
        }
        if (m_render_flags & 0x20) context->SetFrustumCullingEnable(0, nullptr, nullptr);
        if (m_render_flags & 0x80) shader->SetMrtGlareEnable(0, nullptr, nullptr, nullptr, 0);
        if (m_render_flags & 0x100) shader->SetMrtDepthEnable(0, nullptr, nullptr, 0);
    }
    device->SetPriorityScene((EmPriorityScene)0);
    device->SetPrioritySubScene(0x1e);
    device->SetPriorityPass((EmPriorityPass)0);
    device->SetPriorityUser(0u);
    device->ApplyPriority();
}

// ---------------------------------------------------------------------------
// Task procedures

static inline RenderTaskWork* getWork(EmTask& task) { return static_cast<RenderTaskWork*>(task.GetWork()); }

void taskProcSSReflectionMerge(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    context->GetGeDeviceContext();
    BeginRender(context, work);
    {
        PostParam& param = GetTaskState(work->state_index)->m_post;
        EmTechniqueContainer::GetInstance()->ApplyTechnique(context, 0x34);
        float screen_width, screen_height, width, height;
        GetScreenSizeByMode(screen_width, screen_height, width, height, &param);
        SetSampler(context, 0, 0x3c, 4);
        DrawRectangleBase(context, screen_width, screen_height, width, height, 0.0f, 0.0f);
    }
    EndRender(context, work);
}

void taskProcLowRezBlur(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    context->GetGeDeviceContext();
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    BeginRender(context, work);
    {
        LowRezBlurParam& param = GetTaskState(work->state_index)->m_low_rez_blur;
        float offset_u = param.offset_u;
        float offset_v = param.offset_v;
        SetSampler(context, 0, 0x3c, 4);
        techniques->ApplyTechnique(context, techIndex(0x10));
        float screen_width, screen_height, width, height;
        GetScreenSizeByMode(screen_width, screen_height, width, height, &param.post);
        DrawRectangleOffsetUV(context, screen_width, screen_height, width, height, offset_u, offset_v, 0.0f, 0.0f);
    }
    EndRender(context, work);
}

void taskProcDepthToDepth(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    context->GetShaderContext();
    context->GetGeDeviceContext();
    BeginRender(context, work);
    {
        PostParam& param = GetTaskState(work->state_index)->m_post;
        EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
        techniques->ApplyTechnique(context, techIndex(0x32));
        SetSampler(context, 0, 0x3e, 4);
        float screen_width, screen_height, width, height;
        GetScreenSizeByMode(screen_width, screen_height, width, height, &param);
        DrawRectangleBaseZWrite(context, screen_width, screen_height, width, height, 0.0f, 0.0f);
    }
    EndRender(context, work);
}

void taskProcChangeRenderTarget(EmTask& task) {
    RenderTaskWork* work = getWork(task);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    context->GetGeDeviceContext();
    BeginRender(context, work);
    EndRender(context, work);
}

// ---------------------------------------------------------------------------
// Samplers

// D3D style values of a SamplerSetting to those of the library.
static __forceinline unsigned int convertAddress(unsigned int address) {
    switch (address) {
    case 1: return 1;
    case 2: return 2;
    case 3: return 3;
    case 4: return 4;
    default: return 1;
    }
}

static __forceinline unsigned int convertFilter(unsigned int filter) {
    switch (filter) {
    case 0: return 0;
    case 1: return 1;
    case 2: return 2;
    case 3: return 1;
    default: return 0;
    }
}

static __forceinline void setSamplerDesc(GE::SamplerCreationDesc& desc, const unsigned int& address_u,
                                         const unsigned int& address_v, const unsigned int& filter_min,
                                         const unsigned int& filter_mag, const unsigned int& filter_mip) {
    desc.address_u = convertAddress(address_u);
    desc.address_v = convertAddress(address_v);
    desc.filter_min = convertFilter(filter_min);
    desc.filter_mag = convertFilter(filter_mag);
    desc.filter_mip = convertFilter(filter_mip);
}

SamplerDesc::SamplerDesc(unsigned int address_u_, unsigned int address_v_, unsigned int filter_min_,
                         unsigned int filter_mag_, unsigned int filter_mip_) {
    setSamplerDesc(*this, address_u_, address_v_, filter_min_, filter_mag_, filter_mip_);
}

// The samplers of the render pass: the created ones and, from
// SAMPLER_DEFAULT on, the ones every task can use. GUESS: names.
class SamplerList {
public:
    enum { SAMPLER_NUM = 0x40, SAMPLER_DEFAULT = 0x3c, SAMPLER_DEFAULT_NUM = 3 };

    SamplerList();
    ~SamplerList();
    unsigned int Add(const GE::SamplerCreationDesc& desc);
    void Release();
    void Reset();
    void SetSampler(EmDrawContext* context, unsigned int slot, unsigned int index, unsigned int stage);

private:
    __forceinline void create(unsigned int index, const GE::SamplerCreationDesc& desc) {
        if (index < SAMPLER_NUM) {
            EmSamplerMemoryPool* pool = EmSamplerMemoryPool::GetInstance();
            if (pool) m_handles[index] = pool->CreateAddSampler(desc);
        }
    }
    __forceinline void release() {
        EmSamplerMemoryPool* pool = EmSamplerMemoryPool::GetInstance();
        if (pool) {
            for (unsigned int i = 0; i < SAMPLER_NUM; ++i) pool->SafeRemove(m_handles[i]);
            m_num = INVALID_HANDLE;
        }
    }

    unsigned int m_num;                   // 0x000
    unsigned int m_handles[SAMPLER_NUM];  // 0x004
};
extern "C" SamplerList dat_1816e5bb0;
extern "C" SamplerSetting dat_1816632d0[];

SamplerList::SamplerList() {
    m_num = INVALID_HANDLE;
    for (unsigned int i = 0; i < SAMPLER_NUM; ++i) m_handles[i] = INVALID_HANDLE;
}

SamplerList::~SamplerList() {
    EmSamplerMemoryPool* pool = EmSamplerMemoryPool::GetInstance();
    for (unsigned int i = 0; i < SAMPLER_NUM; ++i) {
        if (m_handles[i] != INVALID_HANDLE && pool) pool->SafeRemove(m_handles[i]);
    }
}

SamplerList dat_1816e5bb0;  // initializer 0x180001160

unsigned int SamplerList::Add(const GE::SamplerCreationDesc& desc) {
    if (m_num < SAMPLER_DEFAULT && m_handles[m_num] == INVALID_HANDLE) {
        create(m_num, desc);
        return m_num++;
    }
    return 0;
}

void SamplerList::Release() { release(); }

void SamplerList::Reset() {
    release();
    if (EmSamplerMemoryPool::GetInstance()) {
        for (unsigned int i = 0; i < SAMPLER_DEFAULT_NUM; ++i) {
            const SamplerSetting& setting = dat_1816632d0[i];
            GE::SamplerCreationDesc desc;
            setSamplerDesc(desc, setting.address_u, setting.address_v, setting.filter_min, setting.filter_mag,
                           setting.filter_mip);
            unsigned int index = SAMPLER_DEFAULT + i;
            if (index < SAMPLER_NUM && m_handles[index] == INVALID_HANDLE) create(index, desc);
        }
        m_num = 0;
    }
}

void SamplerList::SetSampler(EmDrawContext* context, unsigned int slot, unsigned int index, unsigned int stage) {
    if (index < SAMPLER_NUM && m_handles[index] != INVALID_HANDLE) {
        EmSamplerMemoryPool* pool = EmSamplerMemoryPool::GetInstance();
        if (pool) pool->SetSampler(context, (GE::ShaderStage)stage, slot, m_handles[index]);
    }
}

void AddSampler(const SamplerDesc& desc) { dat_1816e5bb0.Add(desc); }
void DestroySamplers() { dat_1816e5bb0.Release(); }
void ClearSamplerSettings() { dat_1816e5bb0.Reset(); }
void SetSampler(EmDrawContext* context, unsigned int slot, unsigned int sampler, unsigned int stage) {
    dat_1816e5bb0.SetSampler(context, slot, sampler, stage);
}

// ---------------------------------------------------------------------------
// The render pass

ColorFilterParam::ColorFilterParam()
    : enable(1), unk04(2.0f), unk08(0.0f), unk0c(-1.0f), unk10(2.0f), unk14(2.0f), unk18(2.0f), unk1c(-0.2f),
      unk20(-0.2f), unk24(-0.2f), unk28(0.5f) {}

// GUESS: a technique the render pass looks up by name.
struct TechniqueName {
    const char* name;
    RenderTechniqueId id;
};
extern "C" const TechniqueName dat_1805a5de0[];
static const int TECHNIQUE_NUM = 205;

void Initialize() {
    for (int i = 0; i < TECHNIQUE_NUM; ++i) dat_1816e5cc0[i] = -1;
    dat_1816e5cb8 = 0;
    dat_1816e5cbc = 0;
    dat_1816e5ff4 = 0;
    dat_1816e5ff8 = 0;
    dat_181663310 = 1.0f;
    dat_181663314 = 1.0f;
    dat_1816e5ffc = 0;
    resetTaskStates();
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    Game::Common::System::RenderSettingDesc desc;
    Game::Common::System::RenderSettings::GetDesc(desc);
    // The last one needs the enhanced graphics.
    int num = TECHNIQUE_NUM - 1 + (desc.unk2c ? 1 : 0);
    for (int i = 0; i < num; ++i) dat_1816e5cc0[i] = techniques->GetIndex(dat_1805a5de0[i].name);
}

void Finalize() {
    if (dat_1816e6000) {
        dat_1816e6000->Release(false);
        dat_1816e6000 = nullptr;
    }
}

CanvasHelperBase* GetCanvasHelper() { return dat_1816e6000; }
void SetCanvasHelper(CanvasHelperBase* helper) { dat_1816e6000 = helper; }
void SetLodViewportTextureEnable(int enable) { dat_1816e5ff8 = enable; }

void Stop(IEmTaskSystem* task_system) {
    if (task_system) 
        task_system->ReleaseGroup(dat_1816e5ba8, dat_1816e5bac, IEmTaskSystem::kGroupEval_Any);
}

static __forceinline void beginPass(EmGeDeviceContext* device, unsigned int pass) {
    device->SetPriorityPass((EmPriorityPass)pass);
    device->SetPriorityUser(0u);
    device->ApplyPriority();
}

static __forceinline void endPass(EmGeDeviceContext* device) {
    device->SetPriorityUser(0xfffffu);
    device->ApplyPriority();
}

// Sets the blend state of the translucent passes of a sub scene. GUESS: name.
void SetupTranslucentPasses(EmDrawContext* context, EmPriorityScene scene, unsigned int sub_scene) {
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->SetPriorityScene(scene);
    device->SetPrioritySubScene(sub_scene);
    int enable, write;
    device->GetZBufferState(enable, write);

    beginPass(device, 7);
    setBlend(device, 0x2210225);
    device->SetZBufferState(enable, 0);
    endPass(device);
    setBlend(device, 0x1220122);
    device->SetZBufferState(enable, write);

    beginPass(device, 8);
    setBlend(device, 0x2650265);
    device->SetZBufferState(enable, 0);
    endPass(device);
    setBlend(device, 0x1220122);
    device->SetZBufferState(enable, write);

    beginPass(device, 6);
    setBlend(device, 0x6210625);
    endPass(device);
    setBlend(device, 0x1220122);

    beginPass(device, 4);
    setBlend(device, 0x1210122);
    endPass(device);
    setBlend(device, 0x1220122);

    device->SetPriorityScene((EmPriorityScene)0);
    device->SetPrioritySubScene(device->GetSystemPrioritySubScene((EmSystemPrioritySubSceneId)0));
    device->SetPriorityPass((EmPriorityPass)0);
    device->SetPriorityUser(0u);
    device->ApplyPriority();
}

// What a sub scene of a frame is used for. GUESS: names.
struct SubSceneDesc {
    unsigned int flags;
    int unk04;
    const char* name;
};
static const int SUB_SCENE_NUM = 0x40;
extern "C" SubSceneDesc dat_181663328[SUB_SCENE_NUM];
extern "C" SubSceneDesc dat_181663728[SUB_SCENE_NUM];

static __forceinline void setSystemSubScene(EmGeDeviceContext* device, int id, unsigned int sub_scene) {
    device->SetSystemPrioritySubScene((EmSystemPrioritySubSceneId)id, sub_scene);
}

static __forceinline int isLodViewport() {
    unsigned int width, height;
    EmDraw::GetInstance()->GetFullScreenSize(width, height);
    int enabled = 0;
    if (height >= 720) enabled = dat_1816e5ff4;
    return enabled;
}

void BeginFrame(EmDrawContext* context, unsigned int arg) {
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->ApplyPrioritySet((EmPriorityScene)0, 0, (EmPriorityPass)0, (EmPriorityUser)0);
    for (int i = 0; i < SUB_SCENE_NUM; ++i) {
        const SubSceneDesc& desc = arg != 0 ? dat_181663728[i] : dat_181663328[i];
        unsigned int flags = desc.flags;
        if (flags & 1) {
            setSystemSubScene(device, 0, i);
        } else if (flags & 4) {
            setSystemSubScene(device, 2, i);
        } else if (flags & 8) {
            setSystemSubScene(device, 3, i);
        } else if (flags & 0x10) {
            setSystemSubScene(device, 4, i);
            SetupTranslucentPasses(context, (EmPriorityScene)0, i);
        } else if (flags & 0x20) {
            setSystemSubScene(device, 5, i);
            SetupTranslucentPasses(context, (EmPriorityScene)0, i);
        } else if (flags & 0x40) {
            setSystemSubScene(device, 0xe, i);
        } else if (flags & 2) {
            setSystemSubScene(device, 1, i);
        } else if (flags & 0x80) {
            setSystemSubScene(device, 6, i);
        } else if (flags & 0x100) {
            setSystemSubScene(device, 0xd, i);
        } else if (flags & 0x200) {
            setSystemSubScene(device, 0xc, i);
        } else if (flags & 0x400) {
            setSystemSubScene(device, 0xa, i);
        } else if (flags & 0x800) {
            setSystemSubScene(device, 0xb, i);
        } else if (flags & 0x1000) {
            setSystemSubScene(device, 8, i);
        }
        if (desc.flags & 0x10000) device->SetAlphaBlendPriority((EmPriorityScene)0, i);
    }

    EmShaderContext* shader = context->GetShaderContext();
    if (isLodViewport() && dat_1816e5cb8 > 0) {
        EmVector viewport(dat_181663310, dat_181663314, 1.0f / dat_181663310, 1.0f / dat_181663314);
        shader->SetLodViewportEnable(1, &viewport, 1);
    } else {
        EmVector viewport(1.0f, 1.0f, 1.0f, 1.0f);
        shader->SetLodViewportEnable(0, &viewport, 1);
    }
}

}  // namespace RenderPass
}  // namespace XG
