#pragma once
#include "XG/Api.h"
#include "GE/Resource.h"
#include "Eva/EmDrawContext.h"

namespace XG {
namespace Eva {

enum EmTextureFormat { };
enum EmTextureCreateMode { };
enum EmResult : int;
class EmTexture;

// Settings for a texture made from file data (DDS and the like). GUESS names.
struct EmTextureDesc {
    EmTextureDesc() : data(nullptr), size(0), unk0c(0), unk10(0), flags(0), texture(nullptr) {}

    const void* data;    // 0x00
    unsigned int size;   // 0x08 bytes
    int unk0c;           // 0x0c
    unsigned int unk10;  // 0x10
    unsigned int flags;  // 0x14  8: create on the render thread (queue it)
    EmTexture* texture;  // 0x18  set when queued
};

// Settings for an empty texture of a given size. GUESS names.
struct EmTextureExplicitDesc {
    EmTextureExplicitDesc()
        : width(0), height(0), format(0), mip_levels(1), array_size(1), flags(0), texture(nullptr) {}

    unsigned int width;       // 0x00
    unsigned int height;      // 0x04
    unsigned int format;      // 0x08
    unsigned int mip_levels;  // 0x0c
    unsigned int array_size;  // 0x10
    unsigned int flags;       // 0x14  4: render target, 8: queue it
    EmTexture* texture;       // 0x18
};

class XGCORE_API EmTexture {
public:
    EmTexture(unsigned int handle) throw() : m_texture(nullptr), m_ref_count(0), m_handle(handle) {}
    ~EmTexture();
    static EmTexture* Instantiate(const EmTextureDesc& desc);
    static EmTexture* Instantiate(const EmTextureExplicitDesc& desc);
    static EmTexture* Instantiate(const void* data, unsigned int size, unsigned int flags);
    static EmTexture* Instantiate(const void* data, unsigned int size, int unk, unsigned int flags);
    EmResult Create(const EmTextureDesc& desc);
    EmResult Create(const EmTextureExplicitDesc& desc);
    void Release();
#ifdef XGCORE_EXPORTS
    void Uninstantiate() {
        if (this) this->~EmTexture();
    }
#else
    void Uninstantiate();
#endif
    void AddReference();

    void* GetRawTexture();
    EmTextureFormat GetFormat() const;
    void GetPixelSize(unsigned int* width, unsigned int* height) const;
#ifdef XGCORE_EXPORTS
    unsigned int GetByteSize() const {
        if (!m_texture) return 0;
        return m_texture->QuerySize();
    }
#else
    unsigned int GetByteSize() const;
#endif

    void SetTexture(EmDrawContext* context, unsigned int slot) const;
    void SetVertexTexture(EmDrawContext* context, unsigned int slot) const;
    void SetTexture(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot) const;
    void SetRWTexture(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot) const;
    void ClearRWTextureUint(EmDrawContext* context, const unsigned int values[4]) const;
    void ClearRWTextureFloat(EmDrawContext* context, const float values[4]) const;

    GE::Texture2D* m_texture;  // 0x00
    int m_ref_count;           // 0x08
    unsigned int m_handle;     // 0x0c  slot in EmTextureMemoryPool

private:
    // The container's create helpers call the shared body directly.
    friend class EmTextureContainer;
    // Instantiate's shared body (sub_1800847b0 / sub_1800848e0). GUESS name.
    static __declspec(noinline) EmTexture* instantiate(const EmTextureDesc& desc);
    static __declspec(noinline) EmTexture* instantiate(const EmTextureExplicitDesc& desc);
};

}  // namespace Eva
}  // namespace XG

#include "Eva/EmHandlePool.h"

namespace XG {
namespace Eva {

// One pool slot: the EmTexture is placement-constructed in the buffer.
struct EmTextureEntry {
    unsigned char buffer[0x40];  // 0x00
    EmTexture* texture;          // 0x40
};

template <>
struct EmHandleMagic<EmTextureEntry> {
    enum { value = 0xfb };
};

template <>
EmHandlePool<EmTextureEntry>::EmHandlePool(unsigned int shift);

class XGCORE_API EmTextureMemoryPool {
public:
    EmTextureMemoryPool(unsigned int shift);
    virtual ~EmTextureMemoryPool();
    static EmTextureMemoryPool* GetInstance();
    static void Initialize(unsigned int shift);
    static void Finalize();
    unsigned int Alloc();
    void Free(unsigned int handle);
    unsigned int GetByteSize();
    void SetTexture(unsigned int handle, EmTexture* texture);
    unsigned char* GetBuffer(unsigned int handle);
    const EmTexture* GetTexture(unsigned int handle) const;

    EmHandlePool<EmTextureEntry> m_pool;  // 0x08

private:
    friend class EmDraw;
    friend class EmTexture;
    static EmTextureMemoryPool* m_pInstance;
};

// Textures created off the render thread wait here (mode 1, or flag 8).
class XGCORE_API EmTextureQueue {
public:
    EmTextureQueue();
    virtual void Uninstantiate() {}
    virtual ~EmTextureQueue();

    static EmTextureQueue* GetInstance();
    static EmTextureQueue* Instantiate(const char* file, int line, const char* name);
    void Enqueue(EmTextureDesc& desc);
    void Enqueue(EmTextureExplicitDesc& desc);
    void Dequeue(EmTextureDesc& desc);
    void Dequeue(EmTextureExplicitDesc& desc);
    void SetCreateMode(EmTextureCreateMode mode);
    EmResult Execute(unsigned int bytes);
    int IsComplete() const;
    void Clear();

    EmRingQueue<EmTextureDesc> m_queue;                  // 0x08
    EmRingQueue<EmTextureExplicitDesc> m_explicit_queue;  // 0x50
    int m_mode;                                          // 0x98  0: create now, 1: queue
};

}  // namespace Eva
}  // namespace XG
