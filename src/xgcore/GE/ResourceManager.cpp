#include "GE/Resource.h"
#include "XG/Heap.h"
#include <windows.h>

namespace XG {
namespace GE {

namespace {

class ScopedCS {
public:
    explicit ScopedCS(CRITICAL_SECTION& cs) : m_cs(&cs) {
        EnterCriticalSection(m_cs);
    }
    ~ScopedCS() {
        LeaveCriticalSection(m_cs);
    }

private:
    CRITICAL_SECTION* m_cs;
};

}  // namespace

struct PlatformResourcePool {
    PlatformResourcePool();  // sub_1800eaad0
    void Collect();          // sub_1800eac90
    unsigned char m_data[0x20];
};

struct PlatformResourceManager {
    PlatformResourceManager() : m_pool(nullptr) {
        InitializeCriticalSectionAndSpinCount(&m_cs, 0);
    }
    ~PlatformResourceManager() {
        DeleteCriticalSection(&m_cs);
    }

    void Finalize();  // sub_1800ead30

    void Collect() {
        EnterCriticalSection(&m_cs);
        if (m_pool) {
            m_pool->Collect();
        }
        LeaveCriticalSection(&m_cs);
    }

    void LostDevice() {
        ScopedCS lock(m_cs);
    }

    void ResetDevice() {
        ScopedCS lock(m_cs);
    }

    CRITICAL_SECTION m_cs;       // 0x00
    PlatformResourcePool* m_pool;  // 0x28
};

static_assert(sizeof(PlatformResourceManager) == 0x30, "PlatformResourceManager size");
static_assert(sizeof(ResourceManager) == 0x58, "ResourceManager size");

ResourceManager::ResourceManager()
    : m_head(nullptr), m_tail(nullptr), m_released(nullptr), m_count(0), m_platform(nullptr) {
    InitializeCriticalSectionAndSpinCount(reinterpret_cast<CRITICAL_SECTION*>(m_cs), 0);
    m_platform = XG_NEW_ALIGNED(16) PlatformResourceManager();
}

ResourceManager::~ResourceManager() {
    if (m_platform) {
        delete m_platform;
    }
    DeleteCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(m_cs));
}

ErrorCode ResourceManager::Initialize() {
    m_head = nullptr;
    m_tail = nullptr;
    m_released = nullptr;
    m_count = 0;
    m_platform->m_pool = XG_NEW_ALIGNED(16) PlatformResourcePool();
    return kErrorCode_Success;
}

void ResourceManager::Finalize() {
    m_platform->Finalize();
    Collect();
    Resource* res = m_head;
    while (res) {
        Resource* cur = res;
        res = res->m_next;
        cur->ReleaseResource();
        delete cur;
    }
    m_head = nullptr;
    m_tail = nullptr;
    m_released = nullptr;
    m_count = 0;
}

void ResourceManager::Collect() {
    ScopedCS lock(*reinterpret_cast<CRITICAL_SECTION*>(m_cs));
    m_platform->Collect();
    Resource* res = m_released;
    while (res) {
        Resource* cur = res;
        res = res->m_next;
        cur->ReleaseResource();
        delete cur;
    }
    m_released = nullptr;
}

void ResourceManager::LostDevice() {
    ScopedCS lock(*reinterpret_cast<CRITICAL_SECTION*>(m_cs));
    m_platform->LostDevice();
    for (Resource* res = m_head; res; res = res->m_next) {
        res->OnLostDevice();
    }
}

ErrorCode ResourceManager::ResetDevice() {
    ScopedCS lock(*reinterpret_cast<CRITICAL_SECTION*>(m_cs));
    m_platform->ResetDevice();
    for (Resource* res = m_head; res; res = res->m_next) {
        ErrorCode err = res->OnResetDevice();
        if (err != kErrorCode_Success) {
            return err;
        }
    }
    return kErrorCode_Success;
}

void ResourceManager::Add(Resource* resource) {
    ScopedCS lock(*reinterpret_cast<CRITICAL_SECTION*>(m_cs));
    resource->m_next = nullptr;
    resource->m_prev = m_tail;
    if (m_tail) {
        m_tail->m_next = resource;
    } else {
        m_head = resource;
    }
    ++m_count;
    m_tail = resource;
}

void ResourceManager::Release(Resource* resource) {
    ScopedCS lock(*reinterpret_cast<CRITICAL_SECTION*>(m_cs));
    if (resource->m_next && resource->m_prev) {
        resource->m_next->m_prev = resource->m_prev;
        resource->m_prev->m_next = resource->m_next;
    }
    if (!resource->m_next) {
        m_tail = resource->m_prev;
        if (m_tail) {
            m_tail->m_next = nullptr;
        }
    }
    if (!resource->m_prev) {
        m_head = resource->m_next;
        if (m_head) {
            m_head->m_prev = nullptr;
        }
    }
    resource->m_next = m_released;
    resource->m_prev = nullptr;
    --m_count;
    m_released = resource;
}

Resource* ResourceManager::GetNext(const Resource* resource) const {
    return resource ? resource->m_next : m_head;
}

}  // namespace GE
}  // namespace XG
