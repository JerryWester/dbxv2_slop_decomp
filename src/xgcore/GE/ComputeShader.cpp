#include "GE/Resource.h"
#include "XG/Heap.h"

namespace XG {
namespace GE {

extern "C" ErrorCode sub_180102290(void* bytecode, unsigned int size, ComputeShader::PlatformShader** out_shader);

namespace {
struct D3D11Unknown {
    virtual long QueryInterface(const void*, void**) = 0;
    virtual unsigned long AddRef() = 0;
    virtual unsigned long Release() = 0;
};
}  // namespace

// NON_MATCHING: retail LTCG omits the unused g_heap receiver load in rcx (#267).
ComputeShader::ComputeShader() : Resource(0xe) {
    m_impl = XG_NEW Impl();
}

// NON_MATCHING: retail LTCG omits the unused g_heap receiver load in rcx (#267).
ComputeShader::~ComputeShader() {
    if (m_impl) {
        delete m_impl;
    }
}

ErrorCode ComputeShader::Create(void* data, unsigned int size) {
    m_impl->shader = nullptr;
    return sub_180102290(data, size, &m_impl->shader);
}

void* ComputeShader::GetResource() {
    return m_impl->shader;
}

// NON_MATCHING: retail LTCG omits the unused g_heap receiver load in rcx (#267).
void ComputeShader::ReleaseResource() {
    if (m_impl->shader) {
        if (m_impl->shader->d3d_shader) {
            static_cast<D3D11Unknown*>(m_impl->shader->d3d_shader)->Release();
            m_impl->shader->d3d_shader = nullptr;
        }
        if (m_impl->shader) {
            delete m_impl->shader;
            m_impl->shader = nullptr;
        }
    }
}

}  // namespace GE
}  // namespace XG
