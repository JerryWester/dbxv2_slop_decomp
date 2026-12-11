// XG::PostFx::PostFxInterface
#include "XG/Heap.h"
#include "PostFx/PostFxInterface.h"
#include "Eva/EmCanvas.h"
#include "Eva/EmDrawContext.h"

extern "C" long sub_18007a550(void* allocator);  // PPFX::SetMemoryAllocator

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
    return (m_last_hud_chara_edge_line_buffer != INVALID_CANVAS)
        ? m_last_hud_chara_edge_line_buffer
        : INVALID_CANVAS;
}

unsigned int PostFxInterface::GetLastHudCharaEdgeLineTexture() const {
    return (m_last_hud_chara_edge_line_texture != INVALID_CANVAS)
        ? m_last_hud_chara_edge_line_texture
        : INVALID_CANVAS;
}

unsigned int PostFxInterface::GetLastPostFxResultBuffer() const {
    if (m_has_result_buffer != 0 && m_last_result_texture != INVALID_CANVAS) {
        return m_last_result_buffer;
    }
    return INVALID_CANVAS;
}

unsigned int PostFxInterface::GetLastPostFxResultTexture() const {
    if (m_has_result_buffer != 0 && m_last_result_texture != INVALID_CANVAS) {
        return m_last_result_texture;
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
    return m_screen_output_cbuffer[m_screen_buffer_indices[screen]];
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
    return m_screen_output_dbuffer[m_screen_buffer_indices[screen]];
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
    return m_screen_output_texture[m_screen_buffer_indices[screen]];
}

unsigned int PostFxInterface::GetScreenOutputTexture() const {
    return GetScreenOutputTexture(m_active_screen);
}

int PostFxInterface::IsContextInitialized() const {
    return m_context_init_phase == PFX_CONTEXT_INIT_DONE;
}

int PostFxInterface::IsPostFxResultTextureAvailable() const {
    if (m_has_result_buffer != 0 && m_last_result_texture != INVALID_CANVAS) {
        return 1;
    }
    return 0;
}

int PostFxInterface::IsRenderingEnable() {
    return m_rendering_enable;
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
        m_frame_per_sec = fps;
    }
}

int PostFxInterface::SetLastHudCharaEdgeLineAsTexture(Eva::EmDrawContext* context, unsigned int slot) const {
    Eva::EmCanvasPortfolio* portfolio = Eva::EmCanvasPortfolio::GetInstance();
    if (m_last_hud_chara_edge_line_texture != INVALID_CANVAS) {
        portfolio->SetTexture(context, slot, m_last_hud_chara_edge_line_texture);
        return 1;
    }
    portfolio->SetTexture(context, slot, 0);
    return 0;
}

int PostFxInterface::SetLastPostFxResultAsTexture(Eva::EmDrawContext* context, unsigned int slot) const {
    Eva::EmCanvasPortfolio* portfolio = Eva::EmCanvasPortfolio::GetInstance();
    if (m_has_result_buffer != 0 && m_last_result_texture != INVALID_CANVAS) {
        portfolio->SetTexture(context, slot, m_last_result_texture);
        return 1;
    }
    portfolio->SetTexture(context, slot, 0);
    return 0;
}

void PostFxInterface::SetRenderingEnable(int enable) {
    m_rendering_enable = (enable != 0);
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
    return m_clear_feedback_requested != 0;
}

int PostFxInterface::isOutputResultToSystemBuffer() const {
    if (m_output_to_system_flag0 != 0) {
        return 1;
    }
    if (m_output_to_system_flag1 != 0 && m_screen_num == 1) {
        return 1;
    }
    return 0;
}

int PostFxInterface::isOutputResultToTempBuffer() const {
    if (m_output_to_temp_flag != 0) {
        return 1;
    }
    if (m_has_result_buffer != 0) {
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

}  // namespace PostFx
}  // namespace XG
