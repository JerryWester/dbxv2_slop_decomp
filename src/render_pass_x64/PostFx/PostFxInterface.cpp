// XG::PostFx::PostFxInterface
#include "XG/Heap.h"
#include "PostFx/PostFxInterface.h"
#include "Eva/EmCanvas.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmSampler.h"
#include "Eva/EmTask.h"
#include "Afx/IFramework.h"
#include "GE/Device.h"
#include "RenderPass/RenderPass.h"
#include "Game/Common/System/RenderSettings.h"
#include <new>
#include <cstring>

extern "C" long sub_18007a550(void* allocator);  // PPFX::SetMemoryAllocator
extern "C" int sub_18007a670();
extern "C" int sub_18007a6c0(PPFX::IPfxContext_Dx11* ctx, const void* dev_desc, int glare_q, int dof_q, unsigned int flags, const void* init_desc);
extern "C" void sub_18007b030(PPFX::IPfxContext_Dx11* ctx, unsigned int view);
extern "C" void sub_18007b210(PPFX::IPfxContext_Dx11* ctx, unsigned int flags);
extern "C" void sub_18007b290(PPFX::IPfxContext_Dx11* ctx, int a);
extern "C" void sub_18007b5f0(PPFX::IPfxContext_Dx11* ctx, float inv_fps);
extern "C" void sub_18007ba20(PPFX::IPfxContext_Dx11* ctx, void* out_range);
extern "C" float sub_18007ba70(PPFX::IPfxContext_Dx11* ctx);
extern "C" void sub_18007d220(PPFX::IPfxContext_Dx11* ctx, void* tex, unsigned int w, unsigned int h, unsigned int fmt, unsigned int sample_cnt, unsigned int sample_q);
extern "C" void sub_18007d2f0(PPFX::IPfxContext_Dx11* ctx, void* tex, unsigned int w, unsigned int h, unsigned int fmt);
extern "C" void sub_18007d400(PPFX::IPfxContext_Dx11* ctx, int slot, void* tex, unsigned int w, unsigned int h, unsigned int fmt, int a, float b, float c);
extern "C" void sub_18007cc70(PPFX::IPfxContext_Dx11* ctx, int slot, void* tex, unsigned int w, unsigned int h, unsigned int fmt, int a, const void* b, unsigned char c);

namespace XG {

template class Singleton<PostFx::PostFxInterface>;

namespace PostFx {

static const unsigned int INVALID_CANVAS = 0xffffffffu;

void PostFxInterface::InitializeYebisAllocator() {
    if (!s_is_initialized_allocator) {
        sub_18007a550(&s_ypfx_mem_allocator);
        s_is_initialized_allocator = 1;
    }
}

void PostFxInterface::Finalize(int immediate) {
    m_initialized = 0;
    if (m_screen_num != 1) {
        m_screen_num = 1;
        if (m_active_screen >= 1) {
            m_active_screen = 0;
        }
        for (unsigned int i = 0; i < m_screen_num; ++i) {
            m_screen_buffer_indices[i] = i;
        }
    }
    if (immediate) {
        finalizeImmediate();
    } else {
        MonitorLock lock(m_monitor);
        m_finalize_request = 2;
    }
}

unsigned int PostFxInterface::GetActiveScreen() {
    return m_active_screen;
}

unsigned int PostFxInterface::GetLastHudCharaEdgeLineBuffer() const {
    return (m_init_config.unk90 != INVALID_CANVAS)
        ? m_init_config.unk90
        : INVALID_CANVAS;
}

unsigned int PostFxInterface::GetLastHudCharaEdgeLineTexture() const {
    return (m_init_config.unk94 != INVALID_CANVAS)
        ? m_init_config.unk94
        : INVALID_CANVAS;
}

unsigned int PostFxInterface::GetLastPostFxResultBuffer() const {
    if (m_init_config.unk18 != 0 && m_init_config.unk20 != INVALID_CANVAS) {
        return m_init_config.unk1c;
    }
    return INVALID_CANVAS;
}

unsigned int PostFxInterface::GetLastPostFxResultTexture() const {
    if (m_init_config.unk18 != 0 && m_init_config.unk20 != INVALID_CANVAS) {
        return m_init_config.unk20;
    }
    return INVALID_CANVAS;
}

inline unsigned int PostFxInterface::GetScreenOutputCBuffer(unsigned int screen) const {
    if (m_initialized == 0 || m_context_init_phase != PFX_CONTEXT_INIT_DONE) {
        return INVALID_CANVAS;
    }
    if (screen >= m_screen_num) {
        return INVALID_CANVAS;
    }
    return m_init_config.screen_color[m_screen_buffer_indices[screen]];
}

unsigned int PostFxInterface::GetScreenOutputCBuffer() const {
    return GetScreenOutputCBuffer(m_active_screen);
}

inline unsigned int PostFxInterface::GetScreenOutputDBuffer(unsigned int screen) const {
    if (m_initialized == 0 || m_context_init_phase != PFX_CONTEXT_INIT_DONE) {
        return INVALID_CANVAS;
    }
    if (screen >= m_screen_num) {
        return INVALID_CANVAS;
    }
    return m_init_config.screen_depth[m_screen_buffer_indices[screen]];
}

unsigned int PostFxInterface::GetScreenOutputDBuffer() const {
    return GetScreenOutputDBuffer(m_active_screen);
}

inline unsigned int PostFxInterface::GetScreenOutputTexture(unsigned int screen) const {
    if (m_initialized == 0 || m_context_init_phase != PFX_CONTEXT_INIT_DONE) {
        return INVALID_CANVAS;
    }
    if (screen >= m_screen_num) {
        return INVALID_CANVAS;
    }
    return m_init_config.screen_color2[m_screen_buffer_indices[screen]];
}

unsigned int PostFxInterface::GetScreenOutputTexture() const {
    return GetScreenOutputTexture(m_active_screen);
}

int PostFxInterface::IsContextInitialized() const {
    return m_context_init_phase == PFX_CONTEXT_INIT_DONE;
}

int PostFxInterface::IsPostFxResultTextureAvailable() const {
    if (m_init_config.unk18 != 0 && m_init_config.unk20 != INVALID_CANVAS) {
        return 1;
    }
    return 0;
}

int PostFxInterface::IsRenderingEnable() {
    return m_runtime_state.rendering_enable;
}

void PostFxInterface::SetActiveScreen(unsigned int screen) {
    if (m_initialized != 0 && m_context_init_phase == PFX_CONTEXT_INIT_DONE) {
        m_active_screen = screen;
    }
}

void PostFxInterface::SetAdditionalOutputColorBuffer(unsigned int buf) {
    m_additional_output_buffer = buf;
}

void PostFxInterface::SetBufferIndexAssignedScreen(unsigned int screen, unsigned int index) {
    m_screen_buffer_indices[screen] = static_cast<int>(index);
}

void PostFxInterface::SetDepthMapDepthFactorShaderConstant(Eva::EmDrawContext* context, Eva::EmPshConst reg) {
    if (m_current_depth_factor_constant != nullptr) {
        Eva::EmGeDeviceContext* gdc = context->GetGeDeviceContext();
        gdc->SetPixelShaderConstantDirectF(
            reg, reinterpret_cast<const float*>(m_current_depth_factor_constant), 1);
    }
}

void PostFxInterface::SetFramePerSec(float fps) {
    if (fps > 0.0f) {
        m_runtime_state.frame_per_sec = fps;
    }
}

int PostFxInterface::SetLastHudCharaEdgeLineAsTexture(Eva::EmDrawContext* context, unsigned int slot) const {
    Eva::EmCanvasPortfolio* portfolio = Eva::EmCanvasPortfolio::GetInstance();
    if (m_init_config.unk94 != INVALID_CANVAS) {
        portfolio->SetTexture(context, slot, m_init_config.unk94);
        return 1;
    }
    portfolio->SetTexture(context, slot, 0);
    return 0;
}

int PostFxInterface::SetLastPostFxResultAsTexture(Eva::EmDrawContext* context, unsigned int slot) const {
    Eva::EmCanvasPortfolio* portfolio = Eva::EmCanvasPortfolio::GetInstance();
    if (m_init_config.unk18 != 0 && m_init_config.unk20 != INVALID_CANVAS) {
        portfolio->SetTexture(context, slot, m_init_config.unk20);
        return 1;
    }
    portfolio->SetTexture(context, slot, 0);
    return 0;
}

void PostFxInterface::SetRenderingEnable(int enable) {
    m_runtime_state.rendering_enable = (enable != 0);
}

void PostFxInterface::SetScreenNum(unsigned int num) {
    if (num == 0 || num >= 8) {
        return;
    }
    if (m_screen_num == num) {
        return;
    }
    m_screen_num = num;
    if (m_active_screen >= m_screen_num) {
        m_active_screen = m_screen_num - 1;
    }
    for (unsigned int i = 0; i < m_screen_num; ++i) {
        m_screen_buffer_indices[i] = i;
    }
}

int PostFxInterface::checkAndResetFinalizeRequested() {
    MonitorLock lock(m_monitor);
    int requested = 0;
    if (m_finalize_request > 0) {
        m_finalize_request = 0;
        requested = 1;
    }
    return requested;
}

unsigned int PostFxInterface::getAdditionalOutputBuffer() {
    return m_additional_output_buffer;
}

int PostFxInterface::isClearFeedbackRequested() const {
    return m_runtime_state.clear_feedback_requested != 0;
}

int PostFxInterface::isOutputResultToSystemBuffer() const {
    if (m_init_config.unk24 != 0) {
        return 1;
    }
    if (m_init_config.unk28 != 0 && m_screen_num == 1) {
        return 1;
    }
    return 0;
}

int PostFxInterface::isOutputResultToTempBuffer() const {
    if (m_init_config.unk8c != 0) {
        return 1;
    }
    if (m_init_config.unk18 != 0) {
        return 1;
    }
    return 0;
}

void PostFxInterface::setContextInitPhase(PfxContextInitPhase phase) {
    MonitorLock lock(m_monitor);
    m_context_init_phase = phase;
}

void PostFxInterface::setCurrentFrameDepthFactorConstant(PostFxDepthFactorShaderConstant* c) {
    m_current_depth_factor_constant = c;
}

void PostFxInterface::setFinalizeRequest(int req) {
    MonitorLock lock(m_monitor);
    m_finalize_request = req;
}

int PostFxInterface::testContextInitPhase(PfxContextInitPhase phase) const {
    return m_context_init_phase == phase;
}

PostFxInterface::PostFxInterface()
    : m_monitor(0),
      m_initialized(0),
      m_context_init_phase(PFX_CONTEXT_INIT_NONE),
      m_finalize_request(0),
      m_ybs_pfx_context(nullptr),
      m_cmd_init_context(0x20),
      m_cmd_apply_state(0x20),
      m_cmd_apply_effects(0x20),
      m_cmd_set_active_view(0x20),
      m_cmd_set_destination(0x20),
      m_state_mgr(nullptr),
      m_prev_frame_states(nullptr),
      m_cur_frame_states(nullptr),
      m_color_filter_state_mgr(nullptr),
      m_camera_getter(nullptr),
      m_prev_camera_getter(nullptr),
      m_current_depth_factor_constant(nullptr),
      m_screen_num(1),
      m_active_screen(0),
      m_additional_output_buffer(INVALID_CANVAS) {
    m_samplers[0] = INVALID_CANVAS;
    m_samplers[1] = INVALID_CANVAS;
    m_samplers[2] = INVALID_CANVAS;
}

PostFxInterface::~PostFxInterface() {
    m_initialized = 0;
    if (m_screen_num != 1) {
        m_screen_num = 1;
        if (m_active_screen >= 1) {
            m_active_screen = 0;
        }
        for (unsigned int i = 0; i < m_screen_num; ++i) {
            m_screen_buffer_indices[i] = i;
        }
    }
    finalizeImmediate();
}

void PostFxInterface::finalizeImmediate() {
    GE::Engine* engine = GE::Engine::GetInstance();
    Eva::EmSamplerMemoryPool* pool = Eva::EmSamplerMemoryPool::GetInstance();
    if (pool) {
        pool->SafeRemove(m_samplers[0]);
        pool->SafeRemove(m_samplers[1]);
        pool->SafeRemove(m_samplers[2]);
    }
    if (m_cmd_apply_effects < 0x20) {
        engine->UnregisterUserCommand(m_cmd_apply_effects);
        m_cmd_apply_effects = 0x20;
    }
    if (m_cmd_apply_state < 0x20) {
        engine->UnregisterUserCommand(m_cmd_apply_state);
        m_cmd_apply_state = 0x20;
    }
    if (m_cmd_init_context < 0x20) {
        engine->UnregisterUserCommand(m_cmd_init_context);
        m_cmd_init_context = 0x20;
    }
    if (m_cmd_set_active_view < 0x20) {
        engine->UnregisterUserCommand(m_cmd_set_active_view);
        m_cmd_set_active_view = 0x20;
    }
    if (m_cmd_set_destination < 0x20) {
        engine->UnregisterUserCommand(m_cmd_set_destination);
        m_cmd_set_destination = 0x20;
    }
    m_runtime_state = PostFxRuntimeState_Yebis();
    if (m_ybs_pfx_context) {
        m_ybs_pfx_context->vf01();
        m_ybs_pfx_context = nullptr;
    }
    m_context_init_desc = PostFxContextInitDescAligned();
    if (m_prev_frame_states) {
        delete[] m_prev_frame_states;
        m_prev_frame_states = nullptr;
    }
    if (m_cur_frame_states) {
        delete[] m_cur_frame_states;
        m_cur_frame_states = nullptr;
    }
    if (m_color_filter_state_mgr) {
        delete m_color_filter_state_mgr;
        m_color_filter_state_mgr = nullptr;
    }
    if (m_state_mgr) {
        delete m_state_mgr;
        m_state_mgr = nullptr;
    }
    {
        MonitorLock lock(m_monitor);
        m_context_init_phase = PFX_CONTEXT_INIT_NONE;
    }
    {
        MonitorLock lock(m_monitor);
        m_finalize_request = 0;
    }
}

void PostFxInterface::OnSyncRender() {
    MonitorLock lock(m_monitor);
    if (m_finalize_request > 0) {
        --m_finalize_request;
        if (m_finalize_request == 0) {
            finalizeImmediate();
        }
    }
}

void PostFxInterface::OnRenderFirst(Eva::EmDrawContext* context) {
    if (m_initialized == 0 || m_context_init_phase != PFX_CONTEXT_INIT_REQUESTED) {
        return;
    }
    Eva::EmGeDeviceContext* gdc = context->GetGeDeviceContext();
    struct InitCmd {
        PPFX::IPfxContext_Dx11* context;
        PostFxContextInitDescAligned* desc;
    };
    InitCmd* cmd = static_cast<InitCmd*>(gdc->GetGeDevice()->SetUserCommand(m_cmd_init_context, sizeof(InitCmd)));
    cmd->context = m_ybs_pfx_context;
    void* buf = gdc->AllocCommandBuffer(sizeof(PostFxContextInitDescAligned), 0x10);
    PostFxContextInitDescAligned* dst = new (buf) PostFxContextInitDescAligned();
    cmd->desc = dst;
    *dst = m_context_init_desc;
    gdc->ResetRenderTarget();
    gdc->ApplyRenderTarget();
}

void PostFxInterface::updateYebisPfxState() {
    PostFxState_Yebis cur;
    cur = m_cur_frame_states[m_active_screen];
    PostFxState_Yebis prev;
    prev = m_prev_frame_states[m_active_screen];
    if (cur.unk24_enable && m_init_config.unk0c != INVALID_CANVAS) {
        Eva::EmCanvas* canvas = Eva::EmCanvasPortfolio::GetInstance()->GetCanvas(m_init_config.unk0c);
        canvas->GetPixelSizeTex(m_runtime_state.tex_width, m_runtime_state.tex_height);
        m_runtime_state.tex_buf = canvas->GetTextureBuffer();
    } else {
        m_runtime_state.tex_width = 0;
        m_runtime_state.tex_height = 0;
        m_runtime_state.tex_buf = nullptr;
    }
    m_runtime_state.clear_feedback_requested = (prev.feedback_enable && !cur.feedback_enable) ? 1 : 0;
    m_runtime_state.uses_opt_depth_factor = (UsesOptimizedDepthFactor() != 0) ? 1 : 0;
    if (m_state_mgr->m_ctrlr) {
        m_state_mgr->m_ctrlr->vf07(&m_runtime_state.ctrlr_data_ptr);
    }
    m_current_depth_factor_constant = nullptr;
    m_cur_frame_states[m_active_screen] = cur;
}

void PostFxInterface::initializeContext(PPFX::IPfxContext_Dx11* context, const PostFxContextInitDescAligned& desc) {
    GE::Engine::GetInstance()->GetContext();
    PostFxContextInitDescDev dev_desc = desc.dev_desc;
    Game::Common::System::RenderSettingDesc rs;
    Game::Common::System::RenderSettings::GetDesc(rs);
    int glare_q = rs.GetGlareQuality();
    int dof_q = rs.GetDoFQuality(sub_18007a670());
    if (sub_18007a6c0(context, &dev_desc, glare_q, dof_q, desc.unk130, &desc.inner) != 0) {
        return;
    }
    sub_18007b5f0(context, 1.0f / desc.frame_rate);
    if (desc.unk138) {
        sub_18007d2f0(context, desc.unk138, desc.unk140, desc.unk144, 0x57);
    }
    if (desc.unk148) {
        sub_18007d400(context, 0, desc.unk148, desc.unk150, desc.unk154, 0x29, 2, 1.0f, 0.0f);
    }
    if (desc.unk158) {
        struct Float2 { float x, y; } params = { 0.1f, 0.1f };
        sub_18007cc70(context, 1, desc.unk158, desc.unk160, desc.unk164, 0x57, 1, &params, 0);
    }
}

namespace {

struct CmdInitContextParam {
    PPFX::IPfxContext_Dx11* context;
    PostFxContextInitDescAligned* desc;
};

struct CmdApplyStateParam {
    PPFX::IPfxContext_Dx11* context;
    PostFxStateBufferAligned* state;
};

struct CmdApplyEffectsParam {
    PPFX::IPfxContext_Dx11* context;
    int clear_feedback;
    void* target_buf;
    unsigned int width;
    unsigned int height;
    unsigned int format;
    unsigned int sample_count;
    unsigned int sample_quality;
    unsigned int pad2c;
};

struct CmdSetActiveViewParam {
    PPFX::IPfxContext_Dx11* context;
    unsigned int active_view;
    unsigned int pad0c;
};

struct CmdSetDestinationParam {
    PPFX::IPfxContext_Dx11* context;
    void* target_buf;
    unsigned int width;
    unsigned int height;
    unsigned int format;
};

struct D3D11RtvDescMin {
    unsigned int Format;
    unsigned int ViewDimension;
    unsigned int u08;
    unsigned int u0c;
    unsigned int u10;
};

struct ID3D11RtvMin {
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void GetDesc(D3D11RtvDescMin* desc) = 0;  // +0x40
};

}  // namespace

unsigned int PostFxInterface::ge_cmd_YbsPfxSetActiveView(const unsigned long long* data) {
    const CmdSetActiveViewParam* p = reinterpret_cast<const CmdSetActiveViewParam*>(data + 2);
    sub_18007b030(p->context, p->active_view);
    return 0;
}

unsigned int PostFxInterface::ge_cmd_YbsPfxSetDestination(const unsigned long long* data) {
    const CmdSetDestinationParam* p = reinterpret_cast<const CmdSetDestinationParam*>(data + 2);
    sub_18007d2f0(p->context, p->target_buf, p->width, p->height, p->format);
    return 0;
}

unsigned int PostFxInterface::ge_cmd_YbsPfxApplyEffects(const unsigned long long* data) {
    const CmdApplyEffectsParam* p = reinterpret_cast<const CmdApplyEffectsParam*>(data + 2);
    if (p->clear_feedback != 0) {
        sub_18007b210(p->context, 0xffffffffu);
    }
    if (p->target_buf != nullptr) {
        sub_18007d220(p->context, p->target_buf, p->width, p->height, p->format, p->sample_count, p->sample_quality);
    }
    sub_18007b290(p->context, 0);
    return 0;
}

unsigned int PostFxInterface::ge_cmd_YbsPfxInitContext(const unsigned long long* data) {
    PostFxInterface* inst = GetInstancePtr();
    if (inst != nullptr && inst->m_initialized != 0 && inst->m_context_init_phase != PFX_CONTEXT_INIT_DONE) {
        const CmdInitContextParam* p = reinterpret_cast<const CmdInitContextParam*>(data + 2);
        initializeContext(p->context, *p->desc);
        MonitorLock lock(inst->m_monitor);
        inst->m_context_init_phase = PFX_CONTEXT_INIT_DONE;
    }
    return 0;
}

unsigned int PostFxInterface::ge_cmd_YbsPfxApplyState(const unsigned long long* data) {
    const CmdApplyStateParam* p = reinterpret_cast<const CmdApplyStateParam*>(data + 2);
    PostFxStateBufferAligned* buf = p->state;
    applyYebisPfxState(p->context, buf->init_config, buf->cur_state, buf->color_filter, buf->prev_state,
                       buf->camera_state, buf->runtime_state);
    struct Float2 { float x, y; } range;
    PPFX::IPfxContext_Dx11* ctx = p->context;
    PostFxDepthFactorShaderConstant* out_const = p->state->depth_factor_constant;
    sub_18007ba20(ctx, &range);
    float val = sub_18007ba70(ctx);
    out_const->data[0] = range.x;
    out_const->data[1] = range.y;
    out_const->data[2] = val;
    out_const->data[3] = 0.0f;
    return 0;
}

void PostFxInterface::setupCommandParamInitContext(PostFxContextInitDescAligned* out, Eva::EmDrawContext*) {
    *out = m_context_init_desc;
}

void PostFxInterface::setupCommandParamApplyState(PostFxStateBufferAligned* out, Eva::EmDrawContext* context) {
    out->init_config = m_init_config;
    GetCurFrameYebisPostFxState(out->cur_state);
    GetPostFxColorFilterState(out->color_filter, m_active_screen);
    GetPrevFrameYebisPostFxState(out->prev_state);
    out->camera_state = m_camera_state;
    Eva::EmGeDeviceContext* gdc = context->GetGeDeviceContext();
    out->runtime_state = m_runtime_state;
    unsigned int bytes = m_runtime_state.ctrlr_data_count * 0x38;
    void* buf = nullptr;
    if (bytes != 0) {
        buf = gdc->AllocCommandBuffer(bytes, 8);
    }
    if (buf != nullptr) {
        std::memcpy(buf, m_runtime_state.ctrlr_data_ptr, bytes);
    } else {
        out->runtime_state.ctrlr_data_count = 0;
        buf = nullptr;
    }
    out->runtime_state.ctrlr_data_ptr = buf;
    out->depth_factor_constant = static_cast<PostFxDepthFactorShaderConstant*>(
        context->GetGeDeviceContext()->AllocCommandBuffer(0x10, 0x10));
}

void PostFxInterface::updatePostFx(Eva::EmTask& task) {
    PostFxInterface* inst = GetInstancePtr();
    if (inst == nullptr || inst->m_initialized == 0 || inst->m_context_init_phase != PFX_CONTEXT_INIT_DONE) {
        return;
    }
    RenderPass::RenderTaskWork* work = static_cast<RenderPass::RenderTaskWork*>(task.GetWork());
    Eva::EmDrawContext* dc = Eva::EmDraw::GetInstance()->GetContext(0);
    Eva::EmGeDeviceContext* gdc = dc->GetGeDeviceContext();
    Eva::EmShaderContext* sc = dc->GetShaderContext();
    inst->updatePostFxCameraState();
    inst->updateYebisPfxState();
    RenderPass::BeginRender(dc, work);

    CmdSetActiveViewParam* view_cmd = static_cast<CmdSetActiveViewParam*>(
        gdc->GetGeDevice()->SetUserCommand(inst->m_cmd_set_destination, sizeof(CmdSetActiveViewParam)));
    view_cmd->context = inst->m_ybs_pfx_context;
    view_cmd->active_view = inst->m_active_screen;

    CmdApplyStateParam* state_cmd = static_cast<CmdApplyStateParam*>(
        gdc->GetGeDevice()->SetUserCommand(inst->m_cmd_apply_state, sizeof(CmdApplyStateParam)));
    state_cmd->context = inst->m_ybs_pfx_context;
    void* buf = gdc->AllocCommandBuffer(sizeof(PostFxStateBufferAligned), 0x10);
    PostFxStateBufferAligned* dst = new (buf) PostFxStateBufferAligned();
    state_cmd->state = dst;
    inst->setupCommandParamApplyState(dst, dc);
    inst->m_current_depth_factor_constant = state_cmd->state->depth_factor_constant;

    sc->ApplyInitialShaderParameter();
    RenderPass::EndRender(dc, work);
}

void PostFxInterface::renderPreDistortion(Eva::EmTask& task) {
    PostFxInterface* inst = GetInstancePtr();
    if (inst == nullptr || inst->m_initialized == 0 || inst->m_context_init_phase != PFX_CONTEXT_INIT_DONE) {
        return;
    }
    RenderPass::RenderTaskWork* work = static_cast<RenderPass::RenderTaskWork*>(task.GetWork());
    Eva::EmDrawContext* dc = Eva::EmDraw::GetInstance()->GetContext(0);
    Eva::EmGeDeviceContext* gdc = dc->GetGeDeviceContext();
    Eva::EmCanvasPortfolio* portfolio = Eva::EmCanvasPortfolio::GetInstance();
    Eva::EmSamplerMemoryPool* samplers = Eva::EmSamplerMemoryPool::GetInstance();
    Afx::IFramework* fw = Afx::IFramework::GetInstance();
    RenderPass::BeginRender(dc, work);

    if (inst->isOutputResultToSystemBuffer()) {
        unsigned int add_buf = inst->m_additional_output_buffer;
        if (add_buf != INVALID_CANVAS) {
            portfolio->GetCanvas(add_buf)->SetRenderTarget(dc, 0);
        } else {
            gdc->ResetRenderTarget();
        }
        const Afx::ScreenInfo* si = fw->DoGetScreenInfo(0);
        Eva::EmViewportRange vp;
        std::memset(&vp, 0, sizeof(vp));
        RenderPass::MakeDefaultViewport(vp, si->viewport_x, si->viewport_y, si->viewport_width, si->viewport_height);
        gdc->SetViewport(vp);
        Eva::EmCanvas* depth_canvas = portfolio->GetCanvas(inst->m_init_config.depth_canvas);
        if (fw->vf28(0) == 1) {
            depth_canvas->SetDepthStencil(dc);
            gdc->SetZBufferState(1, 0);
        } else {
            depth_canvas->SetTexture(dc, 10);
            samplers->SetSampler(dc, static_cast<GE::ShaderStage>(4), 10, inst->m_samplers[0]);
            gdc->SetZBufferState(1, 1);
        }
        gdc->ApplyRenderTarget();
    } else {
        portfolio->GetCanvas(inst->GetScreenOutputCBuffer())->SetRenderTarget(dc, 0);
        portfolio->GetCanvas(inst->GetScreenOutputDBuffer())->SetDepthStencil(dc);
        gdc->ApplyRenderTarget();
        gdc->SetZBufferState(1, 0);
    }

    portfolio->GetCanvas(inst->GetLastPostFxResultTexture())->SetTexture(dc, 0);
    samplers->SetSampler(dc, static_cast<GE::ShaderStage>(4), 0, inst->m_samplers[1]);
    if (inst->m_init_config.unk8c != 0) {
        portfolio->GetCanvas(inst->GetLastPostFxResultTexture())->SetTexture(dc, 11);
        samplers->SetSampler(dc, static_cast<GE::ShaderStage>(4), 11, inst->m_samplers[2]);
    }
    RenderPass::State* st = RenderPass::GetTaskState(work->state_index);
    if (st->m_pre_distortion_cb != nullptr) {
        st->m_pre_distortion_cb(dc);
    }
    RenderPass::EndRender(dc, work);
}

void PostFxInterface::renderDistortionGround(Eva::EmTask& task) {
    PostFxInterface* inst = GetInstancePtr();
    if (inst == nullptr || inst->m_initialized == 0 || inst->m_context_init_phase != PFX_CONTEXT_INIT_DONE ||
        !inst->m_runtime_state.rendering_enable) {
        return;
    }
    RenderPass::RenderTaskWork* work = static_cast<RenderPass::RenderTaskWork*>(task.GetWork());
    Eva::EmDrawContext* dc = Eva::EmDraw::GetInstance()->GetContext(0);
    dc->GetGeDeviceContext();
    Eva::EmCanvasPortfolio::GetInstance();
    RenderPass::BeginRender(dc, work);

    RenderPass::State* st = RenderPass::GetTaskState(work->state_index);
    float sx, sy, sw, sh;
    RenderPass::GetScreenSizeByMode(sx, sy, sw, sh, &st->m_post);
    Eva::EmTechniqueContainer* tech = Eva::EmTechniqueContainer::GetInstance();
    Afx::IFramework* fw = Afx::IFramework::GetInstance();
    if (inst->isOutputResultToSystemBuffer() && fw->vf28(0) != 1) {
        tech->ApplyTechnique(dc, RenderPass::GetTechIndex(static_cast<RenderPass::RenderTechniqueId>(0x58)));
        RenderPass::DrawRectangleBaseZTestWrite(dc, sx, sy, sw, sh, 0.0f, 0.0f, static_cast<Eva::EmCmpType>(8));
    } else {
        tech->ApplyTechnique(dc, RenderPass::GetTechIndex(static_cast<RenderPass::RenderTechniqueId>(0x59)));
        RenderPass::DrawRectangleBaseZTest(dc, sx, sy, sw, sh, 0.0f, 0.0f, static_cast<Eva::EmCmpType>(8));
    }
    RenderPass::EndRender(dc, work);
}

void PostFxInterface::renderPostFx(Eva::EmTask& task) {
    PostFxInterface* inst = GetInstancePtr();
    if (inst == nullptr || inst->m_initialized == 0 || inst->m_context_init_phase != PFX_CONTEXT_INIT_DONE ||
        !inst->m_runtime_state.rendering_enable) {
        return;
    }
    RenderPass::RenderTaskWork* work = static_cast<RenderPass::RenderTaskWork*>(task.GetWork());
    Eva::EmDrawContext* dc = Eva::EmDraw::GetInstance()->GetContext(0);
    Eva::EmGeDeviceContext* gdc = dc->GetGeDeviceContext();
    Eva::EmCanvasPortfolio* portfolio = Eva::EmCanvasPortfolio::GetInstance();
    Eva::EmShaderContext* sc = dc->GetShaderContext();
    RenderPass::State* st = RenderPass::GetTaskState(work->state_index);
    RenderPass::BeginRender(dc, work);

    CmdApplyEffectsParam* cmd = static_cast<CmdApplyEffectsParam*>(
        gdc->GetGeDevice()->SetUserCommand(st->m_postfx.cmd_id, sizeof(CmdApplyEffectsParam)));
    cmd->context = static_cast<PPFX::IPfxContext_Dx11*>(st->m_postfx.context);
    cmd->clear_feedback = (inst->m_runtime_state.clear_feedback_requested != 0) ? 1 : 0;
    cmd->target_buf = nullptr;
    if (st->m_postfx.skip_target == 0) {
        Eva::EmCanvas* canvas = portfolio->GetCanvas(inst->GetLastPostFxResultBuffer());
        void* rtv = canvas->GetTargetBuffer();
        D3D11RtvDescMin rtv_desc;
        static_cast<ID3D11RtvMin*>(rtv)->GetDesc(&rtv_desc);
        unsigned int w, h;
        canvas->GetPixelSizeRT(w, h);
        canvas->GetMultiSampleType();
        cmd->width = w;
        cmd->height = h;
        cmd->format = rtv_desc.Format;
        cmd->target_buf = rtv;
        cmd->sample_count = 1;
        cmd->sample_quality = 0;
    }
    sc->ApplyInitialShaderParameter();
    RenderPass::EndRender(dc, work);
}

void PostFxInterface::renderSyncFinalOutputAndAdditionalOutput(Eva::EmTask& task) {
    PostFxInterface* inst = GetInstancePtr();
    if (inst == nullptr || inst->m_initialized == 0 || inst->m_context_init_phase != PFX_CONTEXT_INIT_DONE) {
        return;
    }
    RenderPass::RenderTaskWork* work = static_cast<RenderPass::RenderTaskWork*>(task.GetWork());
    Eva::EmDrawContext* dc = Eva::EmDraw::GetInstance()->GetContext(0);
    Eva::EmGeDeviceContext* gdc = dc->GetGeDeviceContext();
    Eva::EmCanvasPortfolio* portfolio = Eva::EmCanvasPortfolio::GetInstance();
    Eva::EmSamplerMemoryPool::GetInstance();
    Eva::EmTechniqueContainer* tech = Eva::EmTechniqueContainer::GetInstance();
    unsigned int add_buf = inst->m_additional_output_buffer;
    if (add_buf == INVALID_CANVAS) {
        return;
    }
    RenderPass::BeginRender(dc, work);
    RenderPass::State* st = RenderPass::GetTaskState(work->state_index);
    float sx, sy, sw, sh;
    RenderPass::GetScreenSizeByMode(sx, sy, sw, sh, &st->m_post);
    if (inst->isOutputResultToSystemBuffer()) {
        Eva::EmCanvas* add_canvas = portfolio->GetCanvas(add_buf);
        if (add_canvas != nullptr) {
            add_canvas->SetTexture(dc, 0);
        }
        portfolio->GetCanvas(inst->GetScreenOutputCBuffer());
        gdc->ResetRenderTarget();
        gdc->SetDepthStencil(nullptr);
        gdc->ApplyRenderTarget();
        tech->ApplyTechnique(dc, 0x16);
        RenderPass::DrawRectangleBaseZTest(dc, sx, sy, sw, sh, 0.0f, 0.0f, static_cast<Eva::EmCmpType>(8));
    } else {
        const Afx::ScreenInfo* si = Afx::IFramework::GetInstance()->DoGetScreenInfo(0);
        Eva::EmViewportRange vp;
        std::memset(&vp, 0, sizeof(vp));
        RenderPass::MakeDefaultViewport(vp, si->viewport_x, si->viewport_y, si->viewport_width, si->viewport_height);
        gdc->SetViewport(vp);
        portfolio->GetCanvas(inst->GetScreenOutputCBuffer())->SetTexture(dc, 0);
        Eva::EmCanvas* add_canvas = portfolio->GetCanvas(add_buf);
        if (add_canvas != nullptr) {
            add_canvas->SetRenderTarget(dc, 0);
        }
        gdc->SetDepthStencil(nullptr);
        gdc->ApplyRenderTarget();
        tech->ApplyTechnique(dc, 0x16);
        RenderPass::DrawRectangleBaseZTest(dc, sx, sy, sw, sh, 0.0f, 0.0f, static_cast<Eva::EmCmpType>(8));
    }
    RenderPass::EndRender(dc, work);
}

}  // namespace PostFx
}  // namespace XG
