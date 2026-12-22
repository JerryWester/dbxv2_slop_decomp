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

inline unsigned long long stageArg(GE::ShaderStage stage) {
    GE::CommandArg arg;
    arg.stage = stage;
    return arg.u64;
}

inline unsigned long long typeArg(GE::GenericBufferType type) {
    GE::CommandArg arg;
    arg.buffer_type = type;
    return arg.u64;
}

inline void setGenericBuffer(GE::DeviceBase* device, GE::ShaderStage stage, unsigned int slot,
                             GE::GenericBufferType type, GE::GenericBuffer* buffer) {
    if (buffer) buffer->AddRef();
    unsigned long long* cmd = device->m_command_list->Allocate(5, 8);
    cmd[0] = (CMD_GENERIC_BUFFER << 16) | 5;
    cmd[1] = stageArg(stage);
    cmd[2] = slot;
    cmd[3] = typeArg(type);
    cmd[4] = reinterpret_cast<unsigned long long>(buffer);
}

inline void setRWGenericBuffer(GE::DeviceBase* device, GE::ShaderStage stage, unsigned int slot,
                               GE::GenericBufferType type, GE::GenericBuffer* buffer, unsigned int initial_count) {
    if (buffer) buffer->AddRef();
    unsigned long long* cmd = device->m_command_list->Allocate(6, 8);
    cmd[0] = (CMD_RW_GENERIC_BUFFER << 16) | 6;
    cmd[1] = stageArg(stage);
    cmd[2] = slot;
    cmd[3] = typeArg(type);
    cmd[4] = reinterpret_cast<unsigned long long>(buffer);
    cmd[5] = initial_count;
}

inline void nullGenericBuffer(GE::DeviceBase* device, unsigned int slot) {
    setGenericBuffer(device, STAGE_COMPUTE, slot, static_cast<GE::GenericBufferType>(0), nullptr);
}

inline void nullRWGenericBuffer(GE::DeviceBase* device, unsigned int slot) {
    setRWGenericBuffer(device, STAGE_COMPUTE, slot, static_cast<GE::GenericBufferType>(0), nullptr, 0xffffffff);
}

inline void setTexture(GE::DeviceBase* device, unsigned int id, GE::ShaderStage stage, unsigned int slot,
                       GE::Texture2D* texture) {
    if (texture) texture->AddRef();
    unsigned long long* cmd = device->m_command_list->Allocate(4, 8);
    cmd[0] = (id << 16) | 4;
    cmd[1] = stageArg(stage);
    cmd[2] = slot;
    cmd[3] = reinterpret_cast<unsigned long long>(texture);
}

inline void setSampler(GE::DeviceBase* device, GE::ShaderStage stage, unsigned int slot, GE::Sampler* sampler) {
    if (slot >= 16) return;
    if (sampler) sampler->AddRef();
    unsigned long long* cmd = device->m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_SAMPLER << 16) | 4;
    cmd[1] = stageArg(stage);
    cmd[2] = slot;
    cmd[3] = reinterpret_cast<unsigned long long>(sampler);
}

inline void setConstantBuffer(GE::DeviceBase* device, GE::ShaderStage stage, unsigned int slot,
                              GE::ConstantBuffer* buffer) {
    if (slot >= 14) return;
    if (buffer) buffer->AddRef();
    unsigned long long* cmd = device->m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_CONSTANT_BUFFER << 16) | 4;
    cmd[1] = stageArg(stage);
    cmd[2] = slot;
    cmd[3] = reinterpret_cast<unsigned long long>(buffer);
}

inline void nullTexture(GE::DeviceBase* device, unsigned int id, unsigned int slot) {
    setTexture(device, id, STAGE_COMPUTE, slot, nullptr);
}

inline void nullSampler(GE::DeviceBase* device, unsigned int slot) {
    setSampler(device, STAGE_COMPUTE, slot, nullptr);
}

inline void nullConstantBuffer(GE::DeviceBase* device, unsigned int slot) {
    setConstantBuffer(device, STAGE_COMPUTE, slot, nullptr);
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

inline void setConstantBufferRawData(GE::DeviceBase* device, GE::ShaderStage stage, unsigned int slot,
                                     const void* data, unsigned int size) {
    if (slot >= 14 || !data || !size) return;
    unsigned long long* cmd = newCommand(device, CMD_CONSTANT_BUFFER_RAW_DATA, 5);
    cmd[1] = stageArg(stage);
    cmd[2] = slot;
    cmd[3] = reinterpret_cast<unsigned long long>(data);
    cmd[4] = size;
}

inline void* allocateBuffer(GE::DeviceBase* device, unsigned int size) {
    if (!device->m_command_list) return nullptr;
    return device->m_command_list->AllocateBuffer(size, 8);
}

inline void dispatchIndirect(GE::DeviceBase* device, GE::GenericBuffer* args, unsigned int offset) {
    args->AddRef();
    unsigned long long* cmd = newCommand(device, CMD_DISPATCH_INDIRECT, 3);
    cmd[1] = reinterpret_cast<unsigned long long>(args);
    cmd[2] = offset;
}

}  // namespace

// The deferred bindings of EmComputeDispatcher that are not plain member calls.
struct EmComputeNullGenericBuffer {
    unsigned int m_slot;  // 0x00

    void operator()(EmDrawContext* context) const { nullGenericBuffer(&deviceOf(context), m_slot); }
};

struct EmComputeNullRWGenericBuffer {
    unsigned int m_slot;  // 0x00

    void operator()(EmDrawContext* context) const { nullRWGenericBuffer(&deviceOf(context), m_slot); }
};

struct EmComputeNullTexture {
    unsigned int m_slot;  // 0x00

    void operator()(EmDrawContext* context) const { nullTexture(&deviceOf(context), CMD_TEXTURE, m_slot); }
};

struct EmComputeNullRWTexture {
    unsigned int m_slot;  // 0x00

    void operator()(EmDrawContext* context) const { nullTexture(&deviceOf(context), CMD_RW_TEXTURE, m_slot); }
};

struct EmComputeNullSampler {
    unsigned int m_slot;  // 0x00

    void operator()(EmDrawContext* context) const { nullSampler(&deviceOf(context), m_slot); }
};

struct EmComputeNullConstantBuffer {
    unsigned int m_slot;  // 0x00

    void operator()(EmDrawContext* context) const { nullConstantBuffer(&deviceOf(context), m_slot); }
};

// The buffer is looked up when the dispatch runs.
struct EmComputeRWGenericBuffer {
    EmComputePooledResource<EmGenericBufferMemoryPool> m_buffer;  // 0x00
    unsigned int m_slot;                                          // 0x04
    GE::GenericBufferType m_type;                                 // 0x08
    unsigned int m_initial_count;                                 // 0x0c

    void operator()(EmDrawContext* context) const {
        deviceOf(context).SetRWGenericBuffer(STAGE_COMPUTE, m_slot, m_type, m_buffer.Get<EmGenericBuffer>()->m_buffer,
                                             m_initial_count);
    }
};

// The data is copied into the command list when the dispatch runs.
struct EmComputeConstantBufferCopy {
    unsigned int m_size;  // 0x00
    const void* m_data;   // 0x08
    unsigned int m_slot;  // 0x10

    void operator()(EmDrawContext* context) const {
        GE::DeviceBase* device = &deviceOf(context);
        void* copy = allocateBuffer(device, m_size);
        memcpy(copy, m_data, m_size);
        setConstantBufferRawData(device, STAGE_COMPUTE, m_slot, copy, m_size);
    }
};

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
    for (int i = 0; i < 16; i++) nullSampler(device, i);
    for (int i = 0; i < 14; i++) nullConstantBuffer(device, i);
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
    EmGenericBuffer* resource = buffer.Get<EmGenericBuffer>();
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
    m_resources.push_back(EmComputeNullGenericBuffer{slot});
    return *this;
}

EmComputeDispatcher& EmComputeDispatcher::AddRWGenericBuffer(unsigned int slot, GE::GenericBufferType type,
                                                             EmComputePooledResource<EmGenericBufferMemoryPool> buffer,
                                                             unsigned int initial_count) {
    m_resources.push_back(EmComputeRWGenericBuffer{buffer, slot, type, initial_count});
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
    m_resources.push_back(EmComputeNullRWGenericBuffer{slot});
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
    m_resources.push_back(EmComputeNullTexture{slot});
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
    m_resources.push_back(EmComputeNullRWTexture{slot});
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
    m_resources.push_back(EmComputeNullSampler{slot});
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
    m_resources.push_back(EmComputeNullConstantBuffer{slot});
    return *this;
}

EmComputeDispatcher& EmComputeDispatcher::AddConstantBufferByCopy(unsigned int slot, const void* data,
                                                                  unsigned int size) {
    m_resources.push_back(EmComputeConstantBufferCopy{size, data, slot});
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
    EmGenericBuffer* resource = args.Get<EmGenericBuffer>();
    GE::GenericBuffer* buffer = nullptr;
    if (resource) buffer = resource->m_buffer;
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
    EmGenericBuffer* resource = args.Get<EmGenericBuffer>();
    m_entries->emplace_back(std::move(dispatcher), resource, offset);
    return *this;
}

// Runs one queued entry of a batch.
struct EmComputeBatchDispatch {
    EmDrawContext*& m_context;  // 0x00
    GE::DeviceBase*& m_device;  // 0x08

    void operator()(EmComputeBatchEntry& entry) const {
        entry.m_dispatcher.bindResources(m_context);
        if (entry.m_indirect) {
            if (entry.m_args) {
                GE::GenericBuffer* args = entry.m_args->m_buffer;
                dispatchIndirect(m_device, args, entry.m_offset);
            }
        } else {
            dispatch(m_device, entry.m_x, entry.m_y, entry.m_z);
        }
    }
};

void EmComputeBatchDispatcher::DispatchAll(EmDrawContext* context) {
    GE::DeviceBase* device = &deviceOf(context);
    std::for_each(m_entries->begin(), m_entries->end(), EmComputeBatchDispatch{context, device});
    unbindComputeResources(device);
}

}  // namespace Eva
}  // namespace XG
