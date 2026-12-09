#include "Eva/EmShaderDriver.h"
#include "GE/Device.h"

namespace XG {
namespace Eva {

// EmShaderDriverMemoryPool ---------------------------------------------------

EmShaderDriverMemoryPool* EmShaderDriverMemoryPool::m_pInstance;

EmShaderDriverMemoryPool::EmShaderDriverMemoryPool(unsigned int shift) : m_pool(shift) {}

EmShaderDriverMemoryPool::~EmShaderDriverMemoryPool() {}

EmShaderDriverMemoryPool* EmShaderDriverMemoryPool::GetInstance() { return m_pInstance; }

void EmShaderDriverMemoryPool::Initialize(unsigned int shift) {
    if (!m_pInstance) m_pInstance = XG_NEW_ALIGNED(16) EmShaderDriverMemoryPool(shift);
    m_pInstance->m_pool.Clear();
}

void EmShaderDriverMemoryPool::Finalize() {
    if (m_pInstance) {
        delete m_pInstance;
        m_pInstance = nullptr;
    }
}

unsigned char* EmShaderDriverMemoryPool::GetBuffer(unsigned int handle) {
    return reinterpret_cast<unsigned char*>(m_pool.Find(handle));
}

// EmGlobalDriverMemoryPool ---------------------------------------------------

EmGlobalDriverMemoryPool* EmGlobalDriverMemoryPool::m_pInstance;

unsigned int EmGlobalDriverMemoryPool::Alloc() {
    GE::EngineLock lock;
    return m_pool.AddInline();
}

// The original protects Unlock itself with terminate-on-unwind, but does not
// register an unlock cleanup around the pool operation.
static __forceinline void UnlockDriverPoolEngine() noexcept {
    GE::Engine::GetInstance()->Unlock();
}

void EmGlobalDriverMemoryPool::Free(unsigned int handle) {
    GE::Engine::GetInstance()->Lock();
    m_pool.Remove(handle);
    UnlockDriverPoolEngine();
}

EmGlobalDriverMemoryPool::EmGlobalDriverMemoryPool(unsigned int shift) : m_pool(shift) {}

EmGlobalDriverMemoryPool::~EmGlobalDriverMemoryPool() {}

EmGlobalDriverMemoryPool* EmGlobalDriverMemoryPool::GetInstance() { return m_pInstance; }

void EmGlobalDriverMemoryPool::Initialize(unsigned int shift) {
    if (!m_pInstance) m_pInstance = XG_NEW_ALIGNED(16) EmGlobalDriverMemoryPool(shift);
    m_pInstance->m_pool.Clear();
}

void EmGlobalDriverMemoryPool::Finalize() {
    if (m_pInstance) {
        delete m_pInstance;
        m_pInstance = nullptr;
    }
}

unsigned char* EmGlobalDriverMemoryPool::GetBuffer(unsigned int handle) {
    return reinterpret_cast<unsigned char*>(m_pool.Find(handle));
}

}  // namespace Eva
}  // namespace XG
