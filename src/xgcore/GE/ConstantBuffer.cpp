#include "GE/Resource.h"
#include "XG/Heap.h"
#include <cstring>
#include <d3d11.h>

namespace XG {
namespace GE {

struct PlatformConstantBuffer {
    ID3D11Buffer* buffer;  // 0x00
};

struct ConstantBufferImpl {
    ConstantBufferCreationDesc desc;   // 0x00..0x0f
    PlatformConstantBuffer* platform;  // 0x10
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

ErrorCode CreatePlatformConstantBuffer(const ConstantBufferCreationDesc& desc, PlatformConstantBuffer** out);  // sub_1800f3830

static_assert(sizeof(ConstantBufferCreationDesc) == 0x10, "ConstantBufferCreationDesc size");
static_assert(sizeof(ConstantBufferImpl) == 0x18, "ConstantBufferImpl size");
static_assert(sizeof(ConstantBuffer) == 0x30, "ConstantBuffer size");

ConstantBuffer::ConstantBuffer() : Resource(7), m_desc(nullptr) {
    ConstantBufferImpl* impl = XG_NEW_ALIGNED(16) ConstantBufferImpl;
    if (impl) {
        impl->desc.size = 0;
        impl->desc.usage = 0;
        impl->desc.data = nullptr;
        impl->platform = nullptr;
    }
    m_desc = reinterpret_cast<BufferDesc*>(impl);
}

ConstantBuffer::~ConstantBuffer() {
    ConstantBufferImpl* impl = reinterpret_cast<ConstantBufferImpl*>(m_desc);
    if (impl) {
        if (impl->platform) {
            if (impl->platform->buffer) {
                ID3D11Buffer* buf = impl->platform->buffer;
                impl->platform->buffer = nullptr;
                buf->Release();
            }
            delete impl->platform;
        }
        delete impl;
    }
}

ErrorCode ConstantBuffer::Create(const ConstantBufferCreationDesc& desc) {
    PlatformConstantBuffer* platform = nullptr;
    ErrorCode err = CreatePlatformConstantBuffer(desc, &platform);
    if (err == kErrorCode_Success) {
        ConstantBufferImpl* impl = reinterpret_cast<ConstantBufferImpl*>(m_desc);
        PlatformConstantBuffer* old = impl->platform;
        impl->platform = platform;
        if (old) {
            if (old->buffer) {
                ID3D11Buffer* buf = old->buffer;
                old->buffer = nullptr;
                buf->Release();
            }
            delete old;
        }
        impl = reinterpret_cast<ConstantBufferImpl*>(m_desc);
        impl->desc = desc;
        reinterpret_cast<ConstantBufferImpl*>(m_desc)->desc.data = nullptr;
    }
    return err;
}

ErrorCode ConstantBuffer::Map(void** data, unsigned int) {
    PlatformConstantBuffer* platform = reinterpret_cast<ConstantBufferImpl*>(m_desc)->platform;
    if (!platform) {
        return kErrorCode_InvalidArg;
    }
    if (!platform->buffer) {
        return kErrorCode_InvalidArg;
    }
    ID3D11DeviceContext* ctx = Engine::s_instance->GetEngineDevice()->context;
    if (!ctx) {
        return kErrorCode_InvalidArg;
    }
    D3D11_MAPPED_SUBRESOURCE mapped;
    ZeroMemory(&mapped, sizeof(mapped));
    HRESULT hr = ctx->Map(reinterpret_cast<ConstantBufferImpl*>(m_desc)->platform->buffer, 0, D3D11_MAP_WRITE, 0, &mapped);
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

void ConstantBuffer::Unmap() {
    PlatformConstantBuffer* platform = reinterpret_cast<ConstantBufferImpl*>(m_desc)->platform;
    if (!platform || !platform->buffer) {
        return;
    }
    ID3D11DeviceContext* ctx = Engine::s_instance->GetEngineDevice()->context;
    if (!ctx) {
        return;
    }
    ctx->Unmap(reinterpret_cast<ConstantBufferImpl*>(m_desc)->platform->buffer, 0);
}

void* ConstantBuffer::GetPlatformResource() {
    return reinterpret_cast<ConstantBufferImpl*>(m_desc)->platform;
}

unsigned int ConstantBuffer::QuerySize() const {
    PlatformConstantBuffer* platform = reinterpret_cast<ConstantBufferImpl*>(m_desc)->platform;
    if (!platform || !platform->buffer) {
        return 0;
    }
    D3D11_BUFFER_DESC desc;
    platform->buffer->GetDesc(&desc);
    return desc.ByteWidth;
}

void ConstantBuffer::ReleaseResource() {
    ConstantBufferImpl* impl = reinterpret_cast<ConstantBufferImpl*>(m_desc);
    PlatformConstantBuffer* platform = impl->platform;
    impl->platform = nullptr;
    if (platform) {
        if (platform->buffer) {
            ID3D11Buffer* buf = platform->buffer;
            platform->buffer = nullptr;
            buf->Release();
        }
        delete platform;
    }
}

}  // namespace GE
}  // namespace XG
