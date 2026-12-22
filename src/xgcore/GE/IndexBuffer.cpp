#include "GE/Resource.h"
#include "XG/Heap.h"
#include <d3d11.h>

namespace XG {
namespace GE {

struct IndexBufferImpl {
    IndexBufferCreationDesc desc;  // 0x00..0x17
    ID3D11Buffer* buffer;          // 0x18
    void* unk20;                   // 0x20
};

struct EngineDevice {
    ID3D11Device* device;          // 0x00
    ID3D11DeviceContext* context;  // 0x08
};

class Engine {
public:
    virtual void vf00();
    virtual void vf08();
    virtual void vf10();
    virtual void vf18();
    virtual void vf20();
    virtual void vf28();
    virtual void vf30();
    virtual void vf38();
    virtual void vf40();
    virtual void vf48();
    virtual void vf50();
    virtual void vf58();
    virtual void vf60();
    virtual void vf68();
    virtual void vf70();
    virtual void vf78();
    virtual void vf80();
    virtual void vf88();
    virtual void vf90();
    virtual void vf98();
    virtual EngineDevice* GetEngineDevice();  // [20] +0xa0

    static Engine* s_instance;
};

ErrorCode CreatePlatformIndexBuffer(const IndexBufferCreationDesc& desc, ID3D11Buffer** out);  // sub_1800f3710

static_assert(sizeof(IndexBufferCreationDesc) == 0x18, "IndexBufferCreationDesc size");
static_assert(sizeof(IndexBufferImpl) == 0x28, "IndexBufferImpl size");
static_assert(sizeof(IndexBuffer) == 0x30, "IndexBuffer size");

IndexBuffer::IndexBuffer() : Resource(6), m_desc(nullptr) {
    IndexBufferImpl* impl = XG_NEW_ALIGNED(16) IndexBufferImpl;
    if (impl) {
        impl->buffer = nullptr;
        impl->unk20 = nullptr;
    }
    m_desc = reinterpret_cast<BufferDesc*>(impl);
}

IndexBuffer::~IndexBuffer() {
    IndexBufferImpl* impl = reinterpret_cast<IndexBufferImpl*>(m_desc);
    if (impl) {
        if (impl->unk20) {
            XG::g_heap.Free(impl->unk20);
        }
        delete impl;
    }
}

ErrorCode IndexBuffer::Create(const IndexBufferCreationDesc& desc) {
    IndexBufferImpl* impl = reinterpret_cast<IndexBufferImpl*>(m_desc);
    ErrorCode err = CreatePlatformIndexBuffer(desc, &impl->buffer);
    if (err != kErrorCode_Success) {
        return err;
    }
    reinterpret_cast<IndexBufferImpl*>(m_desc)->desc = desc;
    return kErrorCode_Success;
}

ErrorCode IndexBuffer::Map(void** data, unsigned int) {
    if (!reinterpret_cast<IndexBufferImpl*>(m_desc)->buffer) {
        return kErrorCode_InvalidArg;
    }
    ID3D11DeviceContext* ctx = Engine::s_instance->GetEngineDevice()->context;
    IndexBufferImpl* impl = reinterpret_cast<IndexBufferImpl*>(m_desc);
    D3D11_MAPPED_SUBRESOURCE mapped = {0};
    if ((impl->desc.usage & 0x10001) == 0x10000) {
        HRESULT hr = ctx->Map(impl->buffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
        if (FAILED(hr)) {
            switch (hr) {
                case E_OUTOFMEMORY:
                    return kErrorCode_Failed;
                case DXGI_ERROR_INVALID_CALL:
                    return kErrorCode_InvalidArg;
                default:
                    return kErrorCode_Error;
            }
        }
        *data = mapped.pData;
        return kErrorCode_Success;
    }
    return kErrorCode_InvalidArg;
}

void IndexBuffer::Unmap() {
    if (!reinterpret_cast<IndexBufferImpl*>(m_desc)->buffer) {
        return;
    }
    ID3D11DeviceContext* ctx = Engine::s_instance->GetEngineDevice()->context;
    ctx->Unmap(reinterpret_cast<IndexBufferImpl*>(m_desc)->buffer, 0);
}

unsigned int IndexBuffer::QuerySize() const {
    ID3D11Buffer* buf = reinterpret_cast<IndexBufferImpl*>(m_desc)->buffer;
    if (buf) {
        D3D11_BUFFER_DESC desc;
        buf->GetDesc(&desc);
        return desc.ByteWidth;
    }
    return 0;
}

void IndexBuffer::ReleaseResource() {
    ID3D11Buffer* buf = reinterpret_cast<IndexBufferImpl*>(m_desc)->buffer;
    if (buf) {
        buf->Release();
        reinterpret_cast<IndexBufferImpl*>(m_desc)->buffer = nullptr;
    }
}

}  // namespace GE
}  // namespace XG
