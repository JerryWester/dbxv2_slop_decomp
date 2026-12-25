#pragma once
#include "XG/Api.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmHandlePool.h"

namespace XG {
namespace Afx {
class EvaCoreEvent;
}
namespace Eva {

enum EmIndexBufferElementType {
    EM_INDEX_BUFFER_ELEMENT_16 = 0,
    EM_INDEX_BUFFER_ELEMENT_32 = 1,
    EM_INDEX_BUFFER_ELEMENT_AUTO = 2,  // GUESS: 32-bit when count > 0xffff
};

// Flags of EmIndexBuffer::Create.
enum {
    EM_INDEX_BUFFER_DYNAMIC = 0x1,  // GUESS name: dynamic usage, recreated on device reset
};

class XGCORE_API EmIndexBuffer {
public:
    EmIndexBuffer() {}
    ~EmIndexBuffer();

    EmResult Create(const void* data, unsigned int count, EmIndexBufferElementType type, unsigned int flags);
    EmResult Create(const void* data, unsigned int count, unsigned int flags);
    void Release();
    void ReleaseDirect();
    void ResetDevice();
    void SetIndexBuffer(EmDrawContext* context);
    EmResult WriteBuffer(const void* data, unsigned int size);

private:
    friend EmResult createAuto(EmIndexBuffer* buffer, const void* data, unsigned int count, unsigned int flags);
    EmResult create(const GE::IndexBufferCreationDesc& desc, const void* data, unsigned int flags);

public:
    const void* m_data;       // 0x00
    unsigned int m_size;      // 0x08 bytes
    unsigned int m_flags;     // 0x0c
    GE::IndexBuffer* m_buffer;  // 0x10
};

struct EmIndexBufferDesc {
    EmIndexBufferDesc() : data(nullptr), count(0), type(EM_INDEX_BUFFER_ELEMENT_AUTO), flags(0), handle((unsigned int)-1) {}

    const void* data;               // 0x00
    unsigned int count;             // 0x08
    EmIndexBufferElementType type;  // 0x0c
    unsigned int flags;             // 0x10
    unsigned int handle;            // 0x14
};

class XGCORE_API EmIndexBufferMemoryPool {
public:
    EmIndexBufferMemoryPool(unsigned int shift);
    virtual ~EmIndexBufferMemoryPool();

    static EmIndexBufferMemoryPool* GetInstance();
    static void Initialize(unsigned int shift);
    static void Finalize();

    unsigned int CreateAddIB(const void* data, unsigned int count, EmIndexBufferElementType type, unsigned int flags);
    unsigned int CreateAddIB(const void* data, unsigned int count, unsigned int flags);
    void Remove(unsigned int handle);
    void SafeRemove(unsigned int& handle);
    void Release();
    void ResetDevice();
    void LostDevice();
    void SetIndexBuffer(EmDrawContext* context, unsigned int handle);
    EmIndexBuffer* GetIndexBuffer(unsigned int handle);
    unsigned int GetByteSize();

    EmHandlePool<EmIndexBuffer> m_pool;  // 0x08

private:
    friend class ModelGeometryCore;
    friend class ModelMeshCore;
    friend class ModelMeshGroupCore;
    friend class EmMeshGroup;
    template <class Traits> friend class ModelRenderer;
    friend class EmDraw;
    friend class Afx::EvaCoreEvent;  // LTCG inlined EmDraw::LostDevice
    static EmIndexBufferMemoryPool* m_pInstance;
};

// Index buffers created off the render thread wait here (mode 1).
class XGCORE_API EmIndexBufferQueue {
public:
    EmIndexBufferQueue();
    virtual void Uninstantiate() {}
    virtual ~EmIndexBufferQueue();

    static EmIndexBufferQueue* GetInstance();
    static EmIndexBufferQueue* Instantiate(const char* file, int line, const char* name);
    void Execute(unsigned int count);

private:
    void Enqueue(EmIndexBufferDesc& desc);
    void Dequeue(EmIndexBufferDesc& desc);

public:
    EmRingQueue<EmIndexBufferDesc> m_queue;  // 0x08
    int m_mode;                              // 0x50 0: create now, 1: queue

    friend unsigned int createAddIB(EmIndexBufferDesc& desc, EmHandlePool<EmIndexBuffer>& pool);
};

}  // namespace Eva
}  // namespace XG
