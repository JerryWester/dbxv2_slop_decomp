#include "GE/Resource.h"
#include "XG/Heap.h"

namespace XG {
namespace GE {

namespace {
struct VertexBufferImpl {
    VertexBufferCreationDesc desc;  // 0x00..0x17
    ID3D11Buffer* buffer;           // 0x18
    void* unk20;                    // 0x20

    VertexBufferImpl() : buffer(nullptr), unk20(nullptr) {}
};

struct GenericBufferImpl {
    GenericBufferCreationDesc desc;  // 0x00..0x27
    void* platform;                  // 0x28
};

struct PlatformGenericBuffer {
    ID3D11Buffer* buffer;  // 0x00
};

struct D3D11Unknown {
    virtual long QueryInterface(const void*, void**) = 0;
    virtual unsigned long AddRef() = 0;
    virtual unsigned long Release() = 0;
};
}  // namespace

ErrorCode CreatePlatformVertexBuffer(const VertexBufferCreationDesc& desc, ID3D11Buffer** out);  // GE/PlatformBuffer

// NON_MATCHING: retail LTCG omits the unused g_heap receiver load in rcx (#267).
VertexBuffer::VertexBuffer() : Resource(5) {
    m_desc = reinterpret_cast<BufferDesc*>(XG_NEW VertexBufferImpl());
}

VertexBuffer::~VertexBuffer() {
    if (m_desc) {
        delete reinterpret_cast<VertexBufferImpl*>(m_desc);
    }
}

ErrorCode VertexBuffer::Create(const VertexBufferCreationDesc& desc) {
    VertexBufferImpl* impl = reinterpret_cast<VertexBufferImpl*>(m_desc);
    ErrorCode err = CreatePlatformVertexBuffer(desc, &impl->buffer);
    if (err != 0) {
        return err;
    }
    reinterpret_cast<VertexBufferImpl*>(m_desc)->desc = desc;
    reinterpret_cast<VertexBufferImpl*>(m_desc)->desc.data = nullptr;
    return static_cast<ErrorCode>(0);
}

ErrorCode VertexBuffer::Create(GenericBuffer* generic, unsigned int stride) {
    if (!generic) {
        return static_cast<ErrorCode>(-3);
    }
    if ((reinterpret_cast<GenericBufferImpl*>(generic->m_desc)->desc.flags & 0x800) == 0) {
        return static_cast<ErrorCode>(-4);
    }
    PlatformGenericBuffer* platform =
        static_cast<PlatformGenericBuffer*>(generic->GetPlatformResource());
    if (!platform) {
        return static_cast<ErrorCode>(-4);
    }
    VertexBufferImpl* impl = reinterpret_cast<VertexBufferImpl*>(m_desc);
    if (platform->buffer) {
        reinterpret_cast<D3D11Unknown*>(platform->buffer)->AddRef();
    }
    impl->buffer = platform->buffer;
    GenericBufferImpl* src = reinterpret_cast<GenericBufferImpl*>(generic->m_desc);
    VertexBufferImpl* dst = reinterpret_cast<VertexBufferImpl*>(m_desc);
    dst->desc.size = src->desc.size;
    dst->desc.usage |= (src->desc.flags & 0x3010000);
    dst->desc.stride = stride;
    dst->desc.data = nullptr;
    reinterpret_cast<VertexBufferImpl*>(m_desc)->desc.usage |= 1;
    m_shared = 1;
    return static_cast<ErrorCode>(0);
}

void* VertexBuffer::GetResource() {
    return reinterpret_cast<VertexBufferImpl*>(m_desc)->buffer;
}

}  // namespace GE
}  // namespace XG
