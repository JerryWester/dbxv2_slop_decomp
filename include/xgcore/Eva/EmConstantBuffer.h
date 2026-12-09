#pragma once
#include "XG/Api.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmHandlePool.h"

namespace XG {
namespace Eva {

class XGCORE_API EmConstantBuffer {
public:
    EmConstantBuffer() : m_buffer(nullptr) {}
    ~EmConstantBuffer() { m_buffer = nullptr; }

    EmResult Create(const GE::ConstantBufferCreationDesc& desc);
    void Release();
    void ReleaseDirect();
    void SetConstantBuffer(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot);
    unsigned int GetByteSize() const {
        if (!m_buffer) return 0;
        return m_buffer->m_desc->size;
    }

    GE::ConstantBuffer* m_buffer;  // 0x00
};

template <>
struct EmHandleMagic<EmConstantBuffer> {
    enum { value = 0xf9 };
};

class XGCORE_API EmConstantBufferMemoryPool {
public:
    EmConstantBufferMemoryPool(unsigned int shift);
    virtual ~EmConstantBufferMemoryPool();

    static EmConstantBufferMemoryPool* GetInstance();
    static void Initialize(unsigned int shift);
    static void Finalize();

    unsigned int CreateAddCB(const GE::ConstantBufferCreationDesc& desc);
    void Remove(unsigned int handle);
    void SafeRemove(unsigned int& handle);
    void Release();
    void SetConstantBuffer(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot, unsigned int handle);
    unsigned int GetByteSize();

    EmHandlePool<EmConstantBuffer> m_pool;  // 0x08

private:
    friend class EmDraw;
    friend class EmComputeDispatcher;
    friend class EmComputeBatchDispatcher;
    static EmConstantBufferMemoryPool* m_pInstance;
};

}  // namespace Eva
}  // namespace XG
