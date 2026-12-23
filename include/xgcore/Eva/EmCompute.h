#pragma once
// Compute shader dispatch helpers exported by xgcore. render_pass sees only
// what it calls; inside xgcore the layouts are spelled out.
#include "XG/Api.h"
#include "GE/Resource.h"
#include "Eva/EmShader.h"
#ifdef XGCORE_EXPORTS
#include <functional>
#include <vector>
#include "XG/NonCopyable.h"
#endif

namespace XG {
namespace Eva {

class EmDrawContext;
class EmGenericBufferMemoryPool;
class EmVertexBufferMemoryPool;
class EmSamplerMemoryPool;
class EmConstantBufferMemoryPool;
class EmCanvasPortfolio;
class EmGenericBuffer;
class EmTexture;

// A handle into one of the resource pools, passed by value.
template <class Pool>
class EmComputePooledResource {
public:
    EmComputePooledResource(unsigned int handle) : m_handle(handle) {}

#ifdef XGCORE_EXPORTS
    // The pool entry; a zero handle is no resource.
    template <class Resource>
    Resource* Get() const {
        if (!m_handle) return nullptr;
        return Pool::m_pInstance->m_pool.Find(m_handle);
    }
#endif

    unsigned int m_handle;  // 0x00
};

// One dispatch of a compute shader with its bound resources.
class XGCORE_API EmComputeDispatcher : public NonCopyable<EmComputeDispatcher> {
    EmComputeDispatcher& operator=(const EmComputeDispatcher&) = delete;  // not exported

public:
    explicit EmComputeDispatcher(int shader);
    ~EmComputeDispatcher();

    EmComputeDispatcher& AddGenericBuffer(unsigned int slot, GE::GenericBufferType type,
                                          EmComputePooledResource<EmGenericBufferMemoryPool> buffer);
    EmComputeDispatcher& AddRWGenericBuffer(unsigned int slot, GE::GenericBufferType type,
                                            EmComputePooledResource<EmGenericBufferMemoryPool> buffer,
                                            unsigned int initial_count);
    EmComputeDispatcher& AddRWTexture(unsigned int slot, EmComputePooledResource<EmCanvasPortfolio> canvas);
    EmComputeDispatcher& AddConstantBufferByCopy(unsigned int slot, const void* data, unsigned int size);
    void Dispatch(EmDrawContext* context, unsigned int x, unsigned int y, unsigned int z);

#ifdef XGCORE_EXPORTS
    typedef std::function<void(EmDrawContext*)> Resource;

    EmComputeDispatcher(EmComputeDispatcher&& other);

    EmComputeDispatcher& AddGenericBuffer(unsigned int slot, EmComputePooledResource<EmVertexBufferMemoryPool> buffer);
    EmComputeDispatcher& NullGenericBuffer(unsigned int slot);
    EmComputeDispatcher& AddRWGenericBuffer(unsigned int slot,
                                            EmComputePooledResource<EmVertexBufferMemoryPool> buffer);
    EmComputeDispatcher& NullRWGenericBuffer(unsigned int slot);
    EmComputeDispatcher& AddTexture(unsigned int slot, EmTexture* texture);
    EmComputeDispatcher& AddTexture(unsigned int slot, EmComputePooledResource<EmCanvasPortfolio> canvas);
    EmComputeDispatcher& NullTexture(unsigned int slot);
    EmComputeDispatcher& AddRWTexture(unsigned int slot, EmTexture* texture);
    EmComputeDispatcher& NullRWTexture(unsigned int slot);
    EmComputeDispatcher& AddSampler(unsigned int slot, EmComputePooledResource<EmSamplerMemoryPool> sampler);
    EmComputeDispatcher& NullSampler(unsigned int slot);
    EmComputeDispatcher& AddConstantBuffer(unsigned int slot,
                                           EmComputePooledResource<EmConstantBufferMemoryPool> buffer);
    EmComputeDispatcher& NullConstantBuffer(unsigned int slot);
    EmComputeDispatcher& AddResource(Resource&& resource);
    void ClearResources();
    void DispatchIndirect(EmDrawContext* context, EmComputePooledResource<EmGenericBufferMemoryPool> args,
                          unsigned int offset);

private:
    friend class EmComputeBatchDispatcher;
    friend struct EmComputeBatchDispatch;
    __declspec(noinline) void bindResources(EmDrawContext* context);

    EmComputeShader* m_shader;          // 0x00 from EmCsContainer
    std::vector<Resource> m_resources;  // 0x08
#else
private:
    void* m_shader;        // 0x00 from EmCsContainer
    void* m_bindings[3];   // 0x08 a vector of 0x40-byte bindings
#endif
};

#ifdef XGCORE_EXPORTS
// One queued dispatch of EmComputeBatchDispatcher.
struct EmComputeBatchEntry {
    EmComputeBatchEntry(EmComputeDispatcher&& dispatcher, unsigned int x, unsigned int y, unsigned int z)
        : m_dispatcher(std::move(dispatcher)), m_x(x), m_y(y), m_z(z), m_indirect(0), m_args(nullptr), m_offset(0) {}
    EmComputeBatchEntry(EmComputeDispatcher&& dispatcher, EmGenericBuffer* args, unsigned int offset)
        : m_dispatcher(std::move(dispatcher)), m_x(0), m_y(0), m_z(0), m_indirect(1), m_args(args),
          m_offset(offset) {}
    EmComputeBatchEntry(EmComputeBatchEntry&& other)
        : m_dispatcher(std::move(other.m_dispatcher)),
          m_x(other.m_x),
          m_y(other.m_y),
          m_z(other.m_z),
          m_indirect(other.m_indirect),
          m_args(other.m_args),
          m_offset(other.m_offset) {
        other.m_x = 0;
        other.m_y = 0;
        other.m_z = 0;
        other.m_indirect = 0;
        other.m_args = nullptr;
        other.m_offset = 0;
    }

    EmComputeDispatcher m_dispatcher;  // 0x00
    unsigned int m_x;                  // 0x20
    unsigned int m_y;                  // 0x24
    unsigned int m_z;                  // 0x28
    int m_indirect;                    // 0x2c
    EmGenericBuffer* m_args;           // 0x30
    unsigned int m_offset;             // 0x38
};
#endif

// A list of dispatches run together.
class XGCORE_API EmComputeBatchDispatcher : public NonCopyable<EmComputeBatchDispatcher> {
    EmComputeBatchDispatcher& operator=(const EmComputeBatchDispatcher&) = delete;  // not exported

public:
    EmComputeBatchDispatcher();
    ~EmComputeBatchDispatcher();

    EmComputeBatchDispatcher& AppendDispatcher(EmComputeDispatcher&& dispatcher, unsigned int x, unsigned int y,
                                               unsigned int z);
    EmComputeBatchDispatcher& AppendIndirectDispatcher(EmComputeDispatcher&& dispatcher,
                                                       EmComputePooledResource<EmGenericBufferMemoryPool> args,
                                                       unsigned int offset);
    void DispatchAll(EmDrawContext* context);

private:
#ifdef XGCORE_EXPORTS
    std::vector<EmComputeBatchEntry>* m_entries;  // 0x00
#else
    void* m_unk00;
#endif
};

}  // namespace Eva
}  // namespace XG
