#include "Eva/EmDrawContext.h"

namespace XG {
namespace Eva {

// GE command ids (GUESSES from the command headers).
enum {
    CMD_APPLY_RENDER_TARGET = 0x06,
    CMD_SET_RENDER_TARGET = 0x07,
    CMD_SET_ZTEST_FUNC = 0x12,
    CMD_SET_CULL_MODE = 0x1a,
    CMD_SET_ALPHA_TO_COVERAGE = 0x1e,
    CMD_SET_CLIP_PLANE_FLAG = 0x3c,
    CMD_SET_DEPTH_STENCIL = 0x42,
    CMD_SET_VERTEX_DECLARATION = 0x46,
};

// One-argument device command: a header qword (id << 16 | qwords) and the value.
static inline void pushCommand(GE::DeviceBase& device, unsigned int id, unsigned long long value) {
    unsigned long long* cmd = device.m_command_list->Allocate(2, 8);
    cmd[0] = (id << 16) | 2;
    cmd[1] = value;
}

GE::DeviceWin32Dx11* EmGeDeviceContext::GetGeDevice() { return &m_device; }
const GE::DeviceWin32Dx11* EmGeDeviceContext::GetGeDevice() const { return &m_device; }
const GE::CmdUnit* EmGeDeviceContext::GetCommandUnit() const { return reinterpret_cast<const GE::CmdUnit*>(m_cmd_unit); }
EmResBuffer* EmGeDeviceContext::GetResBuffer() { return &m_res_buffer; }
void EmGeDeviceContext::ReleaseDirectAll() { m_res_buffer.ReleaseDirectAll(); }

void* EmGeDeviceContext::AllocCommandBuffer(unsigned int size, unsigned int align) {
    GE::CommandList* list = m_device.m_command_list;
    if (!list) return nullptr;
    return list->AllocateBuffer(size, align);
}

void EmGeDeviceContext::GetZBufferState(int& enable, int& write) const {
    enable = m_zbuffer_enable;
    write = m_zwrite_enable;
}

void EmGeDeviceContext::GetZTestFunc(EmCmpType& func) const { func = (EmCmpType)m_ztest_func; }

void EmGeDeviceContext::ApplyZTestFunc() { pushCommand(m_device, CMD_SET_ZTEST_FUNC, m_ztest_func); }

void EmGeDeviceContext::GetStencilBufferState(int& enable) const { enable = m_stencil_enable; }

void EmGeDeviceContext::GetStencilTestFunc(int& ref, EmCmpType& func, unsigned int& read_mask,
                                           unsigned int& write_mask) const {
    ref = m_stencil_ref;
    func = (EmCmpType)m_stencil_func;
    read_mask = m_stencil_read_mask;
    write_mask = m_stencil_write_mask;
}

void EmGeDeviceContext::GetStencilOperation(EmStencilOp& fail, EmStencilOp& zfail, EmStencilOp& pass) const {
    fail = (EmStencilOp)m_stencil_fail;
    zfail = (EmStencilOp)m_stencil_zfail;
    pass = (EmStencilOp)m_stencil_pass;
}

void EmGeDeviceContext::GetBlendState(unsigned int index, GE::Blend& blend) const { blend = m_blend[index]; }

void EmGeDeviceContext::GetAlphaTestState(int& enable) const { enable = m_alpha_test_enable; }

void EmGeDeviceContext::GetAlphaTestFunc(EmCmpType& func, int& ref) const {
    func = (EmCmpType)m_alpha_test_func;
    ref = m_alpha_test_ref;
}

void EmGeDeviceContext::SetAlphaToCoverage(int enable) { pushCommand(m_device, CMD_SET_ALPHA_TO_COVERAGE, enable); }

void EmGeDeviceContext::GetColorBufferMask(unsigned int& mask) const { mask = m_color_mask[0]; }

void EmGeDeviceContext::GetColorBufferMaskMrt(unsigned int& mask, unsigned int index) const { mask = m_color_mask[index]; }

void EmGeDeviceContext::GetCullMode(EmCullMode& mode) const { mode = (EmCullMode)m_cull_mode; }

void EmGeDeviceContext::ApplyCullMode() { pushCommand(m_device, CMD_SET_CULL_MODE, m_cull_mode); }

void EmGeDeviceContext::GetViewport(EmViewportRange& range) const { range = m_viewport; }

void EmGeDeviceContext::SetClipPlaneFlag(unsigned int flag) { pushCommand(m_device, CMD_SET_CLIP_PLANE_FLAG, flag); }

void EmGeDeviceContext::SetVertexDeclaration(const void* decl) {
    pushCommand(m_device, CMD_SET_VERTEX_DECLARATION, reinterpret_cast<unsigned long long>(decl));
}

void EmGeDeviceContext::SetDepthStencil(const void* depth_stencil) {
    pushCommand(m_device, CMD_SET_DEPTH_STENCIL, reinterpret_cast<unsigned long long>(depth_stencil));
}

void EmGeDeviceContext::ApplyRenderTarget() {
    unsigned long long* cmd = m_device.m_command_list->Allocate(1, 8);
    cmd[0] = (CMD_APPLY_RENDER_TARGET << 16) | 1;
}

void EmGeDeviceContext::ResetRenderTarget() { pushCommand(m_device, CMD_SET_RENDER_TARGET, 0); }

int EmGeDeviceContext::IsMRT() const {
    if (m_render_target[0] && m_render_target[1]) return 1;
    return 0;
}

void EmGeDeviceContext::ClearBuffer(unsigned int flags, unsigned int color, float depth, unsigned int stencil) {
    GE::Color c;
    c.value = color;
    m_device.Clear(flags, c, depth, stencil);
}

void EmGeDeviceContext::SetVertexShaderConstantF(unsigned int reg, const float* data, unsigned int count) {
    m_device.SetVertexShaderConstantFloat(reg, data, count);
}
void EmGeDeviceContext::SetVertexShaderConstantB(unsigned int reg, const int* data, unsigned int count) {
    m_device.SetVertexShaderConstantBool(reg, data, count);
}
void EmGeDeviceContext::SetPixelShaderConstantF(unsigned int reg, const float* data, unsigned int count) {
    m_device.SetPixelShaderConstantFloat(reg, data, count);
}
void EmGeDeviceContext::SetPixelShaderConstantB(unsigned int reg, const int* data, unsigned int count) {
    m_device.SetPixelShaderConstantBool(reg, data, count);
}

void EmGeDeviceContext::SetPriorityScene(EmPriorityScene scene) { m_priority[0] = scene; }
EmPriorityScene EmGeDeviceContext::GetPriorityScene() const { return (EmPriorityScene)m_priority[0]; }
void EmGeDeviceContext::SetPrioritySubScene(unsigned int sub) { m_priority[1] = sub; }
unsigned int EmGeDeviceContext::GetPrioritySubScene() const { return m_priority[1]; }
void EmGeDeviceContext::SetPriorityPass(EmPriorityPass pass) { m_priority[2] = pass; }
EmPriorityPass EmGeDeviceContext::GetPriorityPass() const { return (EmPriorityPass)m_priority[2]; }
void EmGeDeviceContext::SetPriorityUser(unsigned int user) { m_priority[3] = user; }
unsigned int EmGeDeviceContext::GetPriorityUser() const { return m_priority[3]; }

void EmGeDeviceContext::ApplyPrioritySet(EmPriorityScene scene, unsigned int sub, EmPriorityPass pass,
                                         EmPriorityUser user) {
    m_priority[0] = scene;
    m_priority[1] = sub;
    m_priority[2] = pass;
    m_priority[3] = user;
    ApplyPriority();
}

void EmGeDeviceContext::ApplyPrioritySubScene(unsigned int sub) {
    m_priority[1] = sub;
    ApplyPriority();
}

void EmGeDeviceContext::SetSystemPrioritySubScene(EmSystemPrioritySubSceneId id, unsigned int sub) {
    m_system_sub_scene[id] = sub;
}

unsigned int EmGeDeviceContext::GetSystemPrioritySubScene(EmSystemPrioritySubSceneId id) const {
    return m_system_sub_scene[id];
}

void EmGeDeviceContext::PushCommandPriority(EmCommandPriority priority) {
    if (m_command_priority_depth < 31) {
        m_command_priority[m_command_priority_depth] = priority;
        ++m_command_priority_depth;
    }
}

EmCommandPriority EmGeDeviceContext::PopCommandPriority() {
    if (m_command_priority_depth == 0) return m_command_priority[0];
    --m_command_priority_depth;
    return m_command_priority[m_command_priority_depth];
}

}  // namespace Eva
}  // namespace XG
