#pragma once
// Compute shader dispatch helpers exported by xgcore. Only what render_pass
// calls is declared; the layouts are opaque.
#include "XG/Api.h"
#include "GE/Resource.h"

namespace XG {
namespace Eva {

class EmDrawContext;
class EmGenericBufferMemoryPool;

// A handle into one of the resource pools, passed by value.
template <class Pool>
class EmComputePooledResource {
public:
    EmComputePooledResource(unsigned int handle) : m_handle(handle) {}

    unsigned int m_handle;  // 0x00
};

// The compute shaders, looked up by name.
class XGCORE_API EmCsContainer {
public:
    static EmCsContainer* GetInstance();
    int GetIndex(const char* name) const;
};

// One dispatch of a compute shader with its bound resources.
class XGCORE_API EmComputeDispatcher {
public:
    explicit EmComputeDispatcher(int shader);
    ~EmComputeDispatcher();

    EmComputeDispatcher& AddGenericBuffer(unsigned int slot, GE::GenericBufferType type,
                                          EmComputePooledResource<EmGenericBufferMemoryPool> buffer);
    EmComputeDispatcher& AddRWGenericBuffer(unsigned int slot, GE::GenericBufferType type,
                                            EmComputePooledResource<EmGenericBufferMemoryPool> buffer,
                                            unsigned int initial_count);
    EmComputeDispatcher& AddConstantBufferByCopy(unsigned int slot, const void* data, unsigned int size);
    void Dispatch(EmDrawContext* context, unsigned int x, unsigned int y, unsigned int z);

private:
    void* m_shader;        // 0x00 from EmCsContainer
    void* m_bindings[3];   // 0x08 a vector of 0x40-byte bindings
};

// A list of dispatches run together.
class XGCORE_API EmComputeBatchDispatcher {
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
    void* m_unk00;
};

}  // namespace Eva
}  // namespace XG
