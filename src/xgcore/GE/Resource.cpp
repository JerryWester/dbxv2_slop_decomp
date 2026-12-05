#include "GE/Resource.h"

namespace XG {
namespace GE {

// AddRef is defined inline in the header (LTCG inlined it everywhere).

unsigned int Resource::Release() {
    unsigned int count = _InterlockedExchangeAdd(reinterpret_cast<volatile long*>(&m_ref), -1);
    if (count == 1) ResourceManager::GetInstancePtr()->Release(this);
    return count;
}

unsigned int Resource::GetRef() const { return m_ref; }

int Resource::IsShared() const { return m_shared; }

void* Resource::GetPlatformResource() { return nullptr; }

int Texture2D::IsCubeMap() const { return m_desc->dimension == 6; }

void* Texture2D::GetResource() {
    PlatformResource* platform = m_desc->platform;
    if (!platform) return nullptr;
    return platform->resource;
}

void* Texture2D::GetPlatformResource() { return m_desc->platform; }

}  // namespace GE
}  // namespace XG
