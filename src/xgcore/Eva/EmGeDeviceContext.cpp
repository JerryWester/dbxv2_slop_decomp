#include "Eva/EmDrawContext.h"
#include <string.h>
#include "XG/Heap.h"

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


// GE::DeviceBase setters, inlined here by LTCG (bodies as in GE/Device.cpp).
namespace {

enum {
    CMD_END = 0x01,
    CMD_COLOR_WRITE = 0x0f,
    CMD_DEPTH_TEST = 0x10,
    CMD_DEPTH_WRITE = 0x11,
    CMD_ALPHA_FUNC = 0x14,
    CMD_STENCIL_TEST = 0x15,
    CMD_STENCIL_FUNC = 0x16,
    CMD_STENCIL_MASK = 0x17,
    CMD_STENCIL_OP = 0x18,
    CMD_DEPTH_BIAS = 0x1b,
    CMD_BLEND_STATE = 0x1c,
    CMD_DRAW = 0x1f,
    CMD_DRAW_INSTANCED_INDIRECT = 0x20,
    CMD_DRAW_INDEXED = 0x21,
    CMD_DRAW_INDEXED_INSTANCED = 0x22,
    CMD_DRAW_INDEXED_INSTANCED_INDIRECT = 0x23,
    CMD_DRAW_DIRECT = 0x24,
    CMD_DRAW_INDEXED_DIRECT = 0x25,
    CMD_VERTEX_BUFFER = 0x28,
    CMD_INDEX_BUFFER = 0x29,
    CMD_INPUT_LAYOUT = 0x2a,
    CMD_VERTEX_SHADER = 0x2b,
    CMD_PIXEL_SHADER = 0x2c,
    CMD_VS_CONSTANT_FLOAT_POINTER = 0x30,
    CMD_PS_CONSTANT_FLOAT = 0x33,
    CMD_PS_CONSTANT_FLOAT_POINTER = 0x34,
    CMD_CLIP_PLANE = 0x3d,
    CMD_RAW_COLOR_SURFACE = 0x41,
    CMD_RAW_TEXTURE = 0x4a,
};

// Pixel shader register that holds the alpha test reference.
const unsigned int ALPHA_REF_REGISTER = 15;

inline unsigned long long stageArg(unsigned int stage) {
    GE::CommandArg arg;
    arg.stage = static_cast<GE::ShaderStage>(stage);
    return arg.u64;
}

inline unsigned long long floatArg(float f) {
    GE::CommandArg arg;
    arg.f = f;
    return arg.u64;
}

inline void devStateInt(GE::DeviceBase& d, unsigned int id, int value) {
    unsigned long long* cmd = d.m_command_list->Allocate(2, 8);
    cmd[0] = (id << 16) | 2;
    cmd[1] = value;
}

inline void devStateUint(GE::DeviceBase& d, unsigned int id, unsigned int value) {
    unsigned long long* cmd = d.m_command_list->Allocate(2, 8);
    cmd[0] = (id << 16) | 2;
    cmd[1] = value;
}

inline void devSetColorWrite(GE::DeviceBase& d, unsigned int mask, unsigned int index) {
    unsigned long long* cmd = d.m_command_list->Allocate(3, 8);
    cmd[0] = (CMD_COLOR_WRITE << 16) | 3;
    cmd[1] = index;
    cmd[2] = mask;
}

inline void devSetAlphaFunc(GE::DeviceBase& d, unsigned int func, unsigned int ref) {
    unsigned long long* cmd = d.m_command_list->Allocate(3, 8);
    cmd[0] = (CMD_ALPHA_FUNC << 16) | 3;
    cmd[1] = func;
    cmd[2] = ref;
}

inline void devSetStencilFunc(GE::DeviceBase& d, unsigned int func, unsigned int ref, unsigned int mask) {
    unsigned long long* cmd = d.m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_STENCIL_FUNC << 16) | 4;
    cmd[1] = func;
    cmd[2] = ref;
    cmd[3] = mask;
}

inline void devSetStencilOp(GE::DeviceBase& d, unsigned int fail, unsigned int zfail, unsigned int pass) {
    unsigned long long* cmd = d.m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_STENCIL_OP << 16) | 4;
    cmd[1] = fail;
    cmd[2] = zfail;
    cmd[3] = pass;
}

inline void devSetBlendState(GE::DeviceBase& d, unsigned int index, GE::Blend blend) {
    unsigned long long* cmd = d.m_command_list->Allocate(3, 8);
    cmd[0] = (CMD_BLEND_STATE << 16) | 3;
    cmd[1] = index;
    cmd[2] = blend.value;
}

// GE::DeviceBase::SetPixelShaderConstantFloat for one register.
inline void devSetPixelShaderConstant(GE::DeviceBase& d, unsigned int reg, const GE::Vector4& value) {
    unsigned long long* cmd = d.m_command_list->Allocate(6, 16);
    cmd[0] = (CMD_PS_CONSTANT_FLOAT << 16) | 6;
    cmd[1] = reg;
    memcpy(&cmd[4], &value, sizeof(value));
}

inline void devSetResource(GE::DeviceBase& d, unsigned int id, GE::Resource* resource) {
    if (!resource) return;
    resource->AddRef();
    unsigned long long* cmd = d.m_command_list->Allocate(2, 8);
    cmd[0] = (id << 16) | 2;
    cmd[1] = reinterpret_cast<unsigned long long>(resource);
}

inline void devApplyPriority(GE::DeviceBase& d) {
    d.m_command_list->Allocate(1, 8)[0] = CMD_END << 16;
    d.m_command_list->SetPriority(d.m_priority->value);
}

inline unsigned int vertexCount(EmPrimitiveType type, unsigned int count) {
    switch (type) {
    case 0:
    case 5:
        return count + 2;
    case 2:
        return count * 2;
    case 3:
        return count + 1;
    case 4:
        return count * 3;
    }
    return 0;
}

inline GE::Blend blendValue(unsigned int value) {
    GE::Blend blend;
    blend.value = value;
    return blend;
}

inline unsigned int packPriority(const unsigned int* priority) {
    return ((((priority[0] << 6) | (priority[1] & 0x3f)) << 4 | (priority[2] & 0xf)) << 20) |
           (priority[3] & 0xfffff);
}

inline unsigned int packPriority(unsigned int scene, unsigned int sub, unsigned int pass, unsigned int user) {
    return ((((scene << 6) | (sub & 0x3f)) << 4 | (pass & 0xf)) << 20) | (user & 0xfffff);
}

inline void unpackPriority(unsigned int* priority, unsigned int value) {
    priority[0] = value >> 30;
    priority[1] = (value >> 24) & 0x3f;
    priority[2] = (value >> 20) & 0xf;
    priority[3] = value & 0xfffff;
}

// GE::SharedCmdUnit::m_unit, deleted through its virtual destructor.
struct OwnedCmdUnit {
    virtual ~OwnedCmdUnit();
};

}  // namespace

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


// Render states ----------------------------------------------------------------

void EmGeDeviceContext::SetZBufferState(int enable, int write) {
    devStateInt(m_device, CMD_DEPTH_TEST, enable);
    devStateInt(m_device, CMD_DEPTH_WRITE, write);
    m_zbuffer_enable = enable;
    m_zwrite_enable = write;
}

void EmGeDeviceContext::ApplyZBufferState() {
    devStateInt(m_device, CMD_DEPTH_TEST, m_zbuffer_enable);
    devStateInt(m_device, CMD_DEPTH_WRITE, m_zwrite_enable);
}

void EmGeDeviceContext::SetZTestFunc(EmCmpType func) {
    pushCommand(m_device, CMD_SET_ZTEST_FUNC, static_cast<unsigned int>(func));
    m_ztest_func = func;
}

void EmGeDeviceContext::SetStencilBufferState(int enable) {
    devStateInt(m_device, CMD_STENCIL_TEST, enable);
    m_stencil_enable = enable;
}

void EmGeDeviceContext::ApplyStencilBufferState() { devStateInt(m_device, CMD_STENCIL_TEST, m_stencil_enable); }

void EmGeDeviceContext::SetStencilTestFunc(int ref, EmCmpType func, unsigned int read_mask, unsigned int write_mask) {
    devSetStencilFunc(m_device, func, ref, read_mask);
    devStateUint(m_device, CMD_STENCIL_MASK, write_mask);
    m_stencil_func = func;
    m_stencil_ref = ref;
    m_stencil_read_mask = read_mask;
    m_stencil_write_mask = write_mask;
}

void EmGeDeviceContext::ApplyStencilTestFunc() {
    devSetStencilFunc(m_device, m_stencil_func, m_stencil_ref, m_stencil_read_mask);
    devStateUint(m_device, CMD_STENCIL_MASK, m_stencil_write_mask);
}

void EmGeDeviceContext::SetStencilOperation(EmStencilOp fail, EmStencilOp zfail, EmStencilOp pass) {
    devSetStencilOp(m_device, fail, zfail, pass);
    m_stencil_fail = fail;
    m_stencil_zfail = zfail;
    m_stencil_pass = pass;
}

void EmGeDeviceContext::ApplyStencilOperation() {
    devSetStencilOp(m_device, m_stencil_fail, m_stencil_zfail, m_stencil_pass);
}

void EmGeDeviceContext::SetBlendState(unsigned int index, GE::Blend blend) {
    devSetBlendState(m_device, index, blend);
    m_blend[index] = blend;
}

void EmGeDeviceContext::ApplyBlendState(unsigned int index) { devSetBlendState(m_device, index, m_blend[index]); }

// The alpha test runs in the pixel shader: the reference goes to c15 as 0..1.
static inline void setAlphaReference(GE::DeviceBase& device, int enable, int ref) {
    GE::Vector4 value;
    value.x = enable ? ref * (1.0f / 255.0f) : 0.0f;
    value.y = 0.0f;
    value.z = 0.0f;
    value.w = 0.0f;
    devSetPixelShaderConstant(device, ALPHA_REF_REGISTER, value);
}

void EmGeDeviceContext::SetAlphaTestState(int enable) {
    setAlphaReference(m_device, enable, m_alpha_test_ref);
    m_alpha_test_enable = enable;
}

void EmGeDeviceContext::ApplyAlphaTestState() { setAlphaReference(m_device, m_alpha_test_enable, m_alpha_test_ref); }

void EmGeDeviceContext::SetAlphaTestFunc(EmCmpType func, int ref) {
    devSetAlphaFunc(m_device, func, ref);
    m_alpha_test_func = func;
    m_alpha_test_ref = ref;
    setAlphaReference(m_device, m_alpha_test_enable, ref);
}

void EmGeDeviceContext::ApplyAlphaTestFunc() { devSetAlphaFunc(m_device, m_alpha_test_func, m_alpha_test_ref); }

void EmGeDeviceContext::SetColorBufferMask(unsigned int mask) {
    devSetColorWrite(m_device, mask, 0);
    m_color_mask[0] = mask;
}

void EmGeDeviceContext::SetColorBufferMaskMrt(unsigned int mask, unsigned int index) {
    devSetColorWrite(m_device, mask, index);
    m_color_mask[index] = mask;
}

void EmGeDeviceContext::ApplyColorBufferMaskMrt(unsigned int index) {
    devSetColorWrite(m_device, m_color_mask[index], index);
}

void EmGeDeviceContext::SetCullMode(EmCullMode mode) {
    pushCommand(m_device, CMD_SET_CULL_MODE, static_cast<unsigned int>(mode));
    m_cull_mode = mode;
}

void EmGeDeviceContext::SetViewport(const EmViewportRange& range) {
    m_device.SetViewport(range.x, range.y, range.width, range.height, range.min_z, range.max_z);
    m_viewport = range;
}

void EmGeDeviceContext::SetClipPlane(unsigned int index, const EmVector& plane) {
    const __m128 v = plane.v;
    unsigned long long* cmd = m_device.m_command_list->Allocate(6, 8);
    cmd[0] = (CMD_CLIP_PLANE << 16) | 6;
    cmd[1] = index;
    cmd[2] = floatArg(_mm_cvtss_f32(v));
    cmd[3] = floatArg(_mm_cvtss_f32(_mm_shuffle_ps(v, v, 0x55)));
    cmd[4] = floatArg(_mm_cvtss_f32(_mm_shuffle_ps(v, v, 0xaa)));
    cmd[5] = floatArg(_mm_cvtss_f32(_mm_shuffle_ps(v, v, 0xff)));
}

void EmGeDeviceContext::SetDepthBias(float bias, float slope_bias) {
    unsigned long long* cmd = m_device.m_command_list->Allocate(3, 8);
    cmd[0] = (CMD_DEPTH_BIAS << 16) | 3;
    cmd[1] = floatArg(bias);
    cmd[2] = floatArg(slope_bias);
}

// Shaders and resources ----------------------------------------------------------

void EmGeDeviceContext::SetInputLayout(GE::InputLayout* layout) { devSetResource(m_device, CMD_INPUT_LAYOUT, layout); }

void EmGeDeviceContext::SetVertexShader(const void* shader) {
    devSetResource(m_device, CMD_VERTEX_SHADER, static_cast<GE::Resource*>(const_cast<void*>(shader)));
}

void EmGeDeviceContext::SetPixelShader(const void* shader) {
    devSetResource(m_device, CMD_PIXEL_SHADER, static_cast<GE::Resource*>(const_cast<void*>(shader)));
}

static inline void setRawTexture(GE::DeviceBase& device, unsigned int stage, unsigned int slot, const void* texture) {
    unsigned long long* cmd = device.m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_RAW_TEXTURE << 16) | 4;
    cmd[1] = stageArg(stage);
    cmd[2] = slot;
    cmd[3] = reinterpret_cast<unsigned long long>(texture);
}

void EmGeDeviceContext::SetTexture(unsigned int slot, const void* texture) { setRawTexture(m_device, 4, slot, texture); }

void EmGeDeviceContext::SetVertexTexture(unsigned int slot, const void* texture) {
    setRawTexture(m_device, 0, slot, texture);
}

void EmGeDeviceContext::SetRenderTarget(unsigned int index, const void* target) {
    m_render_target[index] = target;
    unsigned long long* cmd = m_device.m_command_list->Allocate(3, 8);
    cmd[0] = (CMD_RAW_COLOR_SURFACE << 16) | 3;
    cmd[1] = index;
    cmd[2] = reinterpret_cast<unsigned long long>(target);
}

void EmGeDeviceContext::SetVertexShaderConstantDirectF(unsigned int reg, const float* data, unsigned int count) {
    unsigned long long* cmd = m_device.m_command_list->Allocate(3, 8);
    cmd[0] = (CMD_VS_CONSTANT_FLOAT_POINTER << 16) | 3;
    cmd[1] = (reg << 16) | static_cast<unsigned long long>(count);
    cmd[2] = reinterpret_cast<unsigned long long>(data);
}

void EmGeDeviceContext::SetPixelShaderConstantDirectF(unsigned int reg, const float* data, unsigned int count) {
    unsigned long long* cmd = m_device.m_command_list->Allocate(3, 8);
    cmd[0] = (CMD_PS_CONSTANT_FLOAT_POINTER << 16) | 3;
    cmd[1] = (reg << 16) | static_cast<unsigned long long>(count);
    cmd[2] = reinterpret_cast<unsigned long long>(data);
}

void EmGeDeviceContext::SetVertexBuffer(GE::VertexBuffer* buffer, unsigned int slot, unsigned int stride,
                                        unsigned int offset) {
    if (!buffer || slot >= 16) return;
    buffer->AddRef();
    unsigned long long* cmd = m_device.m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_VERTEX_BUFFER << 16) | 4;
    cmd[1] = (stride << 16) | static_cast<unsigned long long>(offset);
    cmd[2] = slot;
    cmd[3] = reinterpret_cast<unsigned long long>(buffer);
}

void EmGeDeviceContext::SetIndexBuffer(GE::IndexBuffer* buffer) { devSetResource(m_device, CMD_INDEX_BUFFER, buffer); }

// Priority -----------------------------------------------------------------------

void EmGeDeviceContext::SetPriority(EmCommandPriority priority) {
    m_device.m_priority->value = priority.value;
    unpackPriority(m_priority, priority.value);
}

EmCommandPriority EmGeDeviceContext::GetPriority() const {
    EmCommandPriority priority;
    priority.value = packPriority(m_priority);
    return priority;
}

void EmGeDeviceContext::SavePriority() {
    m_saved_priority[0] = m_priority[0];
    m_saved_priority[1] = m_priority[1];
    m_saved_priority[2] = m_priority[2];
    m_saved_priority[3] = m_priority[3];
}

void EmGeDeviceContext::LoadPriority() {
    unsigned int scene = m_saved_priority[0];
    unsigned int sub = m_saved_priority[1];
    unsigned int pass = m_saved_priority[2];
    unsigned int user = m_saved_priority[3];
    m_priority[0] = scene;
    m_priority[1] = sub;
    m_priority[2] = pass;
    m_priority[3] = user;
    m_device.m_priority->value = ((((scene << 6) | (sub & 0x3f)) << 4 | (pass & 0xf)) << 20) | (user & 0xfffff);
}

void EmGeDeviceContext::ApplyPriority() {
    m_device.m_priority->value = packPriority(m_priority);
    devApplyPriority(m_device);
}

void EmGeDeviceContext::PushPriority() {
    if (m_command_priority_depth < 31) {
        m_command_priority[m_command_priority_depth].value = packPriority(m_priority);
        ++m_command_priority_depth;
    }
}

void EmGeDeviceContext::PopPriority() {
    unsigned int value;
    if (m_command_priority_depth == 0) {
        value = m_command_priority[0].value;
    } else {
        --m_command_priority_depth;
        value = m_command_priority[m_command_priority_depth].value;
    }
    m_device.m_priority->value = value;
    unpackPriority(m_priority, value);
}

// Maps a depth between near_z and far_z to the user priority, far first.
void EmGeDeviceContext::SetPriorityUserDepth(float depth, float near_z, float far_z) {
    float d;
    if (depth < near_z)
        d = near_z;
    else
        d = depth < far_z ? depth : far_z;
    m_priority[3] = static_cast<unsigned int>((far_z - d) / (far_z - near_z) * 1048573.0f) + 1;
}

static inline void applyPriority(EmGeDeviceContext& c, unsigned int scene, unsigned int sub, unsigned int pass,
                                 unsigned int user) {
    c.m_device.m_priority->value = packPriority(scene, sub, pass, user);
    devApplyPriority(c.m_device);
}

static inline void setBlendState(EmGeDeviceContext& c, unsigned int index, GE::Blend blend) {
    devSetBlendState(c.m_device, index, blend);
    c.m_blend[index] = blend;
}

static __forceinline void setBlendStateAll(EmGeDeviceContext& c, unsigned int value) {
    setBlendState(c, 0, blendValue(value));
    for (unsigned int i = 1; i < 8; i++) setBlendState(c, i, blendValue(value));
}

static inline void setZBufferState(EmGeDeviceContext& c, int enable, int write) {
    devStateInt(c.m_device, CMD_DEPTH_TEST, enable);
    devStateInt(c.m_device, CMD_DEPTH_WRITE, write);
    c.m_zbuffer_enable = enable;
    c.m_zwrite_enable = write;
}

// Alpha blended geometry is drawn in passes 6-8 of each scene with these blend states.
__declspec(noinline) void EmGeDeviceContext::SetAlphaBlendPriority(EmPriorityScene scene, unsigned int sub) {
    int zwrite = m_zwrite_enable;
    int zbuffer = m_zbuffer_enable;
    m_priority[0] = scene;
    m_priority[1] = sub;
    m_priority[2] = 0;
    m_priority[3] = 0;
    ApplyPriority();
    setBlendStateAll(*this, 0x1220122);
    m_priority[2] = 6;
    m_priority[3] = 0;
    applyPriority(*this, m_priority[0], m_priority[1], 6, 0);
    setBlendStateAll(*this, 0x6250625);
    m_priority[2] = 7;
    m_priority[3] = 0;
    applyPriority(*this, m_priority[0], m_priority[1], 7, 0);
    setBlendStateAll(*this, 0x2250225);
    setZBufferState(*this, zbuffer, 0);
    m_priority[2] = 8;
    m_priority[3] = 0;
    applyPriority(*this, m_priority[0], m_priority[1], 8, 0);
    setBlendStateAll(*this, 0x2650265);
    setZBufferState(*this, zbuffer, 0);
    m_priority[3] = 0xfffff;
    applyPriority(*this, m_priority[0], m_priority[1], m_priority[2], 0xfffff);
    setBlendStateAll(*this, 0x1220122);
    setZBufferState(*this, zbuffer, zwrite);
    unsigned int system_sub = m_system_sub_scene[0];
    m_priority[0] = 0;
    m_priority[1] = system_sub;
    m_priority[2] = 0;
    m_priority[3] = 0;
    applyPriority(*this, 0, system_sub, 0, 0);
}

void EmGeDeviceContext::SetLowRezAlphaBlendPriority(EmPriorityScene scene, unsigned int sub) {
    int zwrite = m_zwrite_enable;
    int zbuffer = m_zbuffer_enable;
    m_priority[0] = scene;
    m_priority[1] = sub;
    m_priority[2] = 6;
    m_priority[3] = 0;
    ApplyPriority();
    setBlendStateAll(*this, 0x6210625);
    m_priority[2] = 7;
    m_priority[3] = 0;
    applyPriority(*this, m_priority[0], m_priority[1], 7, 0);
    setBlendStateAll(*this, 0x2210225);
    setZBufferState(*this, zbuffer, 0);
    m_priority[2] = 8;
    m_priority[3] = 0;
    applyPriority(*this, m_priority[0], m_priority[1], 8, 0);
    setBlendStateAll(*this, 0x2650265);
    setZBufferState(*this, zbuffer, 0);
    m_priority[3] = 0xfffff;
    applyPriority(*this, m_priority[0], m_priority[1], m_priority[2], 0xfffff);
    setBlendStateAll(*this, 0x1220122);
    setZBufferState(*this, zbuffer, zwrite);
    unsigned int system_sub = m_system_sub_scene[0];
    m_priority[0] = 0;
    m_priority[1] = system_sub;
    m_priority[2] = 0;
    m_priority[3] = 0;
    applyPriority(*this, 0, system_sub, 0, 0);
}

// Context ------------------------------------------------------------------------

void EmGeDeviceContext::ResetContextState(unsigned int width, unsigned int height) {
    m_zbuffer_enable = 1;
    m_zwrite_enable = 1;
    m_ztest_func = 4;
    m_stencil_enable = 0;
    m_stencil_func = 8;
    m_stencil_ref = 0;
    m_stencil_read_mask = 0xffffffff;
    m_stencil_write_mask = 0xffffffff;
    m_stencil_fail = 1;
    m_stencil_zfail = 1;
    m_stencil_pass = 1;
    for (int i = 0; i < 8; i++) m_blend[i].value = 0x1220122;
    m_alpha_test_enable = 0;
    m_alpha_test_func = 8;
    m_alpha_test_ref = 0;
    for (int i = 0; i < 8; i++) {
        m_color_mask[i] = 0xf;
        m_render_target[i] = nullptr;
    }
    m_cull_mode = 2;
    m_viewport.x = 0;
    m_viewport.y = 0;
    m_viewport.width = width;
    m_viewport.height = height;
    m_viewport.min_z = 0.0f;
    m_viewport.max_z = 1.0f;
    m_priority[0] = 0;
    m_priority[1] = 0;
    m_priority[2] = 0;
    m_priority[3] = 0;
}

void EmGeDeviceContext::ResetContextStateCommand() {
    SetZBufferState(1, 1);
    SetZTestFunc((EmCmpType)4);
    SetStencilBufferState(0);
    SetStencilTestFunc(0, (EmCmpType)8, 0xffffffff, 0xffffffff);
    SetStencilOperation((EmStencilOp)1, (EmStencilOp)1, (EmStencilOp)1);
    SetBlendState(0, blendValue(0x1220122));
    SetAlphaTestState(0);
    SetAlphaTestFunc((EmCmpType)8, 0);
    SetColorBufferMask(0xf);
    SetCullMode((EmCullMode)2);
    EmDraw* draw = EmDraw::GetInstance();
    EmViewportRange range;
    range.x = 0;
    range.y = 0;
    range.width = draw->m_width;
    range.height = draw->m_height;
    range.min_z = 0.0f;
    range.max_z = 1.0f;
    SetViewport(range);
}

// The render state part of the context (everything before the resource buffer).
void EmGeDeviceContext::CopyContext(const EmGeDeviceContext& src) {
    memcpy(this, &src, 0x1b8);
}

void EmGeDeviceContext::Create() {
    GE::SharedCmdUnit* unit = reinterpret_cast<GE::SharedCmdUnit*>(m_cmd_unit);
    if (unit->Create() == 0) {
        m_device.Create();
        m_device.m_command_list = unit;
    }
}

void EmGeDeviceContext::Release() {
    if (m_device.m_priority) {
        delete m_device.m_priority;
        m_device.m_priority = nullptr;
    }
    GE::SharedCmdUnit* unit = reinterpret_cast<GE::SharedCmdUnit*>(m_cmd_unit);
    if (unit->m_unit) {
        delete reinterpret_cast<OwnedCmdUnit*>(unit->m_unit);
        unit->m_unit = nullptr;
    }
}

void EmGeDeviceContext::BeginCommandBuffer() {
    if (m_device.m_command_list) {
        m_device.m_priority->value = 0;
        m_device.m_priority->value = 0;
        m_device.m_command_list->SetPriority(m_device.m_priority->value);
    }
    for (int scene = 0; scene < 4; scene++) SetAlphaBlendPriority((EmPriorityScene)scene, m_system_sub_scene[0]);
}

void EmGeDeviceContext::EndCommandBuffer() {
    GE::CmdUnit* unit = m_device.m_command_list;
    if (unit) {
        unit->Allocate(1, 8)[0] = CMD_END << 16;
    }
    m_command_priority_depth = 0;
}

// Draws ----------------------------------------------------------------------------

void EmGeDeviceContext::DrawPrimitive(EmPrimitiveType type, unsigned int start, unsigned int count) {
    unsigned long long* cmd = m_device.m_command_list->Allocate(5, 8);
    cmd[0] = (CMD_DRAW << 16) | 5;
    cmd[1] = type;
    cmd[2] = start;
    cmd[3] = 0;
    cmd[4] = count;
}

void EmGeDeviceContext::DrawPrimitiveDirect(EmPrimitiveType type, unsigned int count, const void* data,
                                            unsigned int stride) {
    unsigned long long* cmd = m_device.m_command_list->Allocate(6, 8);
    cmd[0] = (CMD_DRAW_DIRECT << 16) | 6;
    cmd[1] = type;
    cmd[2] = count;
    cmd[3] = 0;
    cmd[4] = stride;
    cmd[5] = reinterpret_cast<unsigned long long>(data);
}

// Copies the vertices into the command buffer, then draws them from there.
void EmGeDeviceContext::DrawPrimitiveUP(EmPrimitiveType type, unsigned int count, const void* data,
                                        unsigned int stride) {
    unsigned int vertices;
    switch (type) {
    case 0:
    case 5:
        vertices = count + 2;
        break;
    case 2:
        vertices = count * 2;
        break;
    case 3:
        vertices = count + 1;
        break;
    case 4:
        vertices = count * 3;
        break;
    default:
        return;
    }
    unsigned int size = vertices * stride;
    void* copy = reinterpret_cast<GE::SharedCmdUnit*>(m_cmd_unit)->AllocateBuffer(size, 16);
    memcpy(copy, data, size);
    DrawPrimitiveDirect(type, count, copy, stride);
}

void EmGeDeviceContext::DrawIndexedPrimitive(EmPrimitiveType type, unsigned int a, unsigned int b,
                                             unsigned int base_vertex, unsigned int d) {
    unsigned long long* cmd = m_device.m_command_list->Allocate(7, 8);
    cmd[0] = (CMD_DRAW_INDEXED << 16) | 7;
    cmd[1] = type;
    cmd[2] = b;
    cmd[3] = 0;
    cmd[4] = static_cast<int>(base_vertex);
    cmd[5] = a;
    cmd[6] = d;
}

void EmGeDeviceContext::DrawIndexedInstancedPrimitive(EmPrimitiveType type, unsigned int a, unsigned int b,
                                                      unsigned int instances, unsigned int base_vertex,
                                                      unsigned int e) {
    if (instances <= 0) return;
    unsigned long long* cmd = m_device.m_command_list->Allocate(7, 8);
    cmd[0] = (CMD_DRAW_INDEXED_INSTANCED << 16) | 7;
    cmd[1] = type;
    cmd[2] = b;
    cmd[3] = instances;
    cmd[4] = static_cast<int>(base_vertex);
    cmd[5] = a;
    cmd[6] = e;
}

void EmGeDeviceContext::DrawIndexedPrimitiveDirect(EmPrimitiveType type, unsigned int vertex_count, unsigned int count,
                                                   const unsigned short* indices, const void* vertices,
                                                   unsigned int stride) {
    unsigned long long* cmd = m_device.m_command_list->Allocate(8, 8);
    cmd[0] = (CMD_DRAW_INDEXED_DIRECT << 16) | 8;
    cmd[1] = type;
    cmd[2] = count;
    cmd[3] = 0;
    cmd[4] = stride;
    cmd[5] = vertex_count;
    cmd[6] = reinterpret_cast<unsigned long long>(indices);
    cmd[7] = reinterpret_cast<unsigned long long>(vertices);
}

void EmGeDeviceContext::DrawIndexedPrimitiveUP(EmPrimitiveType type, unsigned int vertex_count, unsigned int count,
                                               const unsigned short* indices, const void* vertices,
                                               unsigned int stride) {
    unsigned int index_count;
    switch (type) {
    case 0:
    case 5:
        index_count = count + 2;
        break;
    case 2:
        index_count = count * 2;
        break;
    case 3:
        index_count = count + 1;
        break;
    case 4:
        index_count = count * 3;
        break;
    default:
        return;
    }
    GE::SharedCmdUnit* unit = reinterpret_cast<GE::SharedCmdUnit*>(m_cmd_unit);
    unsigned int vertex_size = vertex_count * stride;
    void* vertex_copy = unit->AllocateBuffer(vertex_size, 16);
    memcpy(vertex_copy, vertices, vertex_size);
    unsigned int index_size = index_count * 2;
    void* index_copy = unit->AllocateBuffer(index_size, 16);
    memcpy(index_copy, indices, index_size);
    DrawIndexedPrimitiveDirect(type, vertex_count, count, static_cast<const unsigned short*>(index_copy), vertex_copy,
                               stride);
}

void EmGeDeviceContext::DrawInstancedIndirectPrimitive(EmPrimitiveType type, GE::GenericBuffer* args,
                                                       unsigned int offset) {
    args->AddRef();
    unsigned long long* cmd = m_device.m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_DRAW_INSTANCED_INDIRECT << 16) | 4;
    cmd[1] = type;
    cmd[2] = reinterpret_cast<unsigned long long>(args);
    cmd[3] = offset;
}

void EmGeDeviceContext::DrawIndexedInstancedIndirectPrimitive(EmPrimitiveType type, GE::GenericBuffer* args,
                                                              unsigned int offset) {
    args->AddRef();
    unsigned long long* cmd = m_device.m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_DRAW_INDEXED_INSTANCED_INDIRECT << 16) | 4;
    cmd[1] = type;
    cmd[2] = reinterpret_cast<unsigned long long>(args);
    cmd[3] = offset;
}

}  // namespace Eva
}  // namespace XG
