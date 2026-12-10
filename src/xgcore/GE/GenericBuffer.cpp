#include "GE/Resource.h"
#include "XG/Heap.h"
#include <cstring>
#include <d3d11.h>

namespace XG {
namespace GE {

struct PlatformGenericBuffer {
    ~PlatformGenericBuffer();  // sub_1800f4e20
    ID3D11Buffer* buffer;      // 0x00
};

struct GenericBufferImpl {
    GenericBufferCreationDesc desc;   // 0x00..0x27
    PlatformGenericBuffer* platform;  // 0x28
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

ErrorCode CreatePlatformGenericBuffer(const GenericBufferCreationDesc& desc, PlatformGenericBuffer** out);  // sub_1800f39c0

static_assert(sizeof(GenericBufferCreationDesc) == 0x28, "GenericBufferCreationDesc size");
static_assert(sizeof(GenericBufferImpl) == 0x30, "GenericBufferImpl size");
static_assert(sizeof(GenericBuffer) == 0x30, "GenericBuffer size");

GenericBuffer::GenericBuffer() : Resource(8), m_desc(nullptr) {
    GenericBufferImpl* impl = XG_NEW_ALIGNED(16) GenericBufferImpl;
    if (impl) {
        impl->platform = nullptr;
    }
    m_desc = reinterpret_cast<BufferDesc*>(impl);
}

GenericBuffer::~GenericBuffer() {
    GenericBufferImpl* impl = reinterpret_cast<GenericBufferImpl*>(m_desc);
    if (impl) {
        delete impl->platform;
        delete impl;
    }
}

ErrorCode GenericBuffer::Create(const GenericBufferCreationDesc& desc) {
    PlatformGenericBuffer* platform = nullptr;
    ErrorCode err = CreatePlatformGenericBuffer(desc, &platform);
    if (err == kErrorCode_Success) {
        GenericBufferImpl* impl = reinterpret_cast<GenericBufferImpl*>(m_desc);
        PlatformGenericBuffer* old = impl->platform;
        impl->platform = platform;
        delete old;
        impl = reinterpret_cast<GenericBufferImpl*>(m_desc);
        impl->desc = desc;
        reinterpret_cast<GenericBufferImpl*>(m_desc)->desc.data = nullptr;
    }
    return err;
}

ErrorCode GenericBuffer::Map(void** data, unsigned int) {
    PlatformGenericBuffer* platform = reinterpret_cast<GenericBufferImpl*>(m_desc)->platform;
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
    HRESULT hr = ctx->Map(reinterpret_cast<GenericBufferImpl*>(m_desc)->platform->buffer, 0, D3D11_MAP_WRITE, 0, &mapped);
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

void GenericBuffer::Unmap() {
    PlatformGenericBuffer* platform = reinterpret_cast<GenericBufferImpl*>(m_desc)->platform;
    if (!platform || !platform->buffer) {
        return;
    }
    ID3D11DeviceContext* ctx = Engine::s_instance->GetEngineDevice()->context;
    if (!ctx) {
        return;
    }
    ctx->Unmap(reinterpret_cast<GenericBufferImpl*>(m_desc)->platform->buffer, 0);
}

void* GenericBuffer::GetPlatformResource() {
    return reinterpret_cast<GenericBufferImpl*>(m_desc)->platform;
}

unsigned int GenericBuffer::QuerySize() const {
    PlatformGenericBuffer* platform = reinterpret_cast<GenericBufferImpl*>(m_desc)->platform;
    if (!platform || !platform->buffer) {
        return 0;
    }
    D3D11_BUFFER_DESC desc;
    platform->buffer->GetDesc(&desc);
    return desc.ByteWidth;
}

void GenericBuffer::ReleaseResource() {
    GenericBufferImpl* impl = reinterpret_cast<GenericBufferImpl*>(m_desc);
    PlatformGenericBuffer* platform = impl->platform;
    impl->platform = nullptr;
    delete platform;
}

}  // namespace GE
}  // namespace XG
