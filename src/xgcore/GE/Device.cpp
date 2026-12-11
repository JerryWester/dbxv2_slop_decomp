#include "GE/Device.h"
#include "XG/Heap.h"
#include <string.h>
#include <xmmintrin.h>

namespace XG {
namespace GE {

namespace {

// 16 bytes of clear values, copied as one block.
struct Value4 {
    unsigned int v[4];
};

inline unsigned long long* newCommand(CmdUnit* unit, unsigned int id, unsigned int qwords) {
    unsigned long long* cmd = unit->Allocate(qwords, 8);
    cmd[0] = (id << 16) | qwords;
    return cmd;
}

inline unsigned long long stageArg(ShaderStage stage) {
    CommandArg arg;
    arg.stage = stage;
    return arg.u64;
}

inline unsigned long long typeArg(GenericBufferType type) {
    CommandArg arg;
    arg.buffer_type = type;
    return arg.u64;
}

inline unsigned long long floatArg(float f) {
    CommandArg arg;
    arg.f = f;
    return arg.u64;
}

// Reciprocal estimate refined by two Newton-Raphson steps.
inline __m128 reciprocal(__m128 d) {
    __m128 r = _mm_rcp_ps(d);
    r = _mm_sub_ps(_mm_add_ps(r, r), _mm_mul_ps(_mm_mul_ps(r, r), d));
    r = _mm_sub_ps(_mm_add_ps(r, r), _mm_mul_ps(_mm_mul_ps(r, r), d));
    return r;
}

// Packed A8R8G8B8 to (r, g, b, a) in [0, 1].
inline __m128 colorToVector(Color color) {
    __m128 scale = reciprocal(_mm_set1_ps(255.0f));
    unsigned int c = color.value;
    return _mm_mul_ps(scale, _mm_set_ps((float)(int)(c >> 24), (float)(int)(c & 0xff), (float)(int)((c >> 8) & 0xff),
                                        (float)(int)((c >> 16) & 0xff)));
}

union Vector4Bits {
    __m128 v;
    Vector4 f;
};

}  // namespace

// Command ids. GUESSES from the function names.
enum {
    CMD_END = 0x01,
    CMD_USER = 0x03,
    CMD_COLOR_SURFACE = 0x04,
    CMD_DEPTH_STENCIL_SURFACE = 0x05,
    CMD_APPLY_SURFACE = 0x06,
    CMD_RESET_SURFACE = 0x07,
    CMD_CLEAR = 0x08,
    CMD_CLEAR_RW_TEXTURE_UINT = 0x09,
    CMD_CLEAR_RW_TEXTURE_FLOAT = 0x0a,
    CMD_CLEAR_RW_GENERIC_BUFFER_UINT = 0x0b,
    CMD_CLEAR_RW_GENERIC_BUFFER_FLOAT = 0x0c,
    CMD_COPY_STRUCTURE_COUNT = 0x0d,
    CMD_VIEWPORT = 0x0e,
    CMD_COLOR_WRITE = 0x0f,
    CMD_DEPTH_TEST = 0x10,
    CMD_DEPTH_WRITE = 0x11,
    CMD_DEPTH_FUNC = 0x12,
    CMD_ALPHA_TEST = 0x13,
    CMD_ALPHA_FUNC = 0x14,
    CMD_STENCIL_TEST = 0x15,
    CMD_STENCIL_FUNC = 0x16,
    CMD_STENCIL_MASK = 0x17,
    CMD_STENCIL_OP = 0x18,
    CMD_FILL_MODE = 0x19,
    CMD_CULL_FACE = 0x1a,
    CMD_DEPTH_BIAS = 0x1b,
    CMD_BLEND_STATE = 0x1c,
    CMD_SAMPLER = 0x1d,
    CMD_ALPHA_TO_COVERAGE = 0x1e,
    CMD_DRAW = 0x1f,
    CMD_DRAW_INSTANCED_INDIRECT = 0x20,
    CMD_DRAW_INDEXED = 0x21,
    CMD_DRAW_INDEXED_INSTANCED = 0x22,
    CMD_DRAW_INDEXED_INSTANCED_INDIRECT = 0x23,
    CMD_DRAW_DIRECT = 0x24,
    CMD_DRAW_INDEXED_DIRECT = 0x25,
    CMD_DISPATCH = 0x26,
    CMD_DISPATCH_INDIRECT = 0x27,
    CMD_VERTEX_BUFFER = 0x28,
    CMD_INDEX_BUFFER = 0x29,
    CMD_INPUT_LAYOUT = 0x2a,
    CMD_VERTEX_SHADER = 0x2b,
    CMD_PIXEL_SHADER = 0x2c,
    CMD_COMPUTE_SHADER = 0x2d,
    CMD_VS_CONSTANT_FLOAT = 0x2e,
    CMD_VS_CONSTANT_FLOAT1 = 0x2f,  // a single register
    CMD_VS_CONSTANT_FLOAT_POINTER = 0x30,
    CMD_VS_CONSTANT_BOOL = 0x31,
    CMD_PS_CONSTANT_FLOAT = 0x32,
    CMD_PS_CONSTANT_FLOAT1 = 0x33,
    CMD_PS_CONSTANT_FLOAT_POINTER = 0x34,
    CMD_PS_CONSTANT_BOOL = 0x35,
    CMD_CONSTANT_BUFFER = 0x36,
    CMD_CONSTANT_BUFFER_RAW_DATA = 0x37,
    CMD_TEXTURE = 0x38,
    CMD_RW_TEXTURE = 0x39,
    CMD_GENERIC_BUFFER = 0x3a,
    CMD_RW_GENERIC_BUFFER = 0x3b,
    CMD_CLIP_PLANE_MODE = 0x3c,
    CMD_CLIP_PLANE = 0x3d,
    CMD_RAW_COLOR_SURFACE = 0x41,
    CMD_RAW_DEPTH_STENCIL_SURFACE = 0x42,
    CMD_RAW_SAMPLER = 0x43,
    CMD_RAW_VERTEX_BUFFER = 0x44,
    CMD_RAW_INDEX_BUFFER = 0x45,
    CMD_RAW_VERTEX_DECLARATION = 0x46,
    CMD_RAW_VERTEX_SHADER = 0x47,
    CMD_RAW_PIXEL_SHADER = 0x48,
    CMD_RAW_CONSTANT_BUFFER = 0x49,
    CMD_RAW_TEXTURE = 0x4a,
    CMD_RAW_RW_TEXTURE = 0x4b,
    CMD_RAW_GENERIC_BUFFER = 0x4c,
    CMD_RAW_RW_GENERIC_BUFFER = 0x4d,
};

// GUESS: shader stage values used here.
static const ShaderStage STAGE_VERTEX = static_cast<ShaderStage>(0);
static const ShaderStage STAGE_PIXEL = static_cast<ShaderStage>(4);
static const ShaderStage STAGE_COMPUTE = static_cast<ShaderStage>(5);

DeviceBase::DeviceBase() : m_priority(nullptr), m_command_list(nullptr) {}

DeviceBase::~DeviceBase() { Release(); }

ErrorCode DeviceBase::Create() {
    ErrorCode result = static_cast<ErrorCode>(0);
    m_priority = XG_NEW Priority();
    if (!m_priority) result = static_cast<ErrorCode>(-6);
    return result;
}

void DeviceBase::Release() {
    if (m_priority) {
        delete m_priority;
        m_priority = nullptr;
    }
}

void DeviceBase::AttachCmdUnit(const CmdUnit* unit) { m_command_list = const_cast<CmdUnit*>(unit); }
void DeviceBase::DetachCmdUnit() { m_command_list = 0; }

ErrorCode DeviceBase::Begin(unsigned int priority) {
    if (!m_command_list) return static_cast<ErrorCode>(-3);
    m_priority->value = 0;
    m_priority->value = priority;
    m_command_list->SetPriority(m_priority->value);
    return static_cast<ErrorCode>(0);
}

ErrorCode DeviceBase::End() {
    CmdUnit* unit = m_command_list;
    if (!unit) return static_cast<ErrorCode>(-3);
    unit->Allocate(1, 8)[0] = CMD_END << 16;
    return static_cast<ErrorCode>(0);
}

void DeviceBase::SetPriority(unsigned int priority) { m_priority->value = priority; }
void DeviceBase::SetPriorityScene(unsigned int scene) { m_priority->scene = scene; }
void DeviceBase::SetPriorityBuffer(unsigned int buffer) { m_priority->buffer = buffer; }
void DeviceBase::SetPriorityPass(unsigned int pass) { m_priority->pass = pass; }
void DeviceBase::SetPriorityUser(unsigned int user) { m_priority->user = user; }

void DeviceBase::ApplyPriority() {
    m_command_list->Allocate(1, 8)[0] = CMD_END << 16;
    m_command_list->SetPriority(m_priority->value);
}

void* DeviceBase::AllocCommandBuffer(unsigned int size, unsigned int align) {
    CmdUnit* unit = m_command_list;
    if (!unit) return 0;
    return unit->AllocateBuffer(size, align);
}

void* DeviceBase::SetUserCommand(unsigned int id, unsigned int size) {
    unsigned __int64 qwords = ((static_cast<unsigned __int64>(size) + 7) >> 3) + 2;
    unsigned long long* cmd = m_command_list->Allocate(qwords, 8);
    cmd[0] = qwords | (CMD_USER << 16);
    cmd[1] = id;
    return qwords > 2 ? cmd + 2 : 0;
}

// Surfaces and clears -------------------------------------------------------

void DeviceBase::SetColorSurface(unsigned int index, Surface* surface) {
    if (surface) surface->AddRef();
    unsigned long long* cmd = m_command_list->Allocate(3, 8);
    cmd[0] = (CMD_COLOR_SURFACE << 16) | 3;
    cmd[1] = index;
    cmd[2] = reinterpret_cast<unsigned long long>(surface);
}

void DeviceBase::SetDepthStencilSurface(Surface* surface) {
    if (surface) surface->AddRef();
    unsigned long long* cmd = m_command_list->Allocate(2, 8);
    cmd[0] = (CMD_DEPTH_STENCIL_SURFACE << 16) | 2;
    cmd[1] = reinterpret_cast<unsigned long long>(surface);
}

void DeviceBase::ResetSurface(unsigned int flags) {
    unsigned long long* cmd = m_command_list->Allocate(2, 8);
    cmd[0] = (CMD_RESET_SURFACE << 16) | 2;
    cmd[1] = flags;
}

void DeviceBase::ApplySurface() { newCommand(m_command_list, CMD_APPLY_SURFACE, 1); }

void DeviceBase::ClearRWTextureUint(Texture2D* texture, const unsigned int values[4]) {
    if (!texture) return;
    texture->AddRef();
    unsigned long long* cmd = m_command_list->Allocate(6, 8);
    cmd[0] = (CMD_CLEAR_RW_TEXTURE_UINT << 16) | 6;
    cmd[1] = reinterpret_cast<unsigned long long>(texture);
    *reinterpret_cast<Value4*>(&cmd[2]) = *reinterpret_cast<const Value4*>(values);
}

void DeviceBase::Clear(unsigned int flags, const Vector4& color, float depth, unsigned int stencil) {
    unsigned long long* cmd = m_command_list->Allocate(0x11, 8);
    cmd[0] = (CMD_CLEAR << 16) | 0x11;
    cmd[1] = flags;
    cmd[2] = floatArg(color.x);
    cmd[3] = floatArg(color.y);
    cmd[4] = floatArg(color.z);
    cmd[5] = floatArg(color.w);
    cmd[6] = floatArg(depth);
    cmd[7] = stencil;
}

void DeviceBase::Clear(unsigned int flags, Color color, float depth, unsigned int stencil) {
    Vector4Bits value;
    value.v = colorToVector(color);
    Clear(flags, value.f, depth, stencil);
}

void DeviceBase::ClearRWTextureFloat(Texture2D* texture, const float values[4]) {
    if (!texture) return;
    texture->AddRef();
    unsigned long long* cmd = m_command_list->Allocate(6, 8);
    cmd[0] = (CMD_CLEAR_RW_TEXTURE_FLOAT << 16) | 6;
    cmd[1] = reinterpret_cast<unsigned long long>(texture);
    *reinterpret_cast<Value4*>(&cmd[2]) = *reinterpret_cast<const Value4*>(values);
}

void DeviceBase::ClearRWGenericBufferUint(GenericBuffer* buffer, GenericBufferType type, const unsigned int values[4]) {
    if (!buffer) return;
    buffer->AddRef();
    unsigned long long* cmd = m_command_list->Allocate(7, 8);
    cmd[0] = (CMD_CLEAR_RW_GENERIC_BUFFER_UINT << 16) | 7;
    cmd[1] = reinterpret_cast<unsigned long long>(buffer);
    cmd[2] = typeArg(type);
    *reinterpret_cast<Value4*>(&cmd[3]) = *reinterpret_cast<const Value4*>(values);
}

void DeviceBase::ClearRWGenericBufferFloat(GenericBuffer* buffer, GenericBufferType type, const float values[4]) {
    if (!buffer) return;
    buffer->AddRef();
    unsigned long long* cmd = m_command_list->Allocate(7, 8);
    cmd[0] = (CMD_CLEAR_RW_GENERIC_BUFFER_FLOAT << 16) | 7;
    cmd[1] = reinterpret_cast<unsigned long long>(buffer);
    cmd[2] = typeArg(type);
    *reinterpret_cast<Value4*>(&cmd[3]) = *reinterpret_cast<const Value4*>(values);
}

void DeviceBase::CopyStructureCount(GenericBuffer* dst, unsigned int offset, GenericBuffer* src) {
    if (!dst && !src) return;
    dst->AddRef();
    src->AddRef();
    unsigned long long* cmd = m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_COPY_STRUCTURE_COUNT << 16) | 4;
    cmd[1] = reinterpret_cast<unsigned long long>(dst);
    cmd[2] = offset;
    cmd[3] = reinterpret_cast<unsigned long long>(src);
}

// Render states --------------------------------------------------------------

void DeviceBase::SetColorWrite(unsigned int index, unsigned int mask) {
    unsigned long long* cmd = m_command_list->Allocate(3, 8);
    cmd[0] = (CMD_COLOR_WRITE << 16) | 3;
    cmd[1] = mask;
    cmd[2] = index;
}

#define STATE_INT(NAME, ID)                                                   \
    void DeviceBase::NAME(int value) {                                        \
        unsigned long long* cmd = m_command_list->Allocate(2, 8);          \
        cmd[0] = (ID << 16) | 2; \
        cmd[1] = value;                                                       \
    }
#define STATE_UINT(NAME, ID)                                                  \
    void DeviceBase::NAME(unsigned int value) {                               \
        unsigned long long* cmd = m_command_list->Allocate(2, 8);          \
        cmd[0] = (ID << 16) | 2; \
        cmd[1] = value;                                                       \
    }

STATE_INT(SetDepthTest, CMD_DEPTH_TEST)
STATE_INT(SetDepthWrite, CMD_DEPTH_WRITE)
STATE_UINT(SetDepthFunc, CMD_DEPTH_FUNC)
STATE_INT(SetAlphaTest, CMD_ALPHA_TEST)
STATE_INT(SetStencilTest, CMD_STENCIL_TEST)
STATE_UINT(SetStencilMask, CMD_STENCIL_MASK)
STATE_UINT(SetFillMode, CMD_FILL_MODE)
STATE_UINT(SetCullFace, CMD_CULL_FACE)
STATE_INT(SetAlphaToCoverage, CMD_ALPHA_TO_COVERAGE)
STATE_UINT(SetClipPlaneMode, CMD_CLIP_PLANE_MODE)

void DeviceBase::SetClipPlane(unsigned int index, const Vector4* plane) {
    unsigned long long* cmd = m_command_list->Allocate(6, 8);
    cmd[0] = (CMD_CLIP_PLANE << 16) | 6;
    cmd[1] = index;
    cmd[2] = floatArg(plane->x);
    cmd[3] = floatArg(plane->y);
    cmd[4] = floatArg(plane->z);
    cmd[5] = floatArg(plane->w);
}

void DeviceBase::SetViewport(unsigned int x, unsigned int y, unsigned int width, unsigned int height, float min_z,
                             float max_z) {
    unsigned long long* cmd = m_command_list->Allocate(5, 8);
    cmd[0] = (CMD_VIEWPORT << 16) | 5;
    cmd[1] = (x << 16) | static_cast<unsigned long long>(y);
    cmd[2] = (width << 16) | static_cast<unsigned long long>(height);
    cmd[3] = floatArg(min_z);
    cmd[4] = floatArg(max_z);
}

void DeviceBase::SetAlphaFunc(unsigned int func, unsigned int ref) {
    unsigned long long* cmd = m_command_list->Allocate(3, 8);
    cmd[0] = (CMD_ALPHA_FUNC << 16) | 3;
    cmd[1] = func;
    cmd[2] = ref;
}

void DeviceBase::SetStencilFunc(unsigned int func, unsigned int ref, unsigned int mask) {
    unsigned long long* cmd = m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_STENCIL_FUNC << 16) | 4;
    cmd[1] = func;
    cmd[2] = ref;
    cmd[3] = mask;
}

void DeviceBase::SetStencilOp(unsigned int fail, unsigned int zfail, unsigned int pass) {
    unsigned long long* cmd = m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_STENCIL_OP << 16) | 4;
    cmd[1] = fail;
    cmd[2] = zfail;
    cmd[3] = pass;
}

void DeviceBase::SetDepthBias(float bias, float slope_bias) {
    unsigned long long* cmd = m_command_list->Allocate(3, 8);
    cmd[0] = (CMD_DEPTH_BIAS << 16) | 3;
    cmd[1] = floatArg(bias);
    cmd[2] = floatArg(slope_bias);
}

void DeviceBase::SetBlendState(unsigned int index, Blend blend) {
    unsigned long long* cmd = m_command_list->Allocate(3, 8);
    cmd[0] = (CMD_BLEND_STATE << 16) | 3;
    cmd[1] = index;
    cmd[2] = blend.value;
}

void DeviceBase::SetSampler(ShaderStage stage, unsigned int slot, Sampler* sampler) {
    if (slot >= 16) return;
    if (sampler) sampler->AddRef();
    unsigned long long* cmd = m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_SAMPLER << 16) | 4;
    cmd[1] = stageArg(stage);
    cmd[2] = slot;
    cmd[3] = reinterpret_cast<unsigned long long>(sampler);
}

// Draws ------------------------------------------------------------------------

void DeviceBase::Draw(PrimitiveType type, unsigned int start, unsigned int unused, unsigned int count) {
    unsigned long long* cmd = m_command_list->Allocate(5, 8);
    cmd[0] = (CMD_DRAW << 16) | 5;
    cmd[1] = type;
    cmd[2] = start;
    cmd[3] = 0;
    cmd[4] = count;
}

void DeviceBase::DrawInstancedIndirect(PrimitiveType type, GenericBuffer* args, unsigned int offset) {
    args->AddRef();
    unsigned long long* cmd = m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_DRAW_INSTANCED_INDIRECT << 16) | 4;
    cmd[1] = type;
    cmd[2] = reinterpret_cast<unsigned long long>(args);
    cmd[3] = offset;
}

void DeviceBase::DrawIndexed(PrimitiveType type, unsigned int a, unsigned int unused, int base_vertex, unsigned int d, unsigned int e) {
    unsigned long long* cmd = m_command_list->Allocate(7, 8);
    cmd[0] = (CMD_DRAW_INDEXED << 16) | 7;
    cmd[1] = type;
    cmd[2] = a;
    cmd[3] = 0;
    cmd[4] = base_vertex;
    cmd[5] = d;
    cmd[6] = e;
}

void DeviceBase::DrawIndexedInstanced(PrimitiveType type, unsigned int a, unsigned int instances, int base_vertex, unsigned int d, unsigned int e) {
    if (!instances) return;
    unsigned long long* cmd = m_command_list->Allocate(7, 8);
    cmd[0] = (CMD_DRAW_INDEXED_INSTANCED << 16) | 7;
    cmd[1] = type;
    cmd[2] = a;
    cmd[3] = instances;
    cmd[4] = base_vertex;
    cmd[5] = d;
    cmd[6] = e;
}

void DeviceBase::DrawIndexedInstancedIndirect(PrimitiveType type, GenericBuffer* args, unsigned int offset) {
    args->AddRef();
    unsigned long long* cmd = m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_DRAW_INDEXED_INSTANCED_INDIRECT << 16) | 4;
    cmd[1] = type;
    cmd[2] = reinterpret_cast<unsigned long long>(args);
    cmd[3] = offset;
}

void DeviceBase::DrawDirect(PrimitiveType type, unsigned int count, unsigned int unused, const void* data, unsigned int stride) {
    unsigned long long* cmd = m_command_list->Allocate(6, 8);
    cmd[0] = (CMD_DRAW_DIRECT << 16) | 6;
    cmd[1] = type;
    cmd[2] = count;
    cmd[3] = 0;
    cmd[4] = stride;
    cmd[5] = reinterpret_cast<unsigned long long>(data);
}

void DeviceBase::DrawIndexedDirect(PrimitiveType type, unsigned int count, unsigned int unused, const void* vertices,
                                   unsigned int a, unsigned int b, const void* indices) {
    unsigned long long* cmd = m_command_list->Allocate(8, 8);
    cmd[0] = (CMD_DRAW_INDEXED_DIRECT << 16) | 8;
    cmd[1] = type;
    cmd[2] = count;
    cmd[3] = 0;
    cmd[4] = a;
    cmd[5] = b;
    cmd[6] = reinterpret_cast<unsigned long long>(indices);
    cmd[7] = reinterpret_cast<unsigned long long>(vertices);
}

void DeviceBase::Dispatch(unsigned int x, unsigned int y, unsigned int z) {
    unsigned long long* cmd = m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_DISPATCH << 16) | 4;
    cmd[1] = x;
    cmd[2] = y;
    cmd[3] = z;
}

void DeviceBase::DispatchIndirect(GenericBuffer* args, unsigned int offset) {
    args->AddRef();
    unsigned long long* cmd = m_command_list->Allocate(3, 8);
    cmd[0] = (CMD_DISPATCH_INDIRECT << 16) | 3;
    cmd[1] = reinterpret_cast<unsigned long long>(args);
    cmd[2] = offset;
}

// Buffers and shaders ------------------------------------------------------------

void DeviceBase::SetVertexBuffer(unsigned int slot, VertexBuffer* buffer, unsigned int stride, unsigned int offset) {
    if (!buffer || slot >= 16) return;
    buffer->AddRef();
    unsigned long long* cmd = m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_VERTEX_BUFFER << 16) | 4;
    cmd[1] = (stride << 16) | static_cast<unsigned long long>(offset);
    cmd[2] = slot;
    cmd[3] = reinterpret_cast<unsigned long long>(buffer);
}

void DeviceBase::SetVertexBuffer(VertexBuffer* buffer, unsigned int stride, unsigned int offset) {
    SetVertexBuffer(0, buffer, stride, offset);
}

#define SET_RESOURCE(NAME, TYPE, ID)                                          \
    void DeviceBase::NAME(TYPE* resource) {                                   \
        if (!resource) return;                                                \
        resource->AddRef();                                                   \
        unsigned long long* cmd = m_command_list->Allocate(2, 8);          \
        cmd[0] = (ID << 16) | 2; \
        cmd[1] = reinterpret_cast<unsigned long long>(resource);              \
    }

SET_RESOURCE(SetIndexBuffer, IndexBuffer, CMD_INDEX_BUFFER)
SET_RESOURCE(SetInputLayout, InputLayout, CMD_INPUT_LAYOUT)
SET_RESOURCE(SetVertexShader, VertexShader, CMD_VERTEX_SHADER)
SET_RESOURCE(SetPixelShader, PixelShader, CMD_PIXEL_SHADER)
SET_RESOURCE(SetComputeShader, ComputeShader, CMD_COMPUTE_SHADER)

void DeviceBase::SetVertexShaderConstantFloat(unsigned int reg, const float* data, unsigned int count) {
    unsigned __int64 size = static_cast<unsigned __int64>(count) * 16;
    unsigned __int64 qwords = ((size + 7) >> 3) + 4;
    unsigned long long* cmd = m_command_list->Allocate(qwords, 16);
    if (count == 1) {
        cmd[0] = (CMD_VS_CONSTANT_FLOAT1 << 16) | qwords;
        cmd[1] = reg;
    } else {
        cmd[0] = (CMD_VS_CONSTANT_FLOAT << 16) | qwords;
        cmd[1] = (reg << 16) | static_cast<unsigned long long>(count);
    }
    memcpy(&cmd[4], data, size);
}

void DeviceBase::SetVertexShaderConstantBool(unsigned int reg, const int* data, unsigned int count) {
    unsigned __int64 size = static_cast<unsigned __int64>(count) * 4;
    unsigned __int64 qwords = ((size + 7) >> 3) + 3;
    unsigned long long* cmd = m_command_list->Allocate(qwords, 16);
    cmd[0] = (CMD_VS_CONSTANT_BOOL << 16) | qwords;
    cmd[1] = (reg << 16) | static_cast<unsigned long long>(count);
    memcpy(&cmd[3], data, size);
}

void DeviceBase::SetPixelShaderConstantFloat(unsigned int reg, const float* data, unsigned int count) {
    unsigned __int64 size = static_cast<unsigned __int64>(count) * 16;
    unsigned __int64 qwords = ((size + 7) >> 3) + 4;
    unsigned long long* cmd = m_command_list->Allocate(qwords, 16);
    if (count == 1) {
        cmd[0] = (CMD_PS_CONSTANT_FLOAT1 << 16) | qwords;
        cmd[1] = reg;
    } else {
        cmd[0] = (CMD_PS_CONSTANT_FLOAT << 16) | qwords;
        cmd[1] = (reg << 16) | static_cast<unsigned long long>(count);
    }
    memcpy(&cmd[4], data, size);
}

void DeviceBase::SetPixelShaderConstantBool(unsigned int reg, const int* data, unsigned int count) {
    unsigned __int64 size = static_cast<unsigned __int64>(count) * 4;
    unsigned __int64 qwords = ((size + 7) >> 3) + 3;
    unsigned long long* cmd = m_command_list->Allocate(qwords, 8);
    cmd[0] = (CMD_PS_CONSTANT_BOOL << 16) | qwords;
    cmd[1] = (reg << 16) | static_cast<unsigned long long>(count);
    memcpy(&cmd[3], data, size);
}

void DeviceBase::SetVertexShaderConstantFloatPointer(unsigned int reg, const float* data, unsigned int count) {
    unsigned long long* cmd = m_command_list->Allocate(3, 8);
    cmd[0] = (CMD_VS_CONSTANT_FLOAT_POINTER << 16) | 3;
    cmd[1] = (reg << 16) | static_cast<unsigned long long>(count);
    cmd[2] = reinterpret_cast<unsigned long long>(data);
}

void DeviceBase::SetPixelShaderConstantFloatPointer(unsigned int reg, const float* data, unsigned int count) {
    unsigned long long* cmd = m_command_list->Allocate(3, 8);
    cmd[0] = (CMD_PS_CONSTANT_FLOAT_POINTER << 16) | 3;
    cmd[1] = (reg << 16) | static_cast<unsigned long long>(count);
    cmd[2] = reinterpret_cast<unsigned long long>(data);
}

void DeviceBase::SetConstantBuffer(ShaderStage stage, unsigned int slot, ConstantBuffer* buffer) {
    if (stage != STAGE_COMPUTE || slot >= 14) return;
    if (buffer) buffer->AddRef();
    unsigned long long* cmd = m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_CONSTANT_BUFFER << 16) | 4;
    cmd[1] = stageArg(stage);
    cmd[2] = slot;
    cmd[3] = reinterpret_cast<unsigned long long>(buffer);
}

void DeviceBase::SetConstantBufferRawData(ShaderStage stage, unsigned int slot, const void* data, unsigned int size) {
    if (stage != STAGE_COMPUTE || slot >= 14 || !data || size <= 0) return;
    unsigned long long* cmd = m_command_list->Allocate(5, 8);
    cmd[0] = (CMD_CONSTANT_BUFFER_RAW_DATA << 16) | 5;
    cmd[1] = stageArg(stage);
    cmd[2] = slot;
    cmd[3] = reinterpret_cast<unsigned long long>(data);
    cmd[4] = size;
}

void DeviceBase::SetTexture(ShaderStage stage, unsigned int slot, Texture2D* texture) {
    if (texture) texture->AddRef();
    unsigned long long* cmd = m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_TEXTURE << 16) | 4;
    cmd[1] = stageArg(stage);
    cmd[2] = slot;
    cmd[3] = reinterpret_cast<unsigned long long>(texture);
}

void DeviceBase::SetRWTexture(ShaderStage stage, unsigned int slot, Texture2D* texture) {
    if (texture) texture->AddRef();
    unsigned long long* cmd = m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_RW_TEXTURE << 16) | 4;
    cmd[1] = stageArg(stage);
    cmd[2] = slot;
    cmd[3] = reinterpret_cast<unsigned long long>(texture);
}

void DeviceBase::SetTexture(unsigned int slot, Texture2D* texture) { SetTexture(STAGE_PIXEL, slot, texture); }
void DeviceBase::SetVertexTexture(unsigned int slot, Texture2D* texture) { SetTexture(STAGE_VERTEX, slot, texture); }

void DeviceBase::SetGenericBuffer(ShaderStage stage, unsigned int slot, GenericBufferType type, GenericBuffer* buffer) {
    if (buffer) buffer->AddRef();
    unsigned long long* cmd = m_command_list->Allocate(5, 8);
    cmd[0] = (CMD_GENERIC_BUFFER << 16) | 5;
    cmd[1] = stageArg(stage);
    cmd[2] = slot;
    cmd[3] = typeArg(type);
    cmd[4] = reinterpret_cast<unsigned long long>(buffer);
}

void DeviceBase::SetRWGenericBuffer(ShaderStage stage, unsigned int slot, GenericBufferType type,
                                    GenericBuffer* buffer, unsigned int initial_count) {
    if (buffer) buffer->AddRef();
    unsigned long long* cmd = m_command_list->Allocate(6, 8);
    cmd[0] = (CMD_RW_GENERIC_BUFFER << 16) | 6;
    cmd[1] = stageArg(stage);
    cmd[2] = slot;
    cmd[3] = typeArg(type);
    cmd[4] = reinterpret_cast<unsigned long long>(buffer);
    cmd[5] = initial_count;
}

// Raw (platform) objects -----------------------------------------------------------

void DeviceBase::SetRawColorSurface(unsigned int index, const void* surface) {
    unsigned long long* cmd = m_command_list->Allocate(3, 8);
    cmd[0] = (CMD_RAW_COLOR_SURFACE << 16) | 3;
    cmd[1] = index;
    cmd[2] = reinterpret_cast<unsigned long long>(surface);
}

void DeviceBase::SetRawDepthStencilSurface(const void* surface) {
    unsigned long long* cmd = m_command_list->Allocate(2, 8);
    cmd[0] = (CMD_RAW_DEPTH_STENCIL_SURFACE << 16) | 2;
    cmd[1] = reinterpret_cast<unsigned long long>(surface);
}

void DeviceBase::SetRawSampler(ShaderStage stage, unsigned int slot, const void* sampler) {
    if (slot >= 16 || !sampler) return;
    unsigned long long* cmd = m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_RAW_SAMPLER << 16) | 4;
    cmd[1] = stageArg(stage);
    cmd[2] = slot;
    cmd[3] = reinterpret_cast<unsigned long long>(sampler);
}

void DeviceBase::SetRawVertexBuffer(unsigned int slot, const void* buffer, unsigned int stride, unsigned int offset) {
    if (!buffer || slot >= 16) return;
    unsigned long long* cmd = m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_RAW_VERTEX_BUFFER << 16) | 4;
    cmd[1] = (stride << 16) | static_cast<unsigned long long>(offset);
    cmd[2] = slot;
    cmd[3] = reinterpret_cast<unsigned long long>(buffer);
}

void DeviceBase::SetRawVertexBuffer(const void* buffer, unsigned int stride, unsigned int offset) {
    SetRawVertexBuffer(0, buffer, stride, offset);
}

void DeviceBase::SetRawIndexBuffer(const void* buffer, unsigned int format) {
    unsigned long long* cmd = m_command_list->Allocate(3, 8);
    cmd[0] = (CMD_RAW_INDEX_BUFFER << 16) | 3;
    cmd[1] = reinterpret_cast<unsigned long long>(buffer);
    cmd[2] = format;
}

void DeviceBase::SetRawVertexDeclaration(const void* decl) {
    unsigned long long* cmd = m_command_list->Allocate(2, 8);
    cmd[0] = (CMD_RAW_VERTEX_DECLARATION << 16) | 2;
    cmd[1] = reinterpret_cast<unsigned long long>(decl);
}

void DeviceBase::SetRawVertexShader(const void* shader, const void* layout) {
    unsigned long long* cmd = m_command_list->Allocate(3, 8);
    cmd[0] = (CMD_RAW_VERTEX_SHADER << 16) | 3;
    cmd[1] = reinterpret_cast<unsigned long long>(shader);
    cmd[2] = reinterpret_cast<unsigned long long>(layout);
}

void DeviceBase::SetRawPixelShader(const void* shader, const void* unk) {
    unsigned long long* cmd = m_command_list->Allocate(3, 8);
    cmd[0] = (CMD_RAW_PIXEL_SHADER << 16) | 3;
    cmd[1] = reinterpret_cast<unsigned long long>(shader);
    cmd[2] = reinterpret_cast<unsigned long long>(unk);
}

void DeviceBase::SetRawConstantBuffer(ShaderStage stage, unsigned int slot, const void* buffer) {
    if (stage != STAGE_COMPUTE || slot >= 14 || !buffer) return;
    unsigned long long* cmd = m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_RAW_CONSTANT_BUFFER << 16) | 4;
    cmd[1] = stageArg(stage);
    cmd[2] = slot;
    cmd[3] = reinterpret_cast<unsigned long long>(buffer);
}

void DeviceBase::SetRawTexture(ShaderStage stage, unsigned int slot, const void* texture) {
    unsigned long long* cmd = m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_RAW_TEXTURE << 16) | 4;
    cmd[1] = stageArg(stage);
    cmd[2] = slot;
    cmd[3] = reinterpret_cast<unsigned long long>(texture);
}

void DeviceBase::SetRawRWTexture(ShaderStage stage, unsigned int slot, const void* texture) {
    unsigned long long* cmd = m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_RAW_RW_TEXTURE << 16) | 4;
    cmd[1] = stageArg(stage);
    cmd[2] = slot;
    cmd[3] = reinterpret_cast<unsigned long long>(texture);
}

void DeviceBase::SetRawTexture(unsigned int slot, const void* texture) { SetRawTexture(STAGE_PIXEL, slot, texture); }
void DeviceBase::SetRawVertexTexture(unsigned int slot, const void* texture) { SetRawTexture(STAGE_VERTEX, slot, texture); }

void DeviceBase::SetRawGenericBuffer(ShaderStage stage, unsigned int slot, GenericBufferType type, const void* buffer) {
    unsigned long long* cmd = m_command_list->Allocate(5, 8);
    cmd[0] = (CMD_RAW_GENERIC_BUFFER << 16) | 5;
    cmd[1] = stageArg(stage);
    cmd[2] = slot;
    cmd[3] = typeArg(type);
    cmd[4] = reinterpret_cast<unsigned long long>(buffer);
}

void DeviceBase::SetRawRWGenericBuffer(ShaderStage stage, unsigned int slot, GenericBufferType type, const void* buffer,
                                       unsigned int initial_count) {
    unsigned long long* cmd = m_command_list->Allocate(6, 8);
    cmd[0] = (CMD_RAW_RW_GENERIC_BUFFER << 16) | 6;
    cmd[1] = stageArg(stage);
    cmd[2] = slot;
    cmd[3] = typeArg(type);
    cmd[4] = reinterpret_cast<unsigned long long>(buffer);
    cmd[5] = initial_count;
}

}  // namespace GE
}  // namespace XG
