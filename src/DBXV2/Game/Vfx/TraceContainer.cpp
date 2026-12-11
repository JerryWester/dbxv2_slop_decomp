#include "XG/Heap.h"
#include "Eva/IEmTraceEngine.h"
#include "Game/Vfx/TraceContainer.h"

namespace XG {
namespace Job {

inline Helper::~Helper() {
    Clear();
}

}  // namespace Job

namespace Game {
namespace Vfx {

static_assert(offsetof(TraceContainer, m_resource) == 0x20, "TraceContainer::m_resource offset");
static_assert(offsetof(TraceContainer, m_engine) == 0x28, "TraceContainer::m_engine offset");
static_assert(offsetof(TraceContainer, m_chunk_size) == 0x30, "TraceContainer::m_chunk_size offset");
static_assert(offsetof(TraceContainer, m_chunks) == 0x38, "TraceContainer::m_chunks offset");
static_assert(offsetof(TraceContainer, m_free_pool) == 0x48, "TraceContainer::m_free_pool offset");
static_assert(offsetof(TraceContainer, m_used_count) == 0x60, "TraceContainer::m_used_count offset");
static_assert(offsetof(TraceContainer, m_active_list) == 0x68, "TraceContainer::m_active_list offset");
static_assert(offsetof(TraceContainer, m_random) == 0x78, "TraceContainer::m_random offset");
static_assert(offsetof(TraceContainer, m_monitor) == 0x88, "TraceContainer::m_monitor offset");
static_assert(sizeof(Trace) == 0x1c0, "Trace size");
static_assert(sizeof(TraceResource) == 0x20, "TraceResource size");

namespace {

template <typename Result, std::size_t slot>
__forceinline Result callHandle(const Battle::CharacterFileHandle* handle) {
    using Method = Result (*)(const Battle::CharacterFileHandle*);
    const auto* methods = *reinterpret_cast<const Method* const*>(handle);
    return methods[slot](handle);
}

struct alignas(16) TraceInitDesc {
    TraceInitDesc()
        : m_vec50(Eva::EmMathConst::vOne),
          m_unk64(0),
          m_unk68(-1),
          m_param6c(0),
          m_unk70(nullptr),
          m_engine(nullptr),
          m_trace(nullptr),
          m_material(nullptr),
          m_texture(nullptr) {}

    unsigned int m_unk00;                      // 0x00
    unsigned int m_pad04;                      // 0x04
    const SpawnEntry* m_entry;                 // 0x08
    void* m_unk10;                             // 0x10
    float m_unk18;                             // 0x18
    unsigned int m_pad1c;                      // 0x1c
    Eva::EmVector m_position;                  // 0x20
    Eva::EmVector m_vec30;                     // 0x30
    Eva::EmVector m_vec40;                     // 0x40
    Eva::EmVector m_vec50;                     // 0x50
    unsigned short m_flags;                    // 0x60
    unsigned short m_pad62;                    // 0x62
    unsigned int m_unk64;                      // 0x64
    int m_unk68;                               // 0x68
    unsigned int m_param6c;                    // 0x6c
    void* m_unk70;                             // 0x70
    void* m_pad78;                             // 0x78
    Eva::IEmTraceEngine* m_engine;             // 0x80
    Eva::TraceObject* m_trace;                 // 0x88
    Eva::EmMaterialContainer* m_material;      // 0x90
    Eva::EmTextureContainer* m_texture;        // 0x98
};

static_assert(sizeof(TraceInitDesc) == 0xa0, "TraceInitDesc size");

}  // namespace

TraceContainer::TraceContainer(ResourceContainer* resource)
    : m_resource(resource), m_engine(nullptr), m_chunk_size(0), m_used_count(0), m_monitor(0) {
    if (static_cast<int>(resource->m_traces.size()) != 0) {
        unsigned int chunk_size = resource->GetPoolSize(2);
        int pool_count = resource->m_pool_count_b > resource->m_pool_count_a
                             ? resource->m_pool_count_b
                             : resource->m_pool_count_a;
        m_engine = Eva::IEmTraceEngine::GetInstance();
        for (unsigned int i = 0; i < static_cast<unsigned int>(pool_count); ++i) {
            Trace* chunk = XG_NEW Trace[chunk_size];
            if (chunk) {
                m_chunks.push_back(chunk);
            }
        }
        m_free_pool.resize(chunk_size * m_chunks.size());
        std::list<Trace*>::iterator it = m_chunks.begin();
        for (unsigned int chunk_idx = 0; it != m_chunks.end(); ++it, ++chunk_idx) {
            Trace* chunk = *it;
            for (unsigned int j = 0; j < chunk_size; ++j) {
                m_free_pool[chunk_idx * chunk_size + j] = &chunk[j];
            }
        }
        m_chunk_size = static_cast<int>(chunk_size);
    }
}

void TraceContainer::vf00(const SpawnEntry* entry, const SpawnParams* params, int) {
    MonitorLock lock(m_monitor);
    if (params->m_unk08 == nullptr) {
        return;
    }
    if (m_used_count >= m_free_pool.size()) {
        return;
    }
    const TraceResource& res = m_resource->m_traces[entry->m_motion_index];
    Eva::TraceObject* obj = m_engine->CreateTrace(res.m_data, res.m_material, params->m_unk08, 1.0f, 0);
    if (obj == nullptr) {
        return;
    }

    TraceInitDesc desc;
    desc.m_unk00 = params->m_unk00;
    desc.m_entry = entry;
    desc.m_unk10 = params->m_unk08;
    desc.m_unk18 = params->m_unk54;
    desc.m_position = params->m_vec10;
    desc.m_vec30 = params->m_vec20;
    desc.m_vec40 = params->m_vec30;
    desc.m_flags = params->m_flags;
    if (entry->m_flags20 & 0x40) {
        float rx = entry->m_rot_x_min;
        desc.m_vec40.x = m_random.GetFlt() * (entry->m_rot_x_max - rx) + rx;
        float ry = entry->m_rot_y_min;
        desc.m_vec40.y = m_random.GetFlt() * (entry->m_rot_y_max - ry) + ry;
        float rz = entry->m_rot_z_min;
        desc.m_vec40.z = m_random.GetFlt() * (entry->m_rot_z_max - rz) + rz;
    }
    float s = m_random.GetFlt() * (entry->m_scale_max - entry->m_scale_min) + entry->m_scale_min;
    const Eva::EmVector& vOne = Eva::EmMathConst::vOne;
    __m128 one = _mm_mul_ps(vOne.v, _mm_set1_ps(s));
    desc.m_vec50.v = _mm_mul_ps(params->m_vec40.v, one);
    desc.m_trace = obj;
    desc.m_engine = m_engine;
    desc.m_material = res.m_material;
    desc.m_texture = res.m_texture;
    desc.m_unk70 = params->m_unk70;

    Trace* trace = m_free_pool[m_used_count++];
    trace->Create(reinterpret_cast<const TraceDesc*>(&desc));
    m_active_list.push_back(trace);

    if (params->m_created) {
        CreatedEffectRef ref;
        ref.effect = trace;
        ref.type = 2;
        params->m_created->push_back(ref);
    }
    SetActive(1);
}

void TraceContainer::vf01() {
    for (std::list<Trace*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        (*it)->Update();
    }
}

void TraceContainer::vf02(void* arg) {
    for (std::list<Trace*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        (*it)->vf02(arg);
    }
}

void TraceContainer::vf03(void* a, int b, int c) {
    MonitorLock lock(m_monitor);
    for (std::list<Trace*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        (*it)->vf04(a, b, c);
    }
}

void TraceContainer::vf04(void* owner, int id) {
    MonitorLock lock(m_monitor);
    for (std::list<Trace*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ) {
        Trace* trace = *it;
        if (trace->vf23() == owner && trace->m_id88 == id) {
            trace->vf00();
            it = m_active_list.erase(it);
            m_free_pool[--m_used_count] = trace;
        } else {
            ++it;
        }
    }
}

void TraceContainer::vf05() {
    MonitorLock lock(m_monitor);
    for (std::list<Trace*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        (*it)->vf00();
    }
    m_active_list.clear();
    std::list<Trace*>::iterator it = m_chunks.begin(), end = m_chunks.end();
    for (int chunk_idx = 0; it != end; ++it, ++chunk_idx) {
        Trace* chunk = *it;
        for (int j = 0; j < m_chunk_size; ++j) {
            m_free_pool[chunk_idx * m_chunk_size + j] = &chunk[j];
        }
    }
    m_used_count = 0;
}

void TraceContainer::vf06(void* owner) {
    MonitorLock lock(m_monitor);
    for (std::list<Trace*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        Trace* trace = *it;
        if (trace->vf23() == owner) {
            trace->vf00();
        }
    }
}

void TraceContainer::vf07(void* owner, int value) {
    MonitorLock lock(m_monitor);
    for (std::list<Trace*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        Trace* trace = *it;
        if (!owner || trace->vf23() == owner) {
            trace->vf05(value);
        }
    }
}

void TraceContainer::vf08(void* owner, int value) {
    MonitorLock lock(m_monitor);
    for (std::list<Trace*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        Trace* trace = *it;
        if (!owner || trace->vf23() == owner) {
            trace->vf06(value);
        }
    }
}

void TraceContainer::vf09(void* owner, int value) {
    MonitorLock lock(m_monitor);
    for (std::list<Trace*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        Trace* trace = *it;
        if (!owner || trace->vf23() == owner) {
            trace->vf07(value);
        }
    }
}

void TraceContainer::vf10(void* owner, int value) {
    MonitorLock lock(m_monitor);
    for (std::list<Trace*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        Trace* trace = *it;
        if (!owner || trace->vf23() == owner) {
            trace->vf08(value);
        }
    }
}

void TraceContainer::vf11(int a, unsigned short b, void* owner, int c) {
    MonitorLock lock(m_monitor);
    for (std::list<Trace*>::iterator it = m_active_list.begin(); it != m_active_list.end(); ++it) {
        Trace* trace = *it;
        if (!owner || trace->vf23() == owner) {
            trace->vf09(a, b, c);
        }
    }
}

void TraceContainer::vf12(void* owner) {
    MonitorLock lock(m_monitor);
    for (std::list<Trace*>::iterator it = m_active_list.begin(); it != m_active_list.end(); ++it) {
        Trace* trace = *it;
        if (!owner || trace->vf23() == owner) {
            trace->vf10();
        }
    }
}

int TraceContainer::vf17(void* owner, int id) {
    MonitorLock lock(m_monitor);
    for (std::list<Trace*>::iterator it = m_active_list.begin(); it != m_active_list.end(); ++it) {
        Trace* trace = *it;
        if (trace != nullptr && trace->vf23() == owner && trace->m_id88 == id) {
            return 1;
        }
    }
    return 0;
}

int TraceContainer::vf18() {
    MonitorLock lock(m_monitor);
    for (std::list<Trace*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        Trace* trace = *it;
        if (trace != nullptr) {
            Eva::EmVector v0 = trace->m_vecB0;
            const Eva::EmVector& w = Eva::EmMathConst::vW;
            if (v0.x == w.x && v0.y == w.y && v0.z == w.z && v0.w == w.w) {
                Eva::EmVector v1 = trace->m_vec140;
                const Eva::EmVector& y = Eva::EmMathConst::vY;
                if (v1.x == y.x && v1.y == y.y && v1.z == y.z && v1.w == y.w) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

void TraceContainer::vf19(Job::QueuePrefix* q1, Job::QueuePrefix* q2, void* arg) {
    Clear();
    Job::Functor<TraceContainer>::Callback cb = &TraceContainer::JobCleanup;
    Job::HandlePrefix* job = q2->Submit(XG_NEW Job::Functor<TraceContainer>(this, cb), nullptr);
    if (job != nullptr) {
        m_jobs.push_back(job);
    }
    for (std::list<Trace*>::iterator it = m_chunks.begin(), end = m_chunks.end(); it != end; ++it) {
        Trace* p = *it;
        for (int i = 0; i < m_chunk_size; ++i, ++p) {
            p->vf20(q1, arg);
        }
    }
}

void TraceContainer::vf20(ResourceContainer* resource) {
    if (m_resource != resource) {
        return;
    }
    if (static_cast<int>(m_resource->m_traces.size()) == 0) {
        return;
    }
    unsigned int chunk_size = m_resource->GetPoolSize(2);
    int pool_count = resource->m_pool_count_b > resource->m_pool_count_a
                         ? resource->m_pool_count_b
                         : resource->m_pool_count_a;
    if (static_cast<int>(chunk_size) != m_chunk_size) {
        return;
    }
    std::size_t old_count = m_chunks.size();
    if (old_count >= static_cast<unsigned int>(pool_count)) {
        return;
    }
    for (std::size_t i = old_count; i < static_cast<unsigned int>(pool_count); ++i) {
        Trace* chunk = XG_NEW Trace[m_chunk_size];
        if (chunk) {
            m_chunks.push_back(chunk);
        }
    }
    m_free_pool.resize(static_cast<std::size_t>(m_chunk_size) * m_chunks.size());
    std::list<Trace*>::iterator it = m_chunks.begin(), end = m_chunks.end();
    for (std::size_t i = 0; i < old_count; ++i) {
        ++it;
    }
    for (std::size_t chunk_idx = old_count; it != end; ++it, ++chunk_idx) {
        Trace* chunk = *it;
        for (int j = 0; j < m_chunk_size; ++j) {
            m_free_pool[chunk_idx * m_chunk_size + j] = &chunk[j];
        }
    }
}

void TraceContainer::vf21(int value) {
    for (std::list<Trace*>::iterator it = m_chunks.begin(); it != m_chunks.end(); ++it) {
        Trace* p = *it;
        for (int i = 0; i < m_chunk_size; ++i, ++p) {
            p->vf17(value);
        }
    }
}

void TraceContainer::vf22(int a, int b) {
    for (std::list<Trace*>::iterator it = m_chunks.begin(), end = m_chunks.end(); it != end; ++it) {
        Trace* p = *it;
        for (int i = 0; i < m_chunk_size; ++i, ++p) {
            p->vf18(static_cast<unsigned int>(a), b);
        }
    }
}

void TraceContainer::JobCleanup(Job::HandlePrefix*) {
    MonitorLock lock(m_monitor);
    for (std::list<Trace*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ) {
        Trace* trace = *it;
        if (!trace->IsActive()) {
            trace->vf00();
            it = m_active_list.erase(it);
            m_free_pool[--m_used_count] = trace;
        } else {
            ++it;
        }
    }
    SetActive(m_active_list.size() > 0 ? 1 : 0);
}

TraceResource::~TraceResource() {
    Eva::IEmTraceEngine* engine = Eva::IEmTraceEngine::GetInstance();
    if (engine != nullptr && m_data != nullptr) {
        engine->UnregisterResource(m_material, m_data);
    }
    m_texture = nullptr;
    m_material = nullptr;
    m_data = nullptr;
    if (m_file != nullptr) {
        Common::ReleaseFile(m_file);
        m_file = nullptr;
    }
}

void TraceResource::Init(Eva::EmMaterialContainer* material, Eva::EmTextureContainer* texture, const void* data) {
    if (data != nullptr) {
        m_data = data;
    } else if (m_file != nullptr) {
        m_data = callHandle<const void*, 4>(m_file);
    }
    m_material = material;
    m_texture = texture;
    Eva::IEmTraceEngine* engine = Eva::IEmTraceEngine::GetInstance();
    if (engine != nullptr && m_data != nullptr) {
        engine->RegisterResource(1, m_material, m_data);
    }
}

void TraceResource::Release() {
    Eva::IEmTraceEngine* engine = Eva::IEmTraceEngine::GetInstance();
    if (engine != nullptr && m_data != nullptr) {
        engine->UnregisterResource(m_material, m_data);
    }
    m_texture = nullptr;
    m_material = nullptr;
    m_data = nullptr;
    if (m_file != nullptr) {
        Common::ReleaseFile(m_file);
        m_file = nullptr;
    }
}

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
