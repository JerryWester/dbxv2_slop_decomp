#include <algorithm>
#include <string.h>
#include "Eva/EmCompute.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmCanvas.h"
#include "Eva/EmTexture.h"
#include "Eva/EmSampler.h"
#include "Eva/EmVertexBuffer.h"
#include "Eva/EmConstantBuffer.h"
#include "Eva/EmGenericBuffer.h"
#include "GE/Device.h"

namespace XG {
namespace Eva {

namespace {

// LTCG inlined the DeviceBase setters into this unit; these mirror them
// (see GE/Device.cpp for the command layouts).
enum {
    CMD_SAMPLER = 0x1d,
    CMD_DISPATCH = 0x26,
    CMD_DISPATCH_INDIRECT = 0x27,
    CMD_COMPUTE_SHADER = 0x2d,
    CMD_CONSTANT_BUFFER = 0x36,
    CMD_CONSTANT_BUFFER_RAW_DATA = 0x37,
    CMD_TEXTURE = 0x38,
    CMD_RW_TEXTURE = 0x39,
    CMD_GENERIC_BUFFER = 0x3a,
    CMD_RW_GENERIC_BUFFER = 0x3b,
};

const GE::ShaderStage STAGE_COMPUTE = static_cast<GE::ShaderStage>(5);

inline GE::DeviceBase& deviceOf(EmDrawContext* context) { return context->m_ge_device_context.m_device; }

// EmCanvasPortfolio::GetCanvas, inlined by LTCG (the portfolio itself is unused).
inline const EmCanvas* findCanvas(unsigned int handle) {
    EmCanvasPortfolio::GetInstance();
    return static_cast<const EmCanvasMemoryPool*>(EmCanvasMemoryPool::m_pInstance)->GetData(handle);
}

inline unsigned long long* newCommand(GE::DeviceBase* device, unsigned int id, unsigned int qwords) {
    unsigned long long* cmd = device->m_command_list->Allocate(qwords, 8);
    cmd[0] = (id << 16) | qwords;
    return cmd;
}

inline unsigned long long computeStage() {
    GE::CommandArg arg;
    arg.stage = STAGE_COMPUTE;
    return arg.u64;
}

inline unsigned long long noBufferType() {
    GE::CommandArg arg;
    arg.buffer_type = static_cast<GE::GenericBufferType>(0);
    return arg.u64;
}

inline void nullGenericBuffer(GE::DeviceBase* device, unsigned int slot) {
    unsigned long long* cmd = newCommand(device, CMD_GENERIC_BUFFER, 5);
    cmd[1] = computeStage();
    cmd[2] = slot;
    cmd[3] = noBufferType();
    cmd[4] = 0;
}

inline void nullRWGenericBuffer(GE::DeviceBase* device, unsigned int slot) {
    unsigned long long* cmd = newCommand(device, CMD_RW_GENERIC_BUFFER, 6);
    cmd[1] = computeStage();
    cmd[2] = slot;
    cmd[3] = noBufferType();
    cmd[4] = 0;
    cmd[5] = 0xffffffff;
}

inline void nullTexture(GE::DeviceBase* device, unsigned int id, unsigned int slot) {
    unsigned long long* cmd = newCommand(device, id, 4);
    cmd[1] = computeStage();
    cmd[2] = slot;
    cmd[3] = 0;
}

inline void nullSampler(GE::DeviceBase* device, unsigned int slot) {
    if (slot >= 16) return;
    nullTexture(device, CMD_SAMPLER, slot);
}

inline void nullConstantBuffer(GE::DeviceBase* device, unsigned int slot) {
    if (slot >= 14) return;
    nullTexture(device, CMD_CONSTANT_BUFFER, slot);
}

inline void setComputeShader(GE::DeviceBase* device, GE::ComputeShader* shader) {
    if (!shader) return;
    shader->AddRef();
    unsigned long long* cmd = newCommand(device, CMD_COMPUTE_SHADER, 2);
    cmd[1] = reinterpret_cast<unsigned long long>(shader);
}

inline void dispatch(GE::DeviceBase* device, unsigned int x, unsigned int y, unsigned int z) {
    unsigned long long* cmd = newCommand(device, CMD_DISPATCH, 4);
    cmd[1] = x;
    cmd[2] = y;
    cmd[3] = z;
}

inline void dispatchIndirect(GE::DeviceBase* device, GE::GenericBuffer* args, unsigned int offset) {
    args->AddRef();
    unsigned long long* cmd = newCommand(device, CMD_DISPATCH_INDIRECT, 3);
    cmd[1] = reinterpret_cast<unsigned long long>(args);
    cmd[2] = offset;
}

}  // namespace

// Unbinds every compute slot after a dispatch (sub_180013c00).
__declspec(noinline) void unbindComputeResources(GE::DeviceBase* device) {
    for (int i = 0; i < 128; i++) {
        nullGenericBuffer(device, i);
        nullTexture(device, CMD_TEXTURE, i);
    }
    for (int i = 0; i < 8; i++) {
        nullRWGenericBuffer(device, i);
        nullTexture(device, CMD_RW_TEXTURE, i);
    }
    for (unsigned int i = 0; i < 16; i++) nullSampler(device, i);
    for (unsigned int i = 0; i < 14; i++) nullConstantBuffer(device, i);
}

// EmComputeDispatcher ---------------------------------------------------------

EmComputeDispatcher::EmComputeDispatcher(int shader)
    : m_shader(EmCsContainer::GetInstance()->m_shaders[static_cast<unsigned int>(shader)]) {}

EmComputeDispatcher::EmComputeDispatcher(EmComputeDispatcher&& other)
    : m_shader(other.m_shader), m_resources(std::move(other.m_resources)) {
    other.m_shader = nullptr;
}

EmComputeDispatcher::~EmComputeDispatcher() {}

EmComputeDispatcher& EmComputeDispatcher::AddGenericBuffer(unsigned int slot, GE::GenericBufferType type,
                                                           EmComputePooledResource<EmGenericBufferMemoryPool> buffer) {
    EmGenericBuffer* resource =
        buffer.m_handle ? EmGenericBufferMemoryPool::m_pInstance->m_pool.Find(buffer.m_handle) : nullptr;
    m_resources.push_back(std::bind(&EmGenericBuffer::SetGenericBuffer, resource, std::placeholders::_1,
                                    STAGE_COMPUTE, slot, type));
    return *this;
}

EmComputeDispatcher& EmComputeDispatcher::AddGenericBuffer(unsigned int slot,
                                                           EmComputePooledResource<EmVertexBufferMemoryPool> buffer) {
    EmVertexBuffer* resource =
        buffer.m_handle ? EmVertexBufferMemoryPool::m_pInstance->m_pool.Find(buffer.m_handle) : nullptr;
    m_resources.push_back(
        std::bind(&EmVertexBuffer::SetGenericBuffer, resource, std::placeholders::_1, STAGE_COMPUTE, slot));
    return *this;
}

EmComputeDispatcher& EmComputeDispatcher::NullGenericBuffer(unsigned int slot) {
    m_resources.push_back([slot](EmDrawContext* context) {
        nullGenericBuffer(&deviceOf(context), slot);
    });
    return *this;
}

EmComputeDispatcher& EmComputeDispatcher::AddRWGenericBuffer(unsigned int slot, GE::GenericBufferType type,
                                                             EmComputePooledResource<EmGenericBufferMemoryPool> buffer,
                                                             unsigned int initial_count) {
    // The buffer is looked up when the dispatch runs.
    unsigned int handle = buffer.m_handle;
    m_resources.push_back([handle, slot, type, initial_count](EmDrawContext* context) {
        EmGenericBuffer* resource =
            handle ? EmGenericBufferMemoryPool::m_pInstance->m_pool.Find(handle) : nullptr;
        deviceOf(context).SetRWGenericBuffer(STAGE_COMPUTE, slot, type, resource->m_buffer, initial_count);
    });
    return *this;
}

EmComputeDispatcher& EmComputeDispatcher::AddRWGenericBuffer(unsigned int slot,
                                                             EmComputePooledResource<EmVertexBufferMemoryPool> buffer) {
    EmVertexBuffer* resource =
        buffer.m_handle ? EmVertexBufferMemoryPool::m_pInstance->m_pool.Find(buffer.m_handle) : nullptr;
    m_resources.push_back(
        std::bind(&EmVertexBuffer::SetRWGenericBuffer, resource, std::placeholders::_1, STAGE_COMPUTE, slot));
    return *this;
}

EmComputeDispatcher& EmComputeDispatcher::NullRWGenericBuffer(unsigned int slot) {
    m_resources.push_back([slot](EmDrawContext* context) {
        nullRWGenericBuffer(&deviceOf(context), slot);
    });
    return *this;
}

typedef void (EmTexture::*EmTextureSetter)(EmDrawContext*, GE::ShaderStage, unsigned int) const;
typedef void (EmCanvas::*EmCanvasSetter)(EmDrawContext*, GE::ShaderStage, unsigned int) const;

EmComputeDispatcher& EmComputeDispatcher::AddTexture(unsigned int slot, EmTexture* texture) {
    m_resources.push_back(std::bind(static_cast<EmTextureSetter>(&EmTexture::SetTexture), texture,
                                    std::placeholders::_1, STAGE_COMPUTE, slot));
    return *this;
}

EmComputeDispatcher& EmComputeDispatcher::AddTexture(unsigned int slot,
                                                     EmComputePooledResource<EmCanvasPortfolio> canvas) {
    unsigned int handle = canvas.m_handle;
    const EmCanvas* resource = handle ? findCanvas(handle) : nullptr;
    m_resources.push_back(std::bind(static_cast<EmCanvasSetter>(&EmCanvas::SetTexture), resource,
                                    std::placeholders::_1, STAGE_COMPUTE, slot));
    return *this;
}

EmComputeDispatcher& EmComputeDispatcher::NullTexture(unsigned int slot) {
    m_resources.push_back(
        [slot](EmDrawContext* context) { nullTexture(&deviceOf(context), CMD_TEXTURE, slot); });
    return *this;
}

EmComputeDispatcher& EmComputeDispatcher::AddRWTexture(unsigned int slot, EmTexture* texture) {
    m_resources.push_back(
        std::bind(&EmTexture::SetRWTexture, texture, std::placeholders::_1, STAGE_COMPUTE, slot));
    return *this;
}

EmComputeDispatcher& EmComputeDispatcher::AddRWTexture(unsigned int slot,
                                                       EmComputePooledResource<EmCanvasPortfolio> canvas) {
    unsigned int handle = canvas.m_handle;
    const EmCanvas* resource = handle ? findCanvas(handle) : nullptr;
    m_resources.push_back(
        std::bind(&EmCanvas::SetRWTexture, resource, std::placeholders::_1, STAGE_COMPUTE, slot));
    return *this;
}

EmComputeDispatcher& EmComputeDispatcher::NullRWTexture(unsigned int slot) {
    m_resources.push_back(
        [slot](EmDrawContext* context) { nullTexture(&deviceOf(context), CMD_RW_TEXTURE, slot); });
    return *this;
}

EmComputeDispatcher& EmComputeDispatcher::AddSampler(unsigned int slot,
                                                     EmComputePooledResource<EmSamplerMemoryPool> sampler) {
    EmSampler* resource =
        sampler.m_handle ? EmSamplerMemoryPool::m_pInstance->m_pool.Find(sampler.m_handle) : nullptr;
    m_resources.push_back(
        std::bind(&EmSampler::SetSampler, resource, std::placeholders::_1, STAGE_COMPUTE, slot));
    return *this;
}

EmComputeDispatcher& EmComputeDispatcher::NullSampler(unsigned int slot) {
    m_resources.push_back(
        [slot](EmDrawContext* context) { nullSampler(&deviceOf(context), slot); });
    return *this;
}

EmComputeDispatcher& EmComputeDispatcher::AddConstantBuffer(unsigned int slot,
                                                            EmComputePooledResource<EmConstantBufferMemoryPool> buffer) {
    EmConstantBuffer* resource =
        buffer.m_handle ? EmConstantBufferMemoryPool::m_pInstance->m_pool.Find(buffer.m_handle) : nullptr;
    m_resources.push_back(
        std::bind(&EmConstantBuffer::SetConstantBuffer, resource, std::placeholders::_1, STAGE_COMPUTE, slot));
    return *this;
}

EmComputeDispatcher& EmComputeDispatcher::NullConstantBuffer(unsigned int slot) {
    m_resources.push_back(
        [slot](EmDrawContext* context) { nullConstantBuffer(&deviceOf(context), slot); });
    return *this;
}

// The data is copied into the command list when the dispatch runs.
EmComputeDispatcher& EmComputeDispatcher::AddConstantBufferByCopy(unsigned int slot, const void* data,
                                                                  unsigned int size) {
    m_resources.push_back([size, data, slot](EmDrawContext* context) {
        GE::DeviceBase* device = &deviceOf(context);
        GE::CmdUnit* unit = device->m_command_list;
        void* copy = unit ? unit->AllocateBuffer(size, 8) : nullptr;
        memcpy(copy, data, size);
        if (slot >= 14 || !copy || !size) return;
        unsigned long long* cmd = newCommand(device, CMD_CONSTANT_BUFFER_RAW_DATA, 5);
        cmd[1] = computeStage();
        cmd[2] = slot;
        cmd[3] = reinterpret_cast<unsigned long long>(copy);
        cmd[4] = size;
    });
    return *this;
}

EmComputeDispatcher& EmComputeDispatcher::AddResource(Resource&& resource) {
    m_resources.push_back(std::move(resource));
    return *this;
}

void EmComputeDispatcher::ClearResources() {
    m_resources.clear();
    m_resources.shrink_to_fit();
}

void EmComputeDispatcher::Dispatch(EmDrawContext* context, unsigned int x, unsigned int y, unsigned int z) {
    GE::DeviceBase* device = &deviceOf(context);
    bindResources(context);
    dispatch(device, x, y, z);
    unbindComputeResources(device);
}

void EmComputeDispatcher::DispatchIndirect(EmDrawContext* context,
                                           EmComputePooledResource<EmGenericBufferMemoryPool> args,
                                           unsigned int offset) {
    GE::DeviceBase* device = &deviceOf(context);
    GE::GenericBuffer* buffer = nullptr;
    if (args.m_handle) {
        if (EmGenericBuffer* resource = EmGenericBufferMemoryPool::m_pInstance->m_pool.Find(args.m_handle))
            buffer = resource->m_buffer;
    }
    bindResources(context);
    dispatchIndirect(device, buffer, offset);
    unbindComputeResources(device);
}

void EmComputeDispatcher::bindResources(EmDrawContext* context) {
    std::for_each(m_resources.begin(), m_resources.end(), [&context](Resource& resource) { resource(context); });
    setComputeShader(&deviceOf(context), m_shader->m_shader);
}

// EmComputeBatchDispatcher ----------------------------------------------------

EmComputeBatchDispatcher::EmComputeBatchDispatcher() {
    m_entries = XG_NEW_ALIGNED(16) std::vector<EmComputeBatchEntry>();
}

EmComputeBatchDispatcher::~EmComputeBatchDispatcher() { delete m_entries; }

EmComputeBatchDispatcher& EmComputeBatchDispatcher::AppendDispatcher(EmComputeDispatcher&& dispatcher,
                                                                     unsigned int x, unsigned int y, unsigned int z) {
    m_entries->emplace_back(std::move(dispatcher), x, y, z);
    return *this;
}

EmComputeBatchDispatcher& EmComputeBatchDispatcher::AppendIndirectDispatcher(
    EmComputeDispatcher&& dispatcher, EmComputePooledResource<EmGenericBufferMemoryPool> args, unsigned int offset) {
    EmGenericBuffer* resource =
        args.m_handle ? EmGenericBufferMemoryPool::m_pInstance->m_pool.Find(args.m_handle) : nullptr;
    m_entries->emplace_back(std::move(dispatcher), resource, offset);
    return *this;
}

void EmComputeBatchDispatcher::DispatchAll(EmDrawContext* context) {
    GE::DeviceBase* device = &deviceOf(context);
    std::for_each(m_entries->begin(), m_entries->end(), [&context, &device](EmComputeBatchEntry& entry) {
        entry.m_dispatcher.bindResources(context);
        if (entry.m_indirect) {
            if (entry.m_args) dispatchIndirect(device, entry.m_args->m_buffer, entry.m_offset);
        } else {
            dispatch(device, entry.m_x, entry.m_y, entry.m_z);
        }
    });
    unbindComputeResources(device);
}

}  // namespace Eva
}  // namespace XG
