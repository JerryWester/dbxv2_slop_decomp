#pragma once
#include "XG/Api.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmHandlePool.h"

namespace XG {
namespace Eva {

enum EmVertexBufferUsageType {
    EM_VERTEX_BUFFER_USAGE_DEFAULT = 0,
    EM_VERTEX_BUFFER_USAGE_GENERIC = 1,     // GUESS: vertex buffer backed by a generic (UAV) buffer
    EM_VERTEX_BUFFER_USAGE_GENERIC_EX = 2,  // GUESS: same, with an extra misc flag
    EM_VERTEX_BUFFER_USAGE_NONE = 4,        // constructor default
};

// Flags of EmVertexBuffer::Create.
enum {
    EM_VERTEX_BUFFER_DYNAMIC = 0x1,  // GUESS name
};

class XGCORE_API EmVertexBuffer {
public:
    EmVertexBuffer();
    ~EmVertexBuffer();

    EmResult Create(const void* data, unsigned int count, unsigned int stride, unsigned int flags);
    EmResult Create(const void* data, unsigned int count, unsigned int stride, EmVertexBufferUsageType usage,
                    unsigned int flags);
    void Release();
    void ReleaseDirect();
    void ClearRWGenericBufferUint(EmDrawContext* context, const unsigned int values[4]);
    void ClearRWGenericBufferFloat(EmDrawContext* context, const float values[4]);
    void SetVertexBuffer(EmDrawContext* context);
    void SetGenericBuffer(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot);
    void SetRWGenericBuffer(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot);
    EmResult WriteBuffer(const void* data, unsigned int size);

    const void* m_data;              // 0x00
    unsigned int m_size;             // 0x08 bytes
    unsigned int m_stride;           // 0x0c
    EmVertexBufferUsageType m_usage; // 0x10
    unsigned int m_flags;            // 0x14
    GE::GenericBuffer* m_generic;    // 0x18
    GE::VertexBuffer* m_buffer;      // 0x20
};

struct EmVertexBufferDesc {
    EmVertexBufferDesc()
        : data(nullptr), count(0), stride(0), usage(EM_VERTEX_BUFFER_USAGE_NONE), flags(0), handle((unsigned int)-1) {}

    const void* data;               // 0x00
    unsigned int count;             // 0x08
    unsigned int stride;            // 0x0c
    EmVertexBufferUsageType usage;  // 0x10
    unsigned int flags;             // 0x14
    unsigned int handle;            // 0x18
};

class XGCORE_API EmVertexBufferMemoryPool {
public:
    EmVertexBufferMemoryPool(unsigned int shift);
    virtual ~EmVertexBufferMemoryPool();

    static EmVertexBufferMemoryPool* GetInstance();
    static void Initialize(unsigned int shift);
    static void Finalize();

    unsigned int CreateAddVB(const void* data, unsigned int count, unsigned int stride, unsigned int flags);
    unsigned int CreateAddVB(const void* data, unsigned int count, unsigned int stride, EmVertexBufferUsageType usage,
                             unsigned int flags);
    void Remove(unsigned int handle);
    void SafeRemove(unsigned int& handle);
    void Release();
    void LostDevice();
    void ClearRWGenericBufferUint(EmDrawContext* context, unsigned int handle, const unsigned int values[4]);
    void ClearRWGenericBufferFloat(EmDrawContext* context, unsigned int handle, const float values[4]);
    void SetVertexBuffer(EmDrawContext* context, unsigned int handle);
    void SetGenericBuffer(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot, unsigned int handle);
    void SetRWGenericBuffer(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot, unsigned int handle);
    EmVertexBuffer* GetVertexBuffer(unsigned int handle);
    unsigned int GetByteSize();

    EmHandlePool<EmVertexBuffer> m_pool;  // 0x08

private:
    friend class ModelGeometryCore;
    friend class ModelMeshGroupCore;
    friend class EmMeshGroup;
    template <class Traits> friend class ModelRenderer;
    friend class EmDraw;
    friend class EmComputeDispatcher;
    friend class EmComputeBatchDispatcher;
    static EmVertexBufferMemoryPool* m_pInstance;
};

// Vertex buffers created off the render thread wait here (mode 1).
class XGCORE_API EmVertexBufferQueue {
public:
    EmVertexBufferQueue();
    virtual void Uninstantiate() {}
    virtual ~EmVertexBufferQueue();

    static EmVertexBufferQueue* GetInstance();
    void Execute(unsigned int count);
    int IsComplete();
    void Clear();

private:
    void Enqueue(EmVertexBufferDesc& desc);
    void Dequeue(EmVertexBufferDesc& desc);

public:
    EmRingQueue<EmVertexBufferDesc> m_queue;  // 0x08
    int m_mode;                               // 0x50 0: create now, 1: queue

    friend class EmVertexBufferMemoryPool;
};

}  // namespace Eva
}  // namespace XG
