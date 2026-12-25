#include "Eva/IEmSpriteSystem.h"
#include <string.h>
#include "Eva/EmMaterial.h"
#include "Eva/EmSampler.h"
#include "Eva/EmSpriteAction.h"
#include "Eva/EmSpriteBatch.h"
#include "Eva/EmSpriteNode.h"
#include "Eva/EmSpriteWork.h"
#include "Eva/EmVertexDeclaration.h"
#include "XG/Heap.h"

namespace XG {
namespace Eva {

namespace {

enum {
    CMD_DEPTH_TEST = 0x10,
    CMD_DEPTH_WRITE = 0x11,
    CMD_SET_ZTEST_FUNC = 0x12,
    CMD_SET_CULL_MODE = 0x1a,
    CMD_BLEND_STATE = 0x1c,
    CMD_INPUT_LAYOUT = 0x2a,
    CMD_PS_CONSTANT_FLOAT = 0x33,
};

const GE::ShaderStage STAGE_PIXEL = static_cast<GE::ShaderStage>(4);
const unsigned int ALPHA_REF_REGISTER = 15;

// Vertex declarations and the technique slot of the draw passes.
enum { VERTEX_DECL_DEBUG = 1, VERTEX_DECL_SPRITE = 6 };
enum { TECHNIQUE_SPRITE, TECHNIQUE_FILL_COLOR, TECHNIQUE_LINE, TECHNIQUE_MAX };

const char* const kTechniqueNames[TECHNIQUE_MAX] = {"Sprite", "SpriteFillColor", "SpriteLine"};

const EmSpriteSystemDesc kDefaultDesc = {0x400, 0x400, 0x100, 0x100, 0x20, 0x100};
const EmSpriteZBuffer kDefaultZBuffer = {0, 0, 4};
const EmSpriteLayoutRect kDefaultLayoutRect = {0.0f, 0.0f, 1280.0f, 720.0f};
const EmSpriteScreen kDefaultScreen = {1280.0f, 720.0f, 0.0f, 0.0f};

// Bodies of EmGeDeviceContext and EmVsDeclContainer functions as LTCG inlined
// them.
__forceinline void pushCommand(GE::DeviceBase& device, unsigned int id, unsigned long long value) {
    unsigned long long* cmd = device.m_command_list->Allocate(2, 8);
    cmd[0] = (id << 16) | 2;
    cmd[1] = value;
}
__forceinline void setZBufferState(EmGeDeviceContext& gdc, int enable, int write) {
    pushCommand(gdc.m_device, CMD_DEPTH_TEST, enable);
    pushCommand(gdc.m_device, CMD_DEPTH_WRITE, write);
    gdc.m_zbuffer_enable = enable;
    gdc.m_zwrite_enable = write;
}
__forceinline void setZTestFunc(EmGeDeviceContext& gdc, unsigned int func) {
    pushCommand(gdc.m_device, CMD_SET_ZTEST_FUNC, func);
    gdc.m_ztest_func = func;
}
__forceinline void setCullMode(EmGeDeviceContext& gdc, unsigned int mode) {
    pushCommand(gdc.m_device, CMD_SET_CULL_MODE, mode);
    gdc.m_cull_mode = mode;
}
__forceinline void setBlendState(EmGeDeviceContext& gdc, unsigned int index, GE::Blend blend) {
    GE::DeviceBase& device = gdc.m_device;
    unsigned long long* cmd = device.m_command_list->Allocate(3, 8);
    cmd[0] = (CMD_BLEND_STATE << 16) | 3;
    cmd[1] = index;
    cmd[2] = blend.value;
    gdc.m_blend[index] = blend;
}
__forceinline void disableAlphaTest(EmGeDeviceContext& gdc) {
    GE::DeviceBase& device = gdc.m_device;
    GE::Vector4 value;
    value.x = 0.0f;
    value.y = 0.0f;
    value.z = 0.0f;
    value.w = 0.0f;
    unsigned long long* cmd = device.m_command_list->Allocate(6, 16);
    cmd[0] = (CMD_PS_CONSTANT_FLOAT << 16) | 6;
    cmd[1] = ALPHA_REF_REGISTER;
    memcpy(&cmd[4], &value, sizeof(value));
    gdc.m_alpha_test_enable = 0;
}
__forceinline void applyVertexDeclaration(EmDrawContext* context, int index) {
    const EmVsDeclContainer* container = EmVsDeclContainer::GetInstance();
    const EmVertexDeclaration* declaration = container->m_decls[index];
    GE::InputLayout* layout = declaration->m_layout;
    if (layout) {
        layout->AddRef();
        pushCommand(context->m_ge_device_context.m_device, CMD_INPUT_LAYOUT,
                    reinterpret_cast<unsigned long long>(layout));
    }
}
__forceinline GE::Blend blendValue(unsigned int value) {
    GE::Blend blend;
    blend.value = value;
    return blend;
}
const unsigned int kBlendOff = 0x1220122;

// One field of the sampler table index: each setting value and its bits.
struct SamplerKeyEntry {
    unsigned int value;
    unsigned int bits;
};
const SamplerKeyEntry kFilterKeys[] = {{1, 0}, {2, 1}};
const SamplerKeyEntry kAddressKeys[] = {{1, 0}, {3, 1}};
const SamplerKeyEntry kMipKeys[] = {{0, 0}};
const unsigned int kSamplerFilters[] = {0, 1, 2, 2};

template <unsigned int N>
__forceinline void encodeKey(unsigned int* index, const SamplerKeyEntry (&keys)[N], unsigned int value, int shift) {
    unsigned int i;
    for (i = 0; i < N; ++i) {
        if (value == keys[i].value) {
            *index |= (keys[i].bits & 1) << shift;
            break;
        }
    }
    if (i >= N) *index |= 0x80000000;
}
template <unsigned int N>
__forceinline void decodeKey(unsigned int* value, const SamplerKeyEntry (&keys)[N], unsigned int index, int shift) {
    unsigned int bits = (index >> shift) & 1;
    unsigned int i;
    for (i = 0; i < N; ++i) {
        if (bits == keys[i].bits) {
            *value = keys[i].value;
            break;
        }
    }
    if (i >= N) *value = 0xffffffff;
}

}  // namespace

IEmSpriteSystem::IEmSpriteSystem(const IEmSpriteSystem&) {}

IEmSpriteSystem::~IEmSpriteSystem() {}

IEmSpriteSystem* IEmSpriteSystem::Instantiate(const char* name, int line, const char* file) {
    return GetSpriteWork();
}

void EmSpriteSamplerHandle::Find(const EmSpriteSamplerKey& key) {
    unsigned int address_u = key.address_u;
    index = 0;
    encodeKey(&index, kAddressKeys, address_u, 0);
    encodeKey(&index, kAddressKeys, key.address_v, 1);
    encodeKey(&index, kFilterKeys, key.filter_min, 2);
    encodeKey(&index, kFilterKeys, key.filter_mag, 3);
    encodeKey(&index, kMipKeys, key.filter_mip, 4);
}

void EmSpriteSamplerKey::Set(const EmSpriteSamplerHandle& handle) {
    const EmSpriteSamplerKey default_key = {1, 1, 2, 2, 0};
    unsigned int index = handle.index;
    *this = default_key;
    decodeKey(&address_u, kAddressKeys, index, 0);
    decodeKey(&address_v, kAddressKeys, index, 1);
    decodeKey(&filter_min, kFilterKeys, index, 2);
    decodeKey(&filter_mag, kFilterKeys, index, 3);
    decodeKey(&filter_mip, kMipKeys, index, 4);
}

// EmSamplerMemoryPool::CreateAddSampler, inlined here by LTCG.
static __forceinline unsigned int createSampler(EmHandlePool<EmSampler>& pool, const GE::SamplerCreationDesc& desc) {
    unsigned int handle = pool.Add();
    EmSampler* sampler = pool.Find(handle);
    if (sampler->Create(desc)) {
        sampler->Release();
        pool.Remove(handle);
        return 0xffffffff;
    }
    return handle;
}

void EmSpriteSamplerTable::Initialize() {
    EmSamplerMemoryPool* pool = EmSamplerMemoryPool::m_pInstance;
    if (!pool) return;
    if (m_ids) {
        delete[] m_ids;
        m_ids = nullptr;
    }
    m_count = 17;
    m_ids = XG_NEW_ALIGNED(16) unsigned int[m_count];
    EmSpriteSamplerKey key = {1, 1, 2, 2, 0};
    for (int i = 0; i < 16; ++i) {
        EmSpriteSamplerHandle handle;
        handle.index = i;
        key.Set(handle);
        GE::SamplerCreationDesc desc;
        desc.address_u = key.address_u;
        desc.address_v = key.address_v;
        desc.filter_min = kSamplerFilters[key.filter_min];
        desc.filter_mag = kSamplerFilters[key.filter_mag];
        desc.filter_mip = kSamplerFilters[key.filter_mip];
        m_ids[i] = createSampler(pool->m_pool, desc);
    }
    GE::SamplerCreationDesc desc;
    desc.address_u = 1;
    desc.address_v = 1;
    desc.filter_min = 0;
    desc.filter_mag = 0;
    desc.filter_mip = 0;
    m_ids[16] = createSampler(pool->m_pool, desc);
}

void EmSpriteSamplerTable::Finalize() {
    EmSamplerMemoryPool* pool = EmSamplerMemoryPool::m_pInstance;
    if (!pool) return;
    const unsigned int count = m_count;
    for (unsigned int i = 0; i < count; ++i) {
        unsigned int& id = m_ids[i];
        if (id != 0xffffffff) {
            pool->Remove(id);
            id = 0xffffffff;
        }
    }
    if (m_ids) {
        delete[] m_ids;
        m_ids = nullptr;
    }
    m_count = 0;
}

void EmSpriteDrawQueue::Initialize(unsigned int capacity) {
    Finalize();
    m_actions = XG_NEW_ALIGNED(16) EmSpriteAction*[capacity];
    m_work = XG_NEW_ALIGNED(16) EmSpriteAction*[capacity];
    m_capacity = capacity;
    m_count = 0;
}

EmSpriteWork* GetSpriteWork() {
    static EmSpriteWork s_work;
    return &s_work;
}

EmSpriteWork::EmSpriteWork() : m_sampler_enable(0), m_transform3d_enable(0), m_initialized(0) {
    m_step_scale = EmSpriteControl::Fix::FromRaw(0);
    m_screen.width = m_screen.height = m_screen.x = m_screen.y = 0.0f;
    m_layout_rect.x = m_layout_rect.y = m_layout_rect.width = m_layout_rect.height = 0.0f;
    m_zbuffer.enable = m_zbuffer.write = m_zbuffer.func = 0;
    for (int i = 0; i < 3; ++i) m_origins[i].x = m_origins[i].y = 0.0f;
}

EmSpriteWork::~EmSpriteWork() {}

void EmSpriteWork::Uninstantiate() {}

int EmSpriteWork::Initialize(const EmSpriteSystemDesc* desc) {
    m_initialized = 1;
    if (!desc) desc = &kDefaultDesc;
    m_action_pool.Initialize(desc->action_count);
    m_node_pool.Initialize(desc->node_count);
    m_entry_pool.Initialize(desc->batch_entry_count);
    m_accum_stack.Initialize(desc->accum_count);
    m_functions.Initialize(desc->function_count);
    m_draw_queue.Initialize(desc->draw_queue_count);
    m_samplers.Initialize();
    m_sampler_enable = 1;
    m_accum_stack.PushInline(EmSpriteAccum());
    for (unsigned int i = 0; i < m_functions.m_size; ++i) m_functions.m_data[i] = nullptr;

    m_base_matrix = EmMathConst::mIdentity;
    SetScreen(&kDefaultScreen);
    SetLayoutRect(&kDefaultLayoutRect);
    SetStepScale(1.0f);
    SetZBufferState(nullptr);
    for (int i = 0; i < TECHNIQUE_MAX; ++i) SetDefaultTechnique(-1, i);

    m_transform3d_enable = 0;
    m_transform3d.m_center_x = 640.0f;
    m_transform3d.m_center_y = 360.0f;
    m_transform3d.SetRotateAxis(0.0f, 1.0f, 0.0f);
    m_transform3d.m_rotate = 0.0f;
    m_transform3d.m_eye_x = 640.0f;
    m_transform3d.m_eye_y = 360.0f;
    m_transform3d.m_fovy = 1.57079637f;
    return 0;
}

void EmSpriteWork::Finalize() {
    m_initialized = 0;
    m_action_pool.Finalize();
    m_node_pool.Finalize();
    m_entry_pool.Finalize();
    m_accum_stack.Finalize();
    m_functions.Finalize();
    m_draw_queue.Finalize();
    if (m_sampler_enable) m_samplers.Finalize();
    m_sampler_enable = 0;
}

int EmSpriteWork::IsInitialized() const { return m_initialized; }
const EmMatrix& EmSpriteWork::GetMatrix() const { return m_base_matrix; }
void EmSpriteWork::GetScreen(EmSpriteScreen* screen) const { *screen = m_screen; }
void EmSpriteWork::GetLayoutRect(EmSpriteLayoutRect* rect) const { *rect = m_layout_rect; }
float EmSpriteWork::GetStepScale() const { return m_step_scale.ToFloat(); }

int EmSpriteWork::GetDefaultTechnique(int slot) {
    int technique = m_techniques[slot];
    if (technique < 0) return EmTechniqueContainer::GetInstance()->GetIndex(kTechniqueNames[slot]);
    return technique;
}

void EmSpriteWork::GetZBufferState(EmSpriteZBuffer* state) const { *state = m_zbuffer; }

void EmSpriteWork::GetInfo(EmSpriteSystemInfo* info) const {
    info->capacity.action_count = m_action_pool.m_capacity;
    info->used_actions = m_action_pool.m_count;
    info->capacity.node_count = m_node_pool.m_capacity;
    info->used_nodes = m_node_pool.m_count;
    info->capacity.batch_entry_count = m_entry_pool.m_capacity;
    info->used_entries = m_entry_pool.m_count;
    info->capacity.draw_queue_count = m_draw_queue.m_capacity;
    info->capacity.accum_count = m_accum_stack.m_capacity;
    info->capacity.function_count = m_functions.m_size;
}

IEmSpriteFunction* EmSpriteWork::FindFunction(int id) {
    if (static_cast<unsigned int>(id) >= m_functions.m_size) return nullptr;
    return m_functions.m_data[static_cast<unsigned int>(id)];
}
const IEmSpriteFunction* EmSpriteWork::FindFunctionConst(int id) const {
    if (static_cast<unsigned int>(id) >= m_functions.m_size) return nullptr;
    return m_functions.m_data[static_cast<unsigned int>(id)];
}

int EmSpriteWork::IsTransform3DEnable() { return m_transform3d_enable; }
EmSpriteTransform3D* EmSpriteWork::GetTransform3D() { return &m_transform3d; }

void EmSpriteWork::SetMatrix(const EmMatrix& matrix) {
    m_base_matrix = matrix;
    EmMatrix work = matrix;
    m_matrix = work *= m_projection;
}

void EmSpriteWork::SetScreen(const EmSpriteScreen* screen) {
    m_screen = screen ? *screen : kDefaultScreen;
    updateProjection();
    updateOrigins();
}

void EmSpriteWork::SetLayoutRect(const EmSpriteLayoutRect* rect) {
    m_layout_rect = rect ? *rect : kDefaultLayoutRect;
    updateOrigins();
}

void EmSpriteWork::SetStepScale(float scale) { m_step_scale.value = EmSpriteControl::Fix::FromFloat(scale).value; }

void EmSpriteWork::SetDefaultTechniqueByName(const char* name, int slot) {
    int technique = EmTechniqueContainer::GetInstance()->GetIndex(name);
    SetDefaultTechnique(technique, slot);
}
void EmSpriteWork::SetDefaultTechnique(int technique, int slot) { m_techniques[slot] = technique; }

void EmSpriteWork::SetZBufferState(const EmSpriteZBuffer* state) { m_zbuffer = state ? *state : kDefaultZBuffer; }

void EmSpriteWork::SetFunction(int id, IEmSpriteFunction* function) {
    m_functions.m_data[static_cast<unsigned int>(id)] = function;
}

void EmSpriteWork::SetTransform3DEnable(int enable) { m_transform3d_enable = enable; }

// EmSpriteTransform3D::operator=, inlined here by LTCG.
static __forceinline void copyTransform(EmSpriteTransform3D* dst, const EmSpriteTransform3D& src) {
    dst->m_translate_x = src.m_translate_x;
    dst->m_translate_y = src.m_translate_y;
    dst->m_center_x = src.m_center_x;
    dst->m_center_y = src.m_center_y;
    dst->m_axis = src.m_axis;
    dst->m_axis_normalize = src.m_axis_normalize;
    dst->m_rotate = src.m_rotate;
    dst->m_eye_x = src.m_eye_x;
    dst->m_eye_y = src.m_eye_y;
    dst->m_fovy = src.m_fovy;
    dst->m_matrix = src.m_matrix;
}
void EmSpriteWork::SetTransform3D(const EmSpriteTransform3D& transform) {
    copyTransform(&m_transform3d, transform);
    m_transform3d.Calc();
}

IEmSpriteAction* EmSpriteWork::GetPooledAction(unsigned int index) {
    if (index >= m_action_pool.m_capacity) return nullptr;
    const unsigned __int64 slot = index;
    return m_action_pool.m_used[slot] ? &m_action_pool.m_data[slot] : nullptr;
}

void EmSpriteWork::Begin(EmDrawContext* context) {
    EmGeDeviceContext& gdc = context->m_ge_device_context;
    gdc.SetZBufferState(m_zbuffer.enable, m_zbuffer.write);
    setZTestFunc(gdc, m_zbuffer.func);
    setCullMode(gdc, 0);
    applyVertexDeclaration(context, VERTEX_DECL_SPRITE);
    gdc.m_device.SetVertexShaderConstantFloat(0, &m_matrix.m[0][0], 4);
}

void EmSpriteWork::End(EmDrawContext* context) {
    EmGeDeviceContext& gdc = context->m_ge_device_context;
    setZBufferState(gdc, 1, 1);
    setZTestFunc(gdc, 4);
    setCullMode(gdc, 2);
    setBlendState(gdc, 0, blendValue(kBlendOff));
    if (m_sampler_enable && EmSamplerMemoryPool::m_pInstance) {
        EmSamplerMemoryPool::m_pInstance->SetSampler(context, STAGE_PIXEL, 0, m_samplers.m_ids[m_samplers.m_count - 1]);
    }
    disableAlphaTest(gdc);
    gdc.SetAlphaTestFunc(static_cast<EmCmpType>(8), 0);
}

// The debug shapes draw in front of everything: they get their own priority.
void EmSpriteWork::DebugBegin(EmDrawContext* context) {
    EmGeDeviceContext& gdc = context->m_ge_device_context;
    if (gdc.m_command_priority_depth < 31) {
        gdc.m_command_priority[gdc.m_command_priority_depth].value =
            ((((gdc.m_priority[0] << 6) | (gdc.m_priority[1] & 0x3f)) << 4 | (gdc.m_priority[2] & 0xf)) << 20) |
            (gdc.m_priority[3] & 0xfffff);
        ++gdc.m_command_priority_depth;
    }
    gdc.m_priority[0] = 3;
    gdc.m_priority[1] = gdc.m_system_sub_scene[14];
    gdc.m_priority[2] = 14;
    gdc.m_priority[3] = 0;
    gdc.ApplyPriority();
    setZBufferState(gdc, 0, 0);
    disableAlphaTest(gdc);
    setCullMode(gdc, 0);
    setBlendState(gdc, 0, blendValue(kBlendOff));
    applyVertexDeclaration(context, VERTEX_DECL_DEBUG);
    gdc.m_device.SetVertexShaderConstantFloat(0, &m_matrix.m[0][0], 4);
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    techniques->m_techniques[GetDefaultTechnique(TECHNIQUE_LINE)]->ApplyTechnique(context);
}

void EmSpriteWork::DebugEnd(EmDrawContext* context) {
    EmGeDeviceContext& gdc = context->m_ge_device_context;
    setZBufferState(gdc, 1, 1);
    disableAlphaTest(gdc);
    setCullMode(gdc, 2);
    setBlendState(gdc, 0, blendValue(kBlendOff));
    unsigned int value;
    if (gdc.m_command_priority_depth == 0) {
        value = gdc.m_command_priority[0].value;
    } else {
        --gdc.m_command_priority_depth;
        value = gdc.m_command_priority[gdc.m_command_priority_depth].value;
    }
    gdc.m_device.m_priority->value = value;
    gdc.m_priority[0] = value >> 30;
    gdc.m_priority[1] = (value >> 24) & 0x3f;
    gdc.m_priority[2] = (value >> 20) & 0xf;
    gdc.m_priority[3] = value & 0xfffff;
    gdc.ApplyPriority();
}

// Pixels with y down to clip space, transposed for the vertex shader.
__declspec(noinline) void EmSpriteWork::updateProjection() {
    float scale_x = 2.0f * (1.0f / m_screen.width);
    float scale_y = 2.0f * (1.0f / m_screen.height);
    m_projection = EmMathConst::mIdentity;
    m_projection.m[0][0] = scale_x;
    m_projection.m[1][1] = -scale_y;
    m_projection.m[0][3] = m_screen.x * scale_x - 1.0f;
    m_projection.m[1][3] = 1.0f - m_screen.y * scale_y;
    EmMatrix work = m_base_matrix;
    m_matrix = work *= m_projection;
}

__forceinline void EmSpriteWork::updateOrigins() {
    const float right = m_screen.width - m_layout_rect.width;
    const float bottom = m_screen.height - m_layout_rect.height;
    const float left = -m_layout_rect.x;
    const float top = -m_layout_rect.y;
    m_origins[1].x = right;
    m_origins[1].y = bottom;
    m_origins[0].x = left;
    m_origins[0].y = top;
    m_origins[2].x = (right + left) * 0.5f;
    m_origins[2].y = (bottom + top) * 0.5f;
}

// Called by the node and the action to push their accumulated state.
template void EmFixedStack<EmSpriteAccum>::Push(const EmSpriteAccum&);

}  // namespace Eva
}  // namespace XG
