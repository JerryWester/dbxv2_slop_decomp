#pragma once
#include "XG/Api.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmHandlePool.h"

namespace XG {
namespace Eva {

class XGCORE_API EmGenericBuffer {
public:
    EmGenericBuffer() : m_buffer(nullptr) {}
    ~EmGenericBuffer() { m_buffer = nullptr; }

    EmResult Create(const GE::GenericBufferCreationDesc& desc);
    void Release();
    void ClearRWGenericBufferUint(EmDrawContext* context, GE::GenericBufferType type, const unsigned int values[4]);
    void ClearRWGenericBufferFloat(EmDrawContext* context, GE::GenericBufferType type, const float values[4]);
    void CopyStructureCountTo(EmDrawContext* context, EmGenericBuffer* dst, unsigned int offset);
    void SetGenericBuffer(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot,
                          GE::GenericBufferType type);
    void SetRWGenericBuffer(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot,
                            GE::GenericBufferType type, unsigned int initial_count);
    unsigned int GetByteSize() const;
    GE::GenericBuffer* GetBufferPointer();

    GE::GenericBuffer* m_buffer;  // 0x00
};

template <>
struct EmHandleMagic<EmGenericBuffer> {
    enum { value = 0xfa };
};

class XGCORE_API EmGenericBufferMemoryPool {
public:
    EmGenericBufferMemoryPool(unsigned int shift);
    virtual ~EmGenericBufferMemoryPool();

    static EmGenericBufferMemoryPool* GetInstance();
    static void Initialize(unsigned int shift);
    static void Finalize();

    unsigned int CreateAddGB(const GE::GenericBufferCreationDesc& desc);
    void Remove(unsigned int handle);
    void SafeRemove(unsigned int& handle);
    void Release();
    EmGenericBuffer* GetGenericBuffer(unsigned int handle);
    void ClearRWGenericBufferUint(EmDrawContext* context, unsigned int handle, GE::GenericBufferType type,
                                  const unsigned int values[4]);
    void ClearRWGenericBufferFloat(EmDrawContext* context, unsigned int handle, GE::GenericBufferType type,
                                   const float values[4]);
    void CopyStructureCount(EmDrawContext* context, unsigned int dst, unsigned int offset, unsigned int src);
    void SetGenericBuffer(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot,
                          GE::GenericBufferType type, unsigned int handle);
    void SetRWGenericBuffer(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot,
                            GE::GenericBufferType type, unsigned int handle, unsigned int initial_count);

    unsigned int GetByteSize();  // folds into EmConstantBufferMemoryPool::GetByteSize
    EmHandlePool<EmGenericBuffer> m_pool;  // 0x08

private:
    friend class EmDraw;
    friend class EmComputeDispatcher;
    friend class EmComputeBatchDispatcher;
    template <class Pool>
    friend class EmComputePooledResource;
    static EmGenericBufferMemoryPool* m_pInstance;
};

}  // namespace Eva
}  // namespace XG
