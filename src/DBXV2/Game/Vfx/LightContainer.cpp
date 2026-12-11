#include "XG/Heap.h"
#include "Game/Vfx/LightContainer.h"

namespace XG {
namespace Job {

inline Helper::~Helper() {
    Clear();
}

}  // namespace Job

namespace Game {
namespace Vfx {

static_assert(offsetof(LightContainer, m_resource) == 0x20, "LightContainer::m_resource offset");
static_assert(offsetof(LightContainer, m_chunk_size) == 0x28, "LightContainer::m_chunk_size offset");
static_assert(offsetof(LightContainer, m_chunks) == 0x30, "LightContainer::m_chunks offset");
static_assert(offsetof(LightContainer, m_free_pool) == 0x40, "LightContainer::m_free_pool offset");
static_assert(offsetof(LightContainer, m_used_count) == 0x58, "LightContainer::m_used_count offset");
static_assert(offsetof(LightContainer, m_active_list) == 0x60, "LightContainer::m_active_list offset");
static_assert(offsetof(LightContainer, m_monitor) == 0x70, "LightContainer::m_monitor offset");
static_assert(sizeof(Light) == 0x1b0, "Light size");
static_assert(sizeof(LightDesc) == 0x90, "LightDesc padded size");

namespace {
template <typename Result, std::size_t slot>
__forceinline Result callHandle(const Battle::CharacterFileHandle* handle) {
    using Method = Result (*)(const Battle::CharacterFileHandle*);
    const auto* methods = *reinterpret_cast<const Method* const*>(handle);
    return methods[slot](handle);
}
}  // namespace

LightContainer::LightContainer(ResourceContainer* resource)
    : m_resource(resource), m_chunk_size(0), m_used_count(0), m_monitor(0) {
    if (static_cast<int>(resource->m_light_motions.size()) != 0) {
        unsigned int chunk_size = resource->GetPoolSize(3);
        int pool_count = resource->m_pool_count_b > resource->m_pool_count_a
                             ? resource->m_pool_count_b
                             : resource->m_pool_count_a;
        for (unsigned int i = 0; i < static_cast<unsigned int>(pool_count); ++i) {
            Light* chunk = XG_NEW Light[chunk_size];
            if (chunk) {
                m_chunks.push_back(chunk);
            }
        }
        m_free_pool.resize(chunk_size * m_chunks.size());
        std::list<Light*>::iterator it = m_chunks.begin(), end = m_chunks.end();
        for (unsigned int chunk_idx = 0; it != end; ++it, ++chunk_idx) {
            Light* chunk = *it;
            for (unsigned int j = 0; j < chunk_size; ++j) {
                m_free_pool[chunk_idx * chunk_size + j] = &chunk[j];
            }
        }
        m_chunk_size = static_cast<int>(chunk_size);
    }
}

void LightContainer::vf00(const SpawnEntry* entry, const SpawnParams* params, int) {
    MonitorLock lock(m_monitor);
    if (m_used_count < m_free_pool.size()) {
        LightMotionResource& res = m_resource->m_light_motions[entry->m_motion_index];
        LightDesc desc;
        desc.m_unk00 = params->m_unk00;
        desc.m_entry = entry;
        desc.m_unk10 = params->m_unk08;
        desc.m_unk18 = params->m_unk54;
        desc.m_position = params->m_vec10;
        desc.m_vec30 = params->m_vec20;
        desc.m_vec40 = params->m_vec30;
        desc.m_flags = params->m_flags;
        desc.m_vec50 = params->m_vec40;
        desc.m_motion = res.m_motion;
        desc.m_param6c = params->m_param68;
        desc.m_unk70 = params->m_unk70;

        Light* light = m_free_pool[m_used_count++];
        light->Create(&desc);
        m_active_list.push_back(light);

        if (params->m_created) {
            CreatedEffectRef ref;
            ref.effect = light;
            ref.type = 3;
            params->m_created->push_back(ref);
        }
        SetActive(1);
    }
}

void LightContainer::vf01() {
    for (std::list<Light*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        (*it)->Update();
    }
}

void LightContainer::vf02(void* arg) {
    for (std::list<Light*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        (*it)->vf02(arg);
    }
}

void LightContainer::vf03(void* a, int b, int c) {
    MonitorLock lock(m_monitor);
    for (std::list<Light*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        (*it)->vf04(a, b, c);
    }
}

void LightContainer::vf04(void* owner, int id) {
    MonitorLock lock(m_monitor);
    for (std::list<Light*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ) {
        Light* light = *it;
        if (light->vf23() == owner && light->m_id88 == id) {
            light->vf00();
            it = m_active_list.erase(it);
            m_free_pool[--m_used_count] = light;
        } else {
            ++it;
        }
    }
}

void LightContainer::vf05() {
    MonitorLock lock(m_monitor);
    for (std::list<Light*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        (*it)->vf00();
    }
    m_active_list.clear();
    std::list<Light*>::iterator it = m_chunks.begin(), end = m_chunks.end();
    for (int chunk_idx = 0; it != end; ++it, ++chunk_idx) {
        Light* chunk = *it;
        for (int j = 0; j < m_chunk_size; ++j) {
            m_free_pool[chunk_idx * m_chunk_size + j] = &chunk[j];
        }
    }
    m_used_count = 0;
}

void LightContainer::vf06(void* owner) {
    MonitorLock lock(m_monitor);
    for (std::list<Light*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        Light* light = *it;
        if (light->vf23() == owner) {
            light->vf00();
        }
    }
}

void LightContainer::vf07(void* owner, int value) {
    MonitorLock lock(m_monitor);
    for (std::list<Light*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        Light* light = *it;
        if (!owner || light->vf23() == owner) {
            light->vf05(value);
        }
    }
}

void LightContainer::vf08(void* owner, int value) {
    MonitorLock lock(m_monitor);
    for (std::list<Light*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        Light* light = *it;
        if (!owner || light->vf23() == owner) {
            light->vf06(value);
        }
    }
}

void LightContainer::vf09(void* owner, int value) {
    MonitorLock lock(m_monitor);
    for (std::list<Light*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        Light* light = *it;
        if (!owner || light->vf23() == owner) {
            light->vf07(value);
        }
    }
}

void LightContainer::vf10(void* owner, int value) {
    MonitorLock lock(m_monitor);
    for (std::list<Light*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        Light* light = *it;
        if (!owner || light->vf23() == owner) {
            light->vf08(value);
        }
    }
}

void LightContainer::vf19(Job::QueuePrefix* q1, Job::QueuePrefix* q2, void* arg) {
    Clear();
    RegisterJob(q1, this, reinterpret_cast<void (LightContainer::*)(Job::HandlePrefix*)>(&LightContainer::vf01), nullptr);
    RegisterJob(q2, this, &LightContainer::JobCleanup, nullptr);
    for (std::list<Light*>::iterator it = m_chunks.begin(), end = m_chunks.end(); it != end; ++it) {
        Light* p = *it;
        for (int j = 0; j < m_chunk_size; ++j, ++p) {
            p->vf20(q1, arg);
        }
    }
}

void LightContainer::vf20(ResourceContainer* resource) {
    if (m_resource == resource && static_cast<int>(m_resource->m_light_motions.size()) != 0) {
        unsigned int chunk_size = m_resource->GetPoolSize(3);
        int pool_count = resource->m_pool_count_b > resource->m_pool_count_a
                             ? resource->m_pool_count_b
                             : resource->m_pool_count_a;
        if (static_cast<int>(chunk_size) == m_chunk_size) {
            size_t old_count = m_chunks.size();
            if (old_count < static_cast<unsigned int>(pool_count)) {
                for (size_t i = old_count; i < static_cast<unsigned int>(pool_count); ++i) {
                    Light* chunk = XG_NEW Light[m_chunk_size];
                    if (chunk) {
                        m_chunks.push_back(chunk);
                    }
                }
                m_free_pool.resize(m_chunk_size * m_chunks.size());
                std::list<Light*>::iterator it = m_chunks.begin();
                std::list<Light*>::iterator end = m_chunks.end();
                for (size_t k = 0; k < old_count; ++k) {
                    ++it;
                }
                for (size_t idx = old_count; it != end; ++it, ++idx) {
                    Light* chunk = *it;
                    for (int j = 0; j < m_chunk_size; ++j) {
                        m_free_pool[idx * m_chunk_size + j] = &chunk[j];
                    }
                }
            }
        }
    }
}

void LightContainer::vf22(int a, int b) {
    for (std::list<Light*>::iterator it = m_chunks.begin(), end = m_chunks.end(); it != end; ++it) {
        Light* p = *it;
        for (int j = 0; j < m_chunk_size; ++j, ++p) {
            p->vf18(a, b);
        }
    }
}

void LightContainer::JobCleanup(Job::HandlePrefix*) {
    MonitorLock lock(m_monitor);
    for (std::list<Light*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ) {
        Light* light = *it;
        if (!light->IsActive()) {
            light->vf00();
            it = m_active_list.erase(it);
            m_free_pool[--m_used_count] = light;
        } else {
            ++it;
        }
    }
    SetActive(m_active_list.size() > 0 ? 1 : 0);
}

LightMotionResource::~LightMotionResource() {
    if (m_motion) {
        m_motion->Uninstantiate();
        m_motion = nullptr;
    }
    if (m_file) {
        Common::ReleaseFile(m_file);
        m_file = nullptr;
    }
}

Eva::EmResult LightMotionResource::Create(const Eva::EMA_HEADER* header) {
    if (!header && m_file) {
        header = callHandle<const Eva::EMA_HEADER*, 4>(m_file);
    }
    m_motion = Eva::EmMotion::Instantiate(nullptr, -1, nullptr, static_cast<Eva::EMA_MOTIONTYPE>(-1));
    return m_motion->Create(header);
}

void LightMotionResource::Release() {
    if (m_motion) {
        m_motion->Uninstantiate();
        m_motion = nullptr;
    }
    if (m_file) {
        Common::ReleaseFile(m_file);
        m_file = nullptr;
    }
}

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
