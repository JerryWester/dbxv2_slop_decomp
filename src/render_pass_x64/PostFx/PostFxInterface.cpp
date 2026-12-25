// XG::PostFx::PostFxInterface
#include "XG/Heap.h"
#include "PostFx/PostFxInterface.h"
#include "Eva/EmCamera.h"
#include "Eva/EmCanvas.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmSampler.h"
#include "Eva/EmTask.h"
#include "Afx/IFramework.h"
#include "GE/Device.h"
#include "RenderPass/RenderPass.h"
#include "Game/Common/System/RenderSettings.h"
#include "XG/Timer.h"
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <new>
#include <cstring>

__declspec(dllimport) void* operator new[](unsigned __int64 size, const char* name, int line, const char* file);

namespace XG {
namespace Game {
namespace Common {
Eva::EmMatrix& mulMatrix(Eva::EmMatrix& a, const Eva::EmMatrix& b);
}  // namespace Common
}  // namespace Game
}  // namespace XG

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
extern "C" void sub_18007b0f0(PPFX::IPfxContext_Dx11* ctx, int a);
extern "C" void sub_18007b430(PPFX::IPfxContext_Dx11* ctx, float near_clip, float far_clip, float fovy);
extern "C" void sub_18007b470(PPFX::IPfxContext_Dx11* ctx, float near_clip, float far_clip, float fovy);
extern "C" void sub_18007b590(PPFX::IPfxContext_Dx11* ctx, const void* matrix, bool a);
extern "C" void sub_18007b5d0(PPFX::IPfxContext_Dx11* ctx, const void* matrix, bool a);
extern "C" void sub_18007b650(PPFX::IPfxContext_Dx11* ctx, float a, float b, int c, float d);
extern "C" void sub_18007b670(PPFX::IPfxContext_Dx11* ctx, int a);
extern "C" void sub_18007b750(PPFX::IPfxContext_Dx11* ctx, bool enable);
extern "C" void sub_18007b7b0(PPFX::IPfxContext_Dx11* ctx, const void* color, float a, float b, float c, int d, float e, float f, float g);
extern "C" void sub_18007b7f0(PPFX::IPfxContext_Dx11* ctx, float a, float b, float c, float d, const void* color);
extern "C" void sub_18007b870(PPFX::IPfxContext_Dx11* ctx, float x, float y);
extern "C" void sub_18007b8d0(PPFX::IPfxContext_Dx11* ctx, bool enable);
extern "C" void sub_18007b910(PPFX::IPfxContext_Dx11* ctx, float distance, float a, float b);
extern "C" void sub_18007c100(PPFX::IPfxContext_Dx11* ctx, int a, bool enable);
extern "C" bool sub_18007c120(PPFX::IPfxContext_Dx11* ctx, int a);
extern "C" float sub_18007c150(PPFX::IPfxContext_Dx11* ctx, int a);
extern "C" void sub_18007c1e0(PPFX::IPfxContext_Dx11* ctx, int a, float b, float c);
extern "C" void sub_18007c200(PPFX::IPfxContext_Dx11* ctx, int a, int b, float c);
extern "C" void sub_18007c220(PPFX::IPfxContext_Dx11* ctx, int a, float b, float c, float d, float e, float f, float g, float h);
extern "C" void sub_18007c2a0(PPFX::IPfxContext_Dx11* ctx, int a, bool enable);
extern "C" bool sub_18007c2c0(PPFX::IPfxContext_Dx11* ctx, int a);
extern "C" float sub_18007c2f0(PPFX::IPfxContext_Dx11* ctx, int a);
extern "C" void sub_18007c3c0(PPFX::IPfxContext_Dx11* ctx, int a, int b, float c);
extern "C" void sub_18007c3e0(PPFX::IPfxContext_Dx11* ctx, int a, int b, float c, float d);
extern "C" void sub_18007c400(PPFX::IPfxContext_Dx11* ctx, int a, float b, float c);
extern "C" void sub_18007c420(PPFX::IPfxContext_Dx11* ctx, bool enable);
extern "C" void sub_18007c440(PPFX::IPfxContext_Dx11* ctx, float a, float b, float c);
extern "C" void sub_18007c460(PPFX::IPfxContext_Dx11* ctx, float a);
extern "C" void sub_18007c4c0(PPFX::IPfxContext_Dx11* ctx, float a, float b, int c, float d, float e);
extern "C" void sub_18007c4e0(PPFX::IPfxContext_Dx11* ctx, float a);
extern "C" void sub_18007c500(PPFX::IPfxContext_Dx11* ctx, int a, float b);
extern "C" void sub_18007c520(PPFX::IPfxContext_Dx11* ctx, float a, float b);
extern "C" void sub_18007c730(PPFX::IPfxContext_Dx11* ctx, float a, float b);
extern "C" void sub_18007c7f0(PPFX::IPfxContext_Dx11* ctx, bool enable);
extern "C" void sub_18007c830(PPFX::IPfxContext_Dx11* ctx, float a, float fovy);
extern "C" void sub_18007c8d0(PPFX::IPfxContext_Dx11* ctx, bool enable);
extern "C" void sub_18007c910(PPFX::IPfxContext_Dx11* ctx, float a, float b, float c, float d, float e);
extern "C" void sub_18007c930(PPFX::IPfxContext_Dx11* ctx, bool enable);
extern "C" void sub_18007c970(PPFX::IPfxContext_Dx11* ctx, int a, const void* b, const void* c, const void* d);
extern "C" void sub_18007ca20(PPFX::IPfxContext_Dx11* ctx, bool enable);
extern "C" void sub_18007ca80(PPFX::IPfxContext_Dx11* ctx, bool enable);
extern "C" void sub_18007cac0(PPFX::IPfxContext_Dx11* ctx, const void* color, float a, bool b, bool c);
extern "C" void sub_18007cae0(PPFX::IPfxContext_Dx11* ctx, int a);
extern "C" void sub_18007cb00(PPFX::IPfxContext_Dx11* ctx, bool enable);
extern "C" void sub_18007cb40(PPFX::IPfxContext_Dx11* ctx, int a);
extern "C" void sub_18007cbc0(PPFX::IPfxContext_Dx11* ctx, float a, float b, int c, int d, float e);
extern "C" void sub_18007cbe0(PPFX::IPfxContext_Dx11* ctx, float a, float b);
extern "C" void sub_18007cc00(PPFX::IPfxContext_Dx11* ctx, float a, float b, int c);
extern "C" void sub_18007cc90(PPFX::IPfxContext_Dx11* ctx, float a, float b, float c);
extern "C" void sub_18007cf30(PPFX::IPfxContext_Dx11* ctx, bool enable);
extern "C" void sub_18007cf70(PPFX::IPfxContext_Dx11* ctx, int num, const void* data, bool a);
extern "C" void sub_18007cfa0(PPFX::IPfxContext_Dx11* ctx, float a, float b, const void* color, const void* c, const void* d);
extern "C" void sub_18007d000(PPFX::IPfxContext_Dx11* ctx, int a, float b, float c);
extern "C" void sub_18007d030(PPFX::IPfxContext_Dx11* ctx, float a, float b, int c);
extern "C" void sub_18007d050(PPFX::IPfxContext_Dx11* ctx, float r, float g, float b);
extern "C" void sub_18007d080(PPFX::IPfxContext_Dx11* ctx, unsigned char enable, float a);
extern "C" void sub_18007d0a0(PPFX::IPfxContext_Dx11* ctx, float a, float b);
extern "C" void sub_18007d4b0(PPFX::IPfxContext_Dx11* ctx, int a, int b);
extern "C" int sub_18007d4f0(PPFX::IPfxContext_Dx11* ctx, int slot, void* tex, unsigned int w, unsigned int h, unsigned int fmt);
extern "C" void sub_18007d6f0(PPFX::IPfxContext_Dx11* ctx, int a);
extern "C" void sub_18007d730(PPFX::IPfxContext_Dx11* ctx, int a, int b);
extern "C" void sub_18007ddb0(PPFX::IPfxContext_Dx11* ctx, int a);
extern "C" void sub_18007de40(PPFX::IPfxContext_Dx11* ctx, int a, const void* matrix);
extern "C" void sub_18007dc90(PPFX::IPfxContext_Dx11* ctx, float a);
extern "C" void sub_18007de60(PPFX::IPfxContext_Dx11* ctx, int a, float angle, bool b);
extern "C" void sub_18007dec0(PPFX::IPfxContext_Dx11* ctx, int a, float b);
extern "C" void sub_18007df20(PPFX::IPfxContext_Dx11* ctx, int a, float r, float g, float b);
extern "C" void sub_18007df80(PPFX::IPfxContext_Dx11* ctx, int a, float r, float g, float b);
extern "C" void sub_18007dfc0(PPFX::IPfxContext_Dx11* ctx, int a, float r, float g, float b, float c);
extern "C" void sub_18007e0e0(PPFX::IPfxContext_Dx11* ctx, int a, float temperature, float b);
extern "C" PPFX::IPfxContext_Dx11* sub_18007ec20();  // opaque YEBIS context creator

namespace XG {

template class Singleton<PostFx::PostFxInterface>;

namespace PostFx {

static const unsigned int INVALID_CANVAS = 0xffffffffu;

PostFxMemoryAllocator PostFxInterface::s_ypfx_mem_allocator;  // initializer 0x180001010

void* PostFxMemoryAllocator::Alloc(unsigned __int64 size) { return new (nullptr, -1, nullptr) char[size]; }

void PostFxMemoryAllocator::Free(void* p) { operator delete(p); }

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
    return (m_init_config.last_hud_chara_edge_line_buffer != INVALID_CANVAS)
        ? m_init_config.last_hud_chara_edge_line_buffer
        : INVALID_CANVAS;
}

unsigned int PostFxInterface::GetLastHudCharaEdgeLineTexture() const {
    return (m_init_config.last_hud_chara_edge_line_texture != INVALID_CANVAS)
        ? m_init_config.last_hud_chara_edge_line_texture
        : INVALID_CANVAS;
}

inline unsigned int PostFxInterface::GetLastPostFxResultBuffer() const {
    if (m_init_config.has_result_buffer != 0 && m_init_config.last_result_texture != INVALID_CANVAS) {
        return m_init_config.last_result_buffer;
    }
    return INVALID_CANVAS;
}

inline unsigned int PostFxInterface::GetLastPostFxResultTexture() const {
    if (m_init_config.has_result_buffer != 0 && m_init_config.last_result_texture != INVALID_CANVAS) {
        return m_init_config.last_result_texture;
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
    if (m_init_config.has_result_buffer != 0 && m_init_config.last_result_texture != INVALID_CANVAS) {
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
    if (m_init_config.last_hud_chara_edge_line_texture != INVALID_CANVAS) {
        portfolio->SetTexture(context, slot, m_init_config.last_hud_chara_edge_line_texture);
        return 1;
    }
    portfolio->SetTexture(context, slot, 0);
    return 0;
}

int PostFxInterface::SetLastPostFxResultAsTexture(Eva::EmDrawContext* context, unsigned int slot) const {
    Eva::EmCanvasPortfolio* portfolio = Eva::EmCanvasPortfolio::GetInstance();
    if (m_init_config.has_result_buffer != 0 && m_init_config.last_result_texture != INVALID_CANVAS) {
        portfolio->SetTexture(context, slot, m_init_config.last_result_texture);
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

inline int PostFxInterface::checkAndResetFinalizeRequested() {
    MonitorLock lock(m_monitor);
    if (m_finalize_request > 0) {
        m_finalize_request = 0;
        return 1;
    }
    return 0;
}

unsigned int PostFxInterface::getAdditionalOutputBuffer() {
    return m_additional_output_buffer;
}

int PostFxInterface::isClearFeedbackRequested() const {
    return m_runtime_state.clear_feedback_requested != 0;
}

inline int PostFxInterface::isOutputResultToSystemBuffer() const {
    if (m_init_config.output_to_system_flag0 != 0) {
        return 1;
    }
    if (m_init_config.output_to_system_flag1 != 0 && m_screen_num == 1) {
        return 1;
    }
    return 0;
}

inline int PostFxInterface::isOutputResultToTempBuffer() const {
    return m_init_config.output_to_temp_flag || m_init_config.has_result_buffer;
}

inline void PostFxInterface::setContextInitPhase(PfxContextInitPhase phase) {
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

PostFxInitConfig& PostFxInitConfig::operator=(const PostFxInitConfig& other) {
    Copy(other);
    return *this;
}

void PostFxInitConfig::Copy(const PostFxInitConfig& other) {
    color_canvas = other.color_canvas;
    unk04 = other.unk04;
    unk08 = other.unk08;
    unk0c = other.unk0c;
    depth_canvas = other.depth_canvas;
    has_result_buffer = other.has_result_buffer;
    last_result_buffer = other.last_result_buffer;
    last_result_texture = other.last_result_texture;
    flags = other.flags;
    output_to_system_flag0 = other.output_to_system_flag0;
    output_to_system_flag1 = other.output_to_system_flag1;
    for (int i = 0; i < SCREEN_MAX; ++i) {
        screen_color[i] = other.screen_color[i];
        screen_color2[i] = other.screen_color2[i];
        screen_depth[i] = other.screen_depth[i];
    }
    output_to_temp_flag = other.output_to_temp_flag;
    last_hud_chara_edge_line_buffer = other.last_hud_chara_edge_line_buffer;
    last_hud_chara_edge_line_texture = other.last_hud_chara_edge_line_texture;
    get_camera = other.get_camera;
    get_prev_camera = other.get_prev_camera;
    frame_rate = other.frame_rate;
    unkac = other.unkac;
    unkb0 = other.unkb0;
    unkb4 = other.unkb4;
    unkb8 = other.unkb8;
    unkbc = other.unkbc;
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
      m_cmd_set_destination(0x20),
      m_cmd_set_active_view(0x20),
      m_state_mgr(nullptr),
      m_prev_frame_states(nullptr),
      m_cur_frame_states(nullptr),
      m_color_filter_state_mgr(nullptr),
      m_camera_getter(nullptr),
      m_prev_camera_getter(nullptr),
      m_current_depth_factor_constant(nullptr),
      m_screen_num(1),
      m_active_screen(0) {
    m_samplers[0] = INVALID_CANVAS;
    m_samplers[1] = INVALID_CANVAS;
    m_samplers[2] = INVALID_CANVAS;
    m_additional_output_buffer = INVALID_CANVAS;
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
    if (m_cmd_set_destination < 0x20) {
        engine->UnregisterUserCommand(m_cmd_set_destination);
        m_cmd_set_destination = 0x20;
    }
    if (m_cmd_set_active_view < 0x20) {
        engine->UnregisterUserCommand(m_cmd_set_active_view);
        m_cmd_set_active_view = 0x20;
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
        m_state_mgr->m_ctrlr->Swap(&m_runtime_state.ctrlr_data);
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

// D3D11_RENDER_TARGET_VIEW_DESC.
struct D3D11RtvDescMin {
    unsigned int Format;
    unsigned int ViewDimension;
    union {
        struct { unsigned int first, num; } Buffer;
        struct { unsigned int mip, first, num; } Array;
    };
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

inline void PostFxInterface::calcDepthMapDepthFactorShaderConstant(PostFxDepthFactorShaderConstant* out,
                                                            PPFX::IPfxContext_Dx11* context) {
    Eva::EmVector range;
    sub_18007ba20(context, &range);
    float val = sub_18007ba70(context);
    out->data[0] = range.x;
    out->data[1] = range.y;
    out->data[2] = val;
    out->data[3] = 0.0f;
}

unsigned int PostFxInterface::ge_cmd_YbsPfxApplyState(const unsigned long long* data) {
    const CmdApplyStateParam* p = reinterpret_cast<const CmdApplyStateParam*>(data + 2);
    PostFxStateBufferAligned* buf = p->state;
    applyYebisPfxState(p->context, buf->init_config, buf->cur_state, buf->color_filter, buf->prev_state,
                       buf->camera_state, buf->runtime_state);
    calcDepthMapDepthFactorShaderConstant(p->state->depth_factor_constant, p->context);
    return 0;
}

void PostFxInterface::setupCommandParamInitContext(PostFxContextInitDescAligned* out, Eva::EmDrawContext*) {
    *out = m_context_init_desc;
}

void PostFxInterface::setupCommandParamApplyState(PostFxStateBufferAligned* out, Eva::EmDrawContext* context) {
    out->init_config.Copy(m_init_config);
    GetCurFrameYebisPostFxState(out->cur_state);
    GetPostFxColorFilterState(out->color_filter, m_active_screen);
    GetPrevFrameYebisPostFxState(out->prev_state);
    out->camera_state = m_camera_state;
    Eva::EmGeDeviceContext* gdc = context->GetGeDeviceContext();
    out->runtime_state = m_runtime_state;
    unsigned int bytes = m_runtime_state.ctrlr_data.num * 0x38;
    PostFxData_Yebis* data = nullptr;
    if (bytes != 0) data = static_cast<PostFxData_Yebis*>(gdc->AllocCommandBuffer(bytes, 8));
    if (data) {
        std::memcpy(data, m_runtime_state.ctrlr_data.data, bytes);
        out->runtime_state.ctrlr_data.data = data;
    } else {
        out->runtime_state.ctrlr_data.num = 0;
        out->runtime_state.ctrlr_data.data = nullptr;
    }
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
        gdc->GetGeDevice()->SetUserCommand(inst->m_cmd_set_active_view, sizeof(CmdSetActiveViewParam)));
    view_cmd->context = inst->m_ybs_pfx_context;
    view_cmd->active_view = inst->m_active_screen;

    CmdApplyStateParam* state_cmd = static_cast<CmdApplyStateParam*>(
        gdc->GetGeDevice()->SetUserCommand(inst->m_cmd_apply_state, sizeof(CmdApplyStateParam)));
    state_cmd->context = inst->m_ybs_pfx_context;
    void* buf = gdc->AllocCommandBuffer(sizeof(PostFxStateBufferAligned), 0x10);
    PostFxStateBufferAligned* dst = new (buf) PostFxStateBufferAligned;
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
        if (fw->vf28(0) != 1) {
            depth_canvas->SetTexture(dc, 10);
            samplers->SetSampler(dc, static_cast<GE::ShaderStage>(4), 10, inst->m_samplers[0]);
            gdc->SetZBufferState(1, 1);
        } else {
            depth_canvas->SetDepthStencil(dc);
            gdc->SetZBufferState(1, 0);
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
    if (inst->m_init_config.output_to_temp_flag != 0) {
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
        cmd->target_buf = rtv;
        cmd->width = w;
        cmd->height = h;
        cmd->format = rtv_desc.Format;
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
        vp.x = 0;
        vp.y = 0;
        vp.width = 0;
        vp.height = 0;
        vp.min_z = 0.0f;
        vp.max_z = 0.0f;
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

inline float PostFxInterface::calcDepthFactorRangeNear(const PostFxCameraState& camera, const PostFxState_Yebis& state) {
    if (state.u02 != 0) {
        int flag = (state.u0e != 0) ? 1 : 0;
        if (state.u03 != 0 && state.u04 == 0) flag = 1;
        if ((state.u0f != 0 || flag != 0) && state.depth_factor_mode == 0) {
            float v = camera.near_clip * 10.0f;
            return (v < state.depth_factor_range_near) ? v : state.depth_factor_range_near;
        }
    }
    return 0.0f;
}

// a * b, reading the elements of a one by one.
static __forceinline Eva::EmMatrix mulProj(const Eva::EmMatrix& a, const Eva::EmMatrix& b) {
    Eva::EmMatrix r;
    r.r[0] = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(a.m[0][3]), b.r[3]), _mm_mul_ps(_mm_set1_ps(a.m[0][2]), b.r[2])), _mm_add_ps(_mm_mul_ps(_mm_set1_ps(a.m[0][1]), b.r[1]), _mm_mul_ps(_mm_set1_ps(a.m[0][0]), b.r[0])));
    r.r[1] = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(a.m[1][3]), b.r[3]), _mm_mul_ps(_mm_set1_ps(a.m[1][2]), b.r[2])), _mm_add_ps(_mm_mul_ps(_mm_set1_ps(a.m[1][1]), b.r[1]), _mm_mul_ps(_mm_set1_ps(a.m[1][0]), b.r[0])));
    r.r[2] = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(a.m[2][3]), b.r[3]), _mm_mul_ps(_mm_set1_ps(a.m[2][2]), b.r[2])), _mm_add_ps(_mm_mul_ps(_mm_set1_ps(a.m[2][1]), b.r[1]), _mm_mul_ps(_mm_set1_ps(a.m[2][0]), b.r[0])));
    r.r[3] = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(a.m[3][3]), b.r[3]), _mm_mul_ps(_mm_set1_ps(a.m[3][2]), b.r[2])), _mm_add_ps(_mm_mul_ps(_mm_set1_ps(a.m[3][1]), b.r[1]), _mm_mul_ps(_mm_set1_ps(a.m[3][0]), b.r[0])));
    return r;
}

void PostFxInterface::convertToClipCoordinate(Eva::EmVector& out, const Eva::EmVector& in, PfxCoordinateSys coord_sys,
                                              const PostFxCameraState& camera) {
    Eva::EmMatrix m = Eva::EmMathConst::mIdentity;
    switch (coord_sys) {
    case PFX_COORD_WORLD:
        Game::Common::mulMatrix(m, camera.view_matrix);
        // fall through
    case PFX_COORD_VIEW: {
        Eva::EmMatrix proj = Eva::EmMathConst::mIdentity;
        float ys = 1.0f / std::tanf(camera.fovy * 0.5f);
        float xs = ys / camera.aspect;
        float inv_range = 1.0f / (camera.far_clip - camera.near_clip);
        proj.m[0][0] = xs;
        proj.m[1][1] = ys;
        proj.m[2][2] = camera.far_clip * inv_range;
        proj.m[2][3] = 1.0f;
        proj.m[3][2] = -(camera.near_clip * camera.far_clip * inv_range);
        proj.m[3][3] = 0.0f;
        m = mulProj(m, proj);
        break;
    }
    default:
        break;
    }
    float x = in.x * m.m[0][0] + in.y * m.m[1][0] + in.z * m.m[2][0] + m.m[3][0];
    float y = in.x * m.m[0][1] + in.y * m.m[1][1] + in.z * m.m[2][1] + m.m[3][1];
    float z = in.x * m.m[0][2] + in.y * m.m[1][2] + in.z * m.m[2][2] + m.m[3][2];
    float w = in.x * m.m[0][3] + in.y * m.m[1][3] + in.z * m.m[2][3] + m.m[3][3];
    out.x = x / w;
    out.y = y / w;
    out.z = z / w;
    out.w = w / w;
}

void setColorFadeMatrix(PPFX::IPfxContext_Dx11* context, int index, float r, float g, float b, float rate);
void applyColorFilter(PPFX::IPfxContext_Dx11* context, const PostFxState_Yebis& state,
                      const PostFxColorFilterState_Yebis& color_filter, const PostFxInitConfig& config);

namespace {

struct Param2 {
    explicit Param2(float value) { x = y = value; }
    Param2(float x_, float y_) : x(x_), y(y_) {}
    float x, y;
};

struct Param3 {
    explicit Param3(float value) { x = y = z = value; }
    float x, y, z;
};

struct Param4 {
    explicit Param4(float value) { x = y = z = w = value; }
    Param4(float x_, float y_, float z_, float w_) : x(x_), y(y_), z(z_), w(w_) {}
    float x, y, z, w;
};

inline float vectorLength(const Eva::EmVector& v) { return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); }

inline void normalize(Eva::EmVector& v) {
    float length = vectorLength(v);
    if (length != 0.0f) v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / length));
}

inline float lerp(float a, float b, float rate) { return a + (b - a) * rate; }

// The product of the first three parts; w comes from a.
inline Eva::EmVector cross(const Eva::EmVector& a, const Eva::EmVector& b) {
    return Eva::EmVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w);
}

inline void copyRows(Eva::EmMatrix& m, const Eva::EmMatrix& src) {
    m.Row(0) = src.Row(0);
    m.Row(1) = src.Row(1);
    m.Row(2) = src.Row(2);
    m.Row(3) = src.Row(3);
}

// The rotation that q describes.
inline void matrixFromQuat(Eva::EmMatrix& m, const Eva::EmQuat& q) {
    float x2 = q.x * 2.0f, y2 = q.y * 2.0f, z2 = q.z * 2.0f;
    float xx = q.x * x2, yy = q.y * y2, zz = q.z * z2;
    float xy = q.x * y2, xz = q.x * z2, yz = q.y * z2;
    float wx = q.w * x2, wy = q.w * y2, wz = q.w * z2;
    m.m[0][0] = 1.0f - (yy + zz);
    m.m[0][1] = xy + wz;
    m.m[0][2] = xz - wy;
    m.m[0][3] = 0.0f;
    m.m[1][0] = xy - wz;
    m.m[1][1] = 1.0f - (xx + zz);
    m.m[1][2] = yz + wx;
    m.m[1][3] = 0.0f;
    m.m[2][0] = xz + wy;
    m.m[2][1] = yz - wx;
    m.m[2][2] = 1.0f - (xx + yy);
    m.m[2][3] = 0.0f;
    m.m[3][0] = 0.0f;
    m.m[3][1] = 0.0f;
    m.m[3][2] = 0.0f;
    m.m[3][3] = 1.0f;
}

// The point p (w is 1) times m.
inline Eva::EmVector transformPoint(const Eva::EmVector& p, const Eva::EmMatrix& m) {
    __m128 x = _mm_shuffle_ps(p.v, p.v, _MM_SHUFFLE(0, 0, 0, 0));
    __m128 y = _mm_shuffle_ps(p.v, p.v, _MM_SHUFFLE(1, 1, 1, 1));
    __m128 z = _mm_shuffle_ps(p.v, p.v, _MM_SHUFFLE(2, 2, 2, 2));
    Eva::EmVector out;
    out.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(y, m.r[1]), _mm_mul_ps(x, m.r[0])), _mm_mul_ps(z, m.r[2])),
                       m.r[3]);
    return out;
}

// row * m
inline __m128 transformRow(__m128 row, const Eva::EmMatrix& m) {
    __m128 x = _mm_shuffle_ps(row, row, _MM_SHUFFLE(0, 0, 0, 0));
    __m128 y = _mm_shuffle_ps(row, row, _MM_SHUFFLE(1, 1, 1, 1));
    __m128 z = _mm_shuffle_ps(row, row, _MM_SHUFFLE(2, 2, 2, 2));
    __m128 w = _mm_shuffle_ps(row, row, _MM_SHUFFLE(3, 3, 3, 3));
    return _mm_add_ps(_mm_add_ps(_mm_mul_ps(w, m.r[3]), _mm_mul_ps(z, m.r[2])),
                      _mm_add_ps(_mm_mul_ps(y, m.r[1]), _mm_mul_ps(x, m.r[0])));
}

}  // namespace

// Blurs away from a point on the screen: YEBIS gets a previous camera that is
// turned a little and has a narrower view, and blurs by the difference.
void PostFxInterface::setRadialBlurParam(PPFX::IPfxContext_Dx11* context, PfxRadialBlurCoordinateSys coord_sys,
                                         const Eva::EmVector& center, float angle, const PostFxCameraState& camera) {
    sub_18007cb00(context, true);
    sub_18007cb40(context, 1);
    sub_18007cbc0(context, 1.0f, 0.1f, -1, -1, 1.0f);
    sub_18007cbe0(context, 0.0f, 0.0f);
    sub_18007cc00(context, 0.0f, 0.0f, 0);
    sub_18007cc90(context, 0.15f, -0.01f, 0.0f);

    float blur_half_fovx = atanf(tanf(angle * 0.5f) * camera.aspect);
    float prev_fovy = camera.fovy - angle;
    float half_fovx = atanf(tanf(camera.fovy * 0.5f) * camera.aspect);

    // One vector for all steps.
    Eva::EmVector v;
    PfxCoordinateSys coord_systems[] = { PFX_COORD_WORLD, PFX_COORD_VIEW, PFX_COORD_CLIP };
    convertToClipCoordinate(v, center, coord_systems[coord_sys], camera);

    // The point on the near plane, and its angles from the middle.
    float near_clip = fabsf(camera.near_clip);
    float half_fovy = camera.fovy * 0.5f;
    float height = tanf(half_fovy) * (near_clip + near_clip);
    float width = height * camera.aspect;
    v = Eva::EmVector(width * 0.5f * v.x, height * 0.5f * v.y, near_clip, 0.0f);
    const Eva::EmVector position = v;
    const Eva::EmVector forward(0.0f, 0.0f, 1.0f, 0.0f);

    v.x = 0.0f;
    normalize(v);
    v = cross(forward, v);
    float sine = vectorLength(v);
    if (v.x > 0.0f) sine = -sine;
    float rate_y = asinf(sine) / half_fovy;

    v = position;
    v.y = 0.0f;
    normalize(v);
    v = cross(forward, v);
    sine = vectorLength(v);
    if (!(v.y > 0.0f)) sine = -sine;
    float rate_x = asinf(sine) / half_fovx;

    float x = tanf(rate_x * blur_half_fovx) * near_clip;
    float y = tanf(angle * rate_y * 0.5f) * near_clip;
    v = Eva::EmVector(x, y, near_clip, 0.0f);
    v.x *= 0.85f;
    normalize(v);

    // The turn from the middle to that direction, then its inverse.
    v = forward + v;
    normalize(v);
    Eva::EmQuat turn;
    turn.v = _mm_setr_ps(forward.y * v.z - forward.z * v.y, forward.z * v.x - forward.x * v.z,
                         forward.x * v.y - forward.y * v.x,
                         forward.x * v.x + forward.y * v.y + forward.z * v.z);
    float norm = turn.x * turn.x + turn.y * turn.y + turn.z * turn.z + turn.w * turn.w;
    if (norm == 0.0f) {
        turn = Eva::EmMathConst::qIdentity;
    } else {
        turn.v = _mm_div_ps(_mm_setr_ps(-turn.x, -turn.y, -turn.z, turn.w), _mm_set1_ps(norm));
    }
    Eva::EmMatrix rotation;
    matrixFromQuat(rotation, turn);
    Eva::EmMatrix prev_view;
    prev_view.r[0] = transformRow(camera.view_matrix.r[0], rotation);
    prev_view.r[1] = transformRow(camera.view_matrix.r[1], rotation);
    prev_view.r[2] = transformRow(camera.view_matrix.r[2], rotation);
    prev_view.r[3] = transformRow(camera.view_matrix.r[3], rotation);
    sub_18007b470(context, camera.near_clip, camera.far_clip, (std::max)(prev_fovy, 0.000001f));
    sub_18007b5d0(context, &prev_view, true);
}

// Hands the state of the frame to YEBIS.
void PostFxInterface::applyYebisPfxState(PPFX::IPfxContext_Dx11* context, const PostFxInitConfig& config,
                                         const PostFxState_Yebis& cur_state,
                                         const PostFxColorFilterState_Yebis& color_filter,
                                         const PostFxState_Yebis&, const PostFxCameraState& camera_state,
                                         const PostFxRuntimeState_Yebis& runtime_state) {
    sub_18007b5f0(context, 1.0f / runtime_state.frame_per_sec);
    sub_18007b430(context, camera_state.near_clip, camera_state.far_clip, camera_state.fovy);
    sub_18007b470(context, camera_state.prev_near_clip, camera_state.prev_far_clip, camera_state.prev_fovy);
    sub_18007b590(context, &camera_state.view_matrix, true);
    sub_18007b5d0(context, &camera_state.prev_view_matrix, true);
    sub_18007d0a0(context, calcDepthFactorRangeNear(camera_state, cur_state), 0.0f);

    int mode = 0;
    if (cur_state.enables[0]) mode = cur_state.u20;
    sub_18007b650(context, cur_state.u14, cur_state.u18, 1, (std::max)(cur_state.u1c, FLT_MIN));
    sub_18007b670(context, mode);
    if (!cur_state.unk24_enable || !runtime_state.tex_buf ||
        sub_18007d4f0(context, 5, runtime_state.tex_buf, runtime_state.tex_width, runtime_state.tex_height, 0x57) != 0) {
        sub_18007d4b0(context, 0, 0);
    }

    sub_18007c2a0(context, 0, cur_state.enables[1]);
    sub_18007c3e0(context, 0, 0, 0.5f, 1.0f);
    sub_18007c3c0(context, 0, 0, -1.0f);
    sub_18007c400(context, 0, 0.5f, 0.5f);

    // Depth of field.
    sub_18007b8d0(context, cur_state.enables[2]);
    sub_18007d6f0(context, 0);
    float focus = camera_state.near_clip;
    if (cur_state.depth_factor_range_near >= focus) {
        focus = (std::min)(cur_state.depth_factor_range_near, camera_state.far_clip);
    }
    if (sub_18007c2c0(context, 0)) focus = sub_18007c2f0(context, -1);
    sub_18007b910(context, focus, cur_state.u2c, 0.024f);
    sub_18007d730(context, cur_state.depth_factor_mode, cur_state.u34);

    // Motion blur.
    sub_18007cb00(context, cur_state.enables[3]);
    sub_18007cb40(context, 2);
    float elapsed = Afx::IFramework::GetInstance()->DoGetTimer()->GetElapsedTime();
    sub_18007cbc0(context, cur_state.u3c / (elapsed * 60.0f), 0.1f, -1, -1, 1.0f);
    sub_18007cbe0(context, 0.0f, 0.0f);
    sub_18007cc00(context, 0.0f, 0.0f, 0);
    sub_18007cc90(context, cur_state.u40, -0.01f, 0.0f);
    if (cur_state.enables[4]) {
        setRadialBlurParam(context, static_cast<PfxRadialBlurCoordinateSys>(cur_state.u48), cur_state.u50,
                           cur_state.u60, camera_state);
    }

    // Exposure.
    sub_18007c100(context, 0, cur_state.enables[6]);
    sub_18007c1e0(context, 0, cur_state.u6c, 1.0f);
    sub_18007c220(context, 0, 0.5f, 0.85f, 7.0f, -1.0f, -1.0f, 1.0f, 1.0f);
    sub_18007c200(context, 0, 0, -1.0f);
    float exposure = cur_state.u64;
    if (sub_18007c120(context, 0)) exposure = sub_18007c150(context, -1);
    sub_18007c4e0(context, exposure);
    sub_18007c500(context, 0x30003, cur_state.u68);
    if (!cur_state.enables[5]) sub_18007c4c0(context, 1.0f, 1.0f, -1, 32.0f, -FLT_MAX);

    applyColorFilter(context, cur_state, color_filter, config);
    if (!cur_state.enables[7]) sub_18007ddb0(context, 0);
    sub_18007c520(context, cur_state.enables[8] ? cur_state.uc0 : 1.0f, -FLT_MAX);
    sub_18007c930(context, cur_state.enables[9]);
    sub_18007c970(context, 3, &Param2(0.0f, 0.0f), &Param2(0.0f, 0.0f), &Param2(0.0f, 0.0f));
    sub_18007c970(context, 3, &Param2(0.02f, 0.02f), &Param2(0.0f, 0.0f), &Param2(0.0f, 0.0f));
    sub_18007ca20(context, cur_state.enables[10]);
    sub_18007b0f0(context, !cur_state.enables[11] ? 3 : 0);
    sub_18007c7f0(context, cur_state.enables[12]);
    sub_18007c830(context, cur_state.uc4, camera_state.fovy);
    sub_18007c420(context, cur_state.enables[13]);
    sub_18007c440(context, cur_state.uc8, cur_state.ucc, cur_state.ud0);
    sub_18007c460(context, 0.0f);
    sub_18007ddb0(context, 3);
    sub_18007ddb0(context, 2);

    // Light shafts: the place of the light on the screen.
    sub_18007b750(context, cur_state.enables[14]);
    {
        const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
        Eva::EmMatrix view;
        copyRows(view, identity);
        Game::Common::mulMatrix(view, camera_state.view_matrix);
        Eva::EmMatrix proj;
        copyRows(proj, identity);
        float ys = 1.0f / tanf(camera_state.fovy * 0.5f);
        float xs = ys / camera_state.aspect;
        float inv_range = 1.0f / (camera_state.far_clip - camera_state.near_clip);
        proj.m[0][0] = xs;
        proj.m[1][1] = ys;
        proj.m[2][2] = camera_state.far_clip * inv_range;
        proj.m[2][3] = 1.0f;
        proj.m[3][2] = -(camera_state.near_clip * camera_state.far_clip * inv_range);
        proj.m[3][3] = 0.0f;
        const Eva::EmMatrix view_proj = mulProj(view, proj);
        Eva::EmVector clip = transformPoint(cur_state.light_shaft_source_pos, view_proj);
        clip.v = _mm_div_ps(clip.v, _mm_shuffle_ps(clip.v, clip.v, _MM_SHUFFLE(3, 3, 3, 3)));
        sub_18007b870(context, (clip.x + 1.0f) * 0.5f, 0.5f - clip.y * 0.5f);
        float depth = cur_state.uf0 ? 0.0f : clip.z;
        Game::Common::System::RenderSettingDesc settings;
        Game::Common::System::RenderSettings::GetDesc(settings);
        float scale = 1.0f;
        if (settings.unk14 == 2) scale = 0.5f;
        float strength = cur_state.u110;
        sub_18007b7b0(context,
                      &Param4(strength * cur_state.u100.r * scale, strength * cur_state.u100.g * scale,
                              strength * cur_state.u100.b * scale, cur_state.u100.a),
                      cur_state.u114, cur_state.u118, depth, 0, cur_state.u11c, cur_state.u120, cur_state.u124);
    }
    sub_18007b7f0(context, 0.5f, 0.261799395f, 0.5f, 1.0f, &Param4(1.0f));

    sub_18007cf30(context, cur_state.enables[15]);
    sub_18007cfa0(context, 1.0f, 1.0f, &Param4(1.0f), &Param2(1.0f), &Param3(0.0f));
    sub_18007d000(context, 3, 2.7f, 0.28f);
    sub_18007d030(context, cur_state.u128, cur_state.u12c, 0);
    sub_18007d050(context, cur_state.u130.r, cur_state.u130.g, cur_state.u130.b);
    sub_18007d080(context, cur_state.u140, cur_state.u144);
    int num = runtime_state.ctrlr_data.num;
    const PostFxData_Yebis* data = nullptr;
    if (num > 0) data = runtime_state.ctrlr_data.data;
    sub_18007cf70(context, num > 0 ? num : 0, data, true);

    sub_18007c8d0(context, cur_state.enables[16]);
    sub_18007c910(context, cur_state.u148, cur_state.u14c, cur_state.u150, cur_state.u154, cur_state.u158);
    sub_18007c730(context, cur_state.enables[17] ? cur_state.u15c : 0.0f, 0.05f);
    sub_18007ca80(context, cur_state.full_screen_blur_enable);
    sub_18007cac0(context, &Param4(cur_state.full_screen_blur_strength), 0.005f, true, true);
    sub_18007cae0(context, -1);
}

// Fades the picture to a color: all of it at rate 1. GUESS: name.
void setColorFadeMatrix(PPFX::IPfxContext_Dx11* context, int index, float r, float g, float b, float rate) {
    float matrix[4][4] = {
        { 1.0f - rate, 0.0f, 0.0f, 0.0f },
        { 0.0f, 1.0f - rate, 0.0f, 0.0f },
        { 0.0f, 0.0f, 1.0f - rate, 0.0f },
        { r * rate, g * rate, b * rate, 1.0f },
    };
    sub_18007de40(context, index, matrix);
}

// Sets the colors of the picture: the filter of the state first, then the one
// that is kept apart, a fade to a color for each, and the brightness that
// PostFxInitConfig gives for the value unk164 of the state. GUESS: name.
void applyColorFilter(PPFX::IPfxContext_Dx11* context, const PostFxState_Yebis& state,
                      const PostFxColorFilterState_Yebis& color_filter, const PostFxInitConfig& config) {
    if (!context) return;
    sub_18007ddb0(context, 0);
    sub_18007ddb0(context, 1);

    sub_18007de60(context, 0, state.u70 * 0.0174532924f, true);
    sub_18007dec0(context, 0, state.u74);
    sub_18007df20(context, 0, state.u78, state.u7c, state.u80);
    sub_18007df80(context, 0, state.u84, state.u88, state.u8c);
    sub_18007dfc0(context, 0, state.u90, state.u94, state.u98, 0.0f);
    sub_18007e0e0(context, 0, state.u9c, state.ua0);

    sub_18007de60(context, 0, color_filter.enable * 0.0174532924f, true);
    sub_18007dec0(context, 0, color_filter.f04);
    sub_18007df20(context, 0, color_filter.f08, color_filter.f0c, color_filter.f10);
    sub_18007df80(context, 0, color_filter.f14, color_filter.f18, color_filter.f1c);
    sub_18007dfc0(context, 0, color_filter.f20, color_filter.f24, color_filter.f28, 0.0f);
    sub_18007e0e0(context, 0, color_filter.color_temp, color_filter.f30);

    setColorFadeMatrix(context, 0, state.ub0.r, state.ub0.g, state.ub0.b, state.ub0.a);
    setColorFadeMatrix(context, 0, color_filter.f40, color_filter.f44, color_filter.f48, color_filter.f4c);

    float scale = lerp(config.unkac, config.unkb0, state.unk164);
    float value = lerp(config.unkb4, config.unkb8, state.unk164);
    sub_18007df20(context, 0, scale, scale, scale);
    sub_18007dc90(context, value);
}

int PostFxInterface::UsesVelocity() const {
    PostFxState_Yebis state;
    GetCurFrameYebisPostFxState(state);
    return state.u03 != 0;
}

int PostFxInterface::UsesOptimizedDepthFactor() const {
    PostFxState_Yebis state;
    GetCurFrameYebisPostFxState(state);
    if (state.u02 != 0 || state.u03 != 0) {
        return 1;
    }
    return 0;
}

int PostFxInterface::SaveStates() {
    if (m_initialized == 0) {
        return 0;
    }
    for (unsigned int i = 0; i < m_screen_num; ++i) {
        m_saved_states[i] = m_cur_frame_states[i];
    }
    m_saved_camera_state = m_camera_state;
    return 1;
}

void PostFxInterface::SetVelocityMapShaderConstant(Eva::EmDrawContext* context, Eva::EmVshConst reg) {
    context->GetShaderContext();
    PostFxState_Yebis state;
    GetCurFrameYebisPostFxState(state);
    const Eva::EmCamera* cam = m_camera_getter();
    float aspect = 1.77777767f;
    if (cam != nullptr) {
        aspect = cam->GetAspect();
    }
    float c[4];
    c[0] = 0.1f;
    c[1] = aspect;
    c[2] = state.velocity_scale;
    c[3] = 1.0f;
    context->GetGeDeviceContext()->SetVertexShaderConstantF(reg, c, 1);
}

int PostFxInterface::RestoreStates() {
    if (m_initialized == 0) {
        return 0;
    }
    m_camera_state = m_saved_camera_state;
    for (unsigned int i = 0; i < m_screen_num; ++i) {
        m_cur_frame_states[i] = m_saved_states[i];
    }
    for (unsigned int i = 0; i < m_init_config.flags; ++i) {
        m_state_mgr->UpdateState(m_cur_frame_states[i], i);
    }
    return 1;
}

void PostFxInterface::MakePostFxRenderPassTaskState(int update_arg, int render_arg,
                                                    RenderPass::SubScenePriority update_prio,
                                                    RenderPass::SubScenePriority render_prio,
                                                    RenderPass::SubScenePriority distortion_prio,
                                                    void (*pre_distortion_cb)(Eva::EmDrawContext*)) {
    RenderPass::State* st = RenderPass::GetNextTaskState();
    st->m_task.Set(&updatePostFx, "Update PostEffect", update_arg, update_prio, 0);

    st = RenderPass::GetNextTaskState();
    st->m_task.Set(&renderPostFx, "Render PostEffect", render_arg, render_prio, 0);
    st->m_postfx.context = m_ybs_pfx_context;
    st->m_postfx.cmd_id = m_cmd_apply_effects;
    st->m_postfx.cmd_active_view = m_cmd_set_active_view;
    st->m_postfx.skip_target = isOutputResultToTempBuffer() ? 0 : 1;

    if (isOutputResultToTempBuffer()) {
        st = RenderPass::GetNextTaskState();
        st->m_task.Set(&renderPreDistortion, "Pre Distortion", render_arg, static_cast<int>(distortion_prio) - 1, 0xb);
        st->m_pre_distortion_cb = pre_distortion_cb;

        st = RenderPass::GetNextTaskState();
        st->m_render_flags |= 4;
        st->m_task.Set(&renderDistortionGround, "Render Distortion Ground", render_arg, distortion_prio, 0);
        st->m_blend = 0x1220122;
        st->m_post.mode = 1;

        st = RenderPass::GetNextTaskState();
        st->m_render_flags |= 4;
        st->m_task.Set(&renderSyncFinalOutputAndAdditionalOutput, "Draw Back Additional Output Buffer to System", render_arg, distortion_prio, 2);
        st->m_blend = 0x1220122;
        st->m_post.mode = 1;
    }
}

void PostFxInterface::updatePostFxCameraState() {
    Eva::EmShaderContext* sc = Eva::EmDraw::GetInstance()->GetContext(0)->GetShaderContext();
    PostFxCameraState state;
    GetInstancePtr()->getPostFxCameraState(state);
    if (m_prev_camera_getter != nullptr && m_prev_camera_getter() != nullptr) {
        const Eva::EmCamera* prev_cam = m_prev_camera_getter();
        if (prev_cam != nullptr) {
            prev_cam->GetClip(state.prev_near_clip, state.prev_far_clip);
            state.prev_fovy = prev_cam->GetFovY();
            state.prev_aspect = prev_cam->GetAspect();
            state.prev_view_matrix = prev_cam->GetViewMatrix();
        }
    } else {
        state.prev_near_clip = state.near_clip;
        state.prev_far_clip = state.far_clip;
        state.prev_fovy = state.fovy;
        state.prev_aspect = state.aspect;
        sc->GetViewMatrixPrev(state.prev_view_matrix);
    }
    const Eva::EmCamera* cam = m_camera_getter();
    if (cam != nullptr) {
        cam->GetClip(state.near_clip, state.far_clip);
        state.fovy = cam->GetFovY();
        state.aspect = cam->GetAspect();
    }
    sc->GetViewMatrix(state.view_matrix);
    m_camera_state = state;
}

void PostFxInterface::Initialize(const PostFxInitConfig& config) {
    GE::Engine* engine = GE::Engine::GetInstance();
    if (checkAndResetFinalizeRequested()) {
        m_initialized = 1;
        return;
    }
    finalizeImmediate();
    m_init_config.Copy(config);
    m_state_mgr = XG_NEW PostFxStateMgrYebis(m_init_config.flags);
    m_color_filter_state_mgr = XG_NEW PostFxColorFilterStateMgrYebis(m_init_config.flags);
    m_prev_frame_states = XG_NEW PostFxState_Yebis[m_init_config.flags];
    m_cur_frame_states = XG_NEW PostFxState_Yebis[m_init_config.flags];
    m_ybs_pfx_context = sub_18007ec20();
    m_runtime_state = PostFxRuntimeState_Yebis();

    PostFxState_Yebis state;
    for (unsigned int i = 0; i < m_init_config.flags; ++i) {
        if (m_state_mgr->m_states && i < m_state_mgr->m_screen_num) {
            state = m_state_mgr->m_states[i];
        }
        state.unk164 = m_init_config.unkbc;
        if (m_state_mgr->m_states && i < m_state_mgr->m_screen_num) {
            m_state_mgr->m_states[i] = state;
        }
    }

    unsigned int full_w = 0, full_h = 0;
    Eva::EmDraw::GetInstance()->GetFullScreenSize(full_w, full_h);

    PostFxContextInitDescDev dev_desc;
    dev_desc.p1 = 0;
    dev_desc.p0 = reinterpret_cast<unsigned long long>(engine->GetContext()->context);
    if (isOutputResultToTempBuffer()) {
        Eva::EmCanvas* c = Eva::EmCanvasPortfolio::GetInstance()->GetCanvas(config.last_result_buffer);
        dev_desc.p2 = reinterpret_cast<unsigned long long>(c->GetTargetBuffer());
    } else {
        GE::RawSurface* bb = GE::Engine::GetInstance()->GetBackBuffer(0);
        dev_desc.p2 = *reinterpret_cast<unsigned long long*>(bb);
    }

    if (m_init_config.output_to_system_flag0 == 0) {
        // Retail 0x18006c2ea..0x18006c308 calls EmCanvasPortfolio::GetInstance() flags times and
        // discards the return value (likely a stripped debug/assert check).
        for (unsigned int i = 0; i < m_init_config.flags; ++i) {
            Eva::EmCanvasPortfolio::GetInstance();
        }
    }
    if (isOutputResultToTempBuffer()) {
        // Retail 0x18006c31c..0x18006c368 initializes identity screen->buffer mapping [0..7].
        for (int i = 0; i < 8; ++i) {
            m_screen_buffer_indices[i] = i;
        }
    }

    PostFxContextInitDescInner inner;
    inner.unk00 = config.flags;
    inner.unk48 = 0x780;
    m_context_init_desc.dev_desc = dev_desc;
    m_context_init_desc.inner = inner;
    m_context_init_desc.unk130 = 0x18a6800e;
    m_context_init_desc.frame_rate = config.frame_rate;
    m_runtime_state.frame_per_sec = config.frame_rate;

    if (config.color_canvas != INVALID_CANVAS) {
        Eva::EmCanvas* c = Eva::EmCanvasPortfolio::GetInstance()->GetCanvas(config.color_canvas);
        if (c != nullptr) {
            unsigned int w, h;
            c->GetPixelSizeTex(w, h);
            m_context_init_desc.unk138 = c->GetTextureBuffer();
            m_context_init_desc.unk140 = w;
            m_context_init_desc.unk144 = h;
        }
    }
    if (config.unk04 != INVALID_CANVAS) {
        Eva::EmCanvas* c = Eva::EmCanvasPortfolio::GetInstance()->GetCanvas(config.unk04);
        if (c != nullptr) {
            unsigned int w, h;
            c->GetPixelSizeTex(w, h);
            m_context_init_desc.unk148 = c->GetTextureBuffer();
            m_context_init_desc.unk150 = w;
            m_context_init_desc.unk154 = h;
        }
    }
    if (config.unk08 != INVALID_CANVAS) {
        Eva::EmCanvas* c = Eva::EmCanvasPortfolio::GetInstance()->GetCanvas(config.unk08);
        if (c != nullptr) {
            unsigned int w, h;
            c->GetPixelSizeTex(w, h);
            m_context_init_desc.unk158 = c->GetTextureBuffer();
            m_context_init_desc.unk160 = w;
            m_context_init_desc.unk164 = h;
        }
    }

    m_cmd_init_context = engine->RegisterUserCommand(&ge_cmd_YbsPfxInitContext);
    m_cmd_apply_state = engine->RegisterUserCommand(&ge_cmd_YbsPfxApplyState);
    m_cmd_apply_effects = engine->RegisterUserCommand(&ge_cmd_YbsPfxApplyEffects);
    m_cmd_set_destination = engine->RegisterUserCommand(&ge_cmd_YbsPfxSetDestination);
    m_cmd_set_active_view = engine->RegisterUserCommand(&ge_cmd_YbsPfxSetActiveView);

    m_camera_getter = config.get_camera;
    m_prev_camera_getter = config.get_prev_camera;

    Eva::EmSamplerMemoryPool* pool = Eva::EmSamplerMemoryPool::GetInstance();
    if (pool != nullptr) {
        GE::SamplerCreationDesc desc;
        desc.address_u = 3;
        desc.address_v = 3;
        desc.filter_min = 1;
        desc.filter_mag = 1;
        desc.filter_mip = 2;
        m_samplers[0] = pool->CreateAddSampler(desc);
        m_samplers[1] = pool->CreateAddSampler(desc);
        desc.address_u = 2;
        desc.address_v = 2;
        desc.filter_min = 1;
        desc.filter_mag = 1;
        desc.filter_mip = 2;
        m_samplers[2] = pool->CreateAddSampler(desc);
    }

    m_initialized = 1;
    setContextInitPhase(PFX_CONTEXT_INIT_REQUESTED);
}

}  // namespace PostFx
}  // namespace XG
