#include "GE/Resource.h"
#include "XG/Heap.h"

namespace XG {
namespace GE {

extern "C" ErrorCode sub_1801020f0(void* bytecode, unsigned int size, void** out_shader);

namespace {
struct D3D11Unknown {
    virtual long QueryInterface(const void*, void**) = 0;
    virtual unsigned long AddRef() = 0;
    virtual unsigned long Release() = 0;
};
}  // namespace

// NON_MATCHING: retail LTCG omits the unused g_heap receiver load in rcx (#267).
VertexShader::VertexShader() : Resource(9) {
    m_impl = XG_NEW Impl();
}

VertexShader::~VertexShader() {
    if (m_impl) {
        ReleaseResource();
        delete m_impl;
        m_impl = nullptr;
    }
}

ErrorCode VertexShader::Create(void* data, unsigned int size) {
    m_impl->shader = nullptr;
    return sub_1801020f0(data, size, &m_impl->shader);
}

void* VertexShader::GetResource() {
    return m_impl->shader;
}

void VertexShader::ReleaseResource() {
    if (m_impl && m_impl->shader) {
        static_cast<D3D11Unknown*>(m_impl->shader)->Release();
        m_impl->shader = nullptr;
    }
}

}  // namespace GE
}  // namespace XG
