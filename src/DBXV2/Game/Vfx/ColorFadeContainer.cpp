#include "XG/Heap.h"
#include "Eva/IEmColorFadeEngine.h"
#include "Game/Vfx/ColorFadeContainer.h"

namespace XG {
namespace Job {

inline Helper::~Helper() {
    Clear();
}

}  // namespace Job

namespace Game {
namespace Vfx {

static_assert(offsetof(ColorFadeContainer, m_resource) == 0x20, "ColorFadeContainer::m_resource offset");
static_assert(offsetof(ColorFadeContainer, m_chunk_size) == 0x28, "ColorFadeContainer::m_chunk_size offset");
static_assert(offsetof(ColorFadeContainer, m_chunks) == 0x30, "ColorFadeContainer::m_chunks offset");
static_assert(offsetof(ColorFadeContainer, m_free_pool) == 0x40, "ColorFadeContainer::m_free_pool offset");
static_assert(offsetof(ColorFadeContainer, m_used_count) == 0x58, "ColorFadeContainer::m_used_count offset");
static_assert(offsetof(ColorFadeContainer, m_active_list) == 0x60, "ColorFadeContainer::m_active_list offset");
static_assert(offsetof(ColorFadeContainer, m_monitor) == 0x70, "ColorFadeContainer::m_monitor offset");
static_assert(sizeof(ColorFade) == 0x1b0, "ColorFade size");
static_assert(sizeof(ColorFadeResource) == 0x10, "ColorFadeResource size");

namespace {

template <typename Result, std::size_t slot>
__forceinline Result callHandle(const Battle::CharacterFileHandle* handle) {
    using Method = Result (*)(const Battle::CharacterFileHandle*);
    const auto* methods = *reinterpret_cast<const Method* const*>(handle);
    return methods[slot](handle);
}

struct ColorFadeOwnerPrefix {
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual int IsValid() = 0;                         // [4] +0x20
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual void vf14() = 0;
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual Eva::IEmColorFadeEngine* GetEngine() = 0;  // [17] +0x88
};

struct alignas(16) ColorFadeInitDesc {
    ColorFadeInitDesc()
        : m_unk00(0xffffffffu),
          m_entry(nullptr),
          m_unk10(nullptr),
          m_unk18(0.0f),
          m_position(Eva::EmMathConst::vW),
          m_vec30(Eva::EmMathConst::vY),
          m_vec40(Eva::EmMathConst::vW),
          m_vec50(Eva::EmMathConst::vOne),
          m_unk64(0),
          m_unk68(-1),
          m_param6c(0) {}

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
    Eva::IEmColorFadeEngine* m_engine;         // 0x80
    Eva::ColorFadeEffect* m_effect;            // 0x88
};

static_assert(sizeof(ColorFadeInitDesc) == 0x90, "ColorFadeInitDesc size");

}  // namespace

ColorFadeContainer::ColorFadeContainer(ResourceContainer* resource)
    : m_resource(resource), m_chunk_size(0), m_used_count(0), m_monitor(0) {
    if (static_cast<int>(resource->m_color_fades.size()) != 0) {
        unsigned int chunk_size = resource->GetPoolSize(4);
        int pool_count = resource->m_pool_count_b > resource->m_pool_count_a
                             ? resource->m_pool_count_b
                             : resource->m_pool_count_a;
        unsigned int count = static_cast<unsigned int>(pool_count);
        for (unsigned int i = 0; i < count; ++i) {
            ColorFade* chunk = XG_NEW ColorFade[chunk_size];
            if (chunk) {
                m_chunks.push_back(chunk);
            }
        }
        m_free_pool.resize(chunk_size * m_chunks.size());
        std::list<ColorFade*>::iterator it = m_chunks.begin();
        for (unsigned int chunk_idx = 0; it != m_chunks.end(); ++it, ++chunk_idx) {
            ColorFade* chunk = *it;
            for (unsigned int j = 0; j < chunk_size; ++j) {
                m_free_pool[chunk_idx * chunk_size + j] = &chunk[j];
            }
        }
        m_chunk_size = static_cast<int>(chunk_size);
    }
}

void ColorFadeContainer::vf00(const SpawnEntry* entry, const SpawnParams* params, int) {
    MonitorLock lock(m_monitor);
    ColorFadeOwnerPrefix* owner = static_cast<ColorFadeOwnerPrefix*>(params->m_unk08);
    if (owner == nullptr) {
        return;
    }
    if (m_used_count >= m_free_pool.size()) {
        return;
    }
    if (owner->IsValid() == 0) {
        return;
    }
    Eva::IEmColorFadeEngine* engine = static_cast<ColorFadeOwnerPrefix*>(params->m_unk08)->GetEngine();
    if (engine == nullptr) {
        return;
    }
    const ColorFadeResource& res = m_resource->m_color_fades[entry->m_motion_index];
    Eva::ColorFadeEffect* effect = engine->CreateEffect(res.m_data);
    if (effect == nullptr) {
        return;
    }

    ColorFadeInitDesc desc;
    desc.m_unk00 = params->m_unk00;
    desc.m_entry = entry;
    desc.m_unk10 = params->m_unk08;
    desc.m_unk18 = params->m_unk54;
    desc.m_position = params->m_vec10;
    desc.m_vec30 = params->m_vec20;
    desc.m_vec40 = params->m_vec30;
    desc.m_flags = params->m_flags;
    desc.m_effect = effect;
    desc.m_engine = engine;
    desc.m_unk70 = params->m_unk70;

    ColorFade* cf = m_free_pool[m_used_count++];
    cf->Create(reinterpret_cast<const ColorFadeDesc*>(&desc));
    m_active_list.push_back(cf);

    if (params->m_created) {
        CreatedEffectRef ref;
        ref.effect = cf;
        ref.type = 4;
        params->m_created->push_back(ref);
    }
    SetActive(1);
}

void ColorFadeContainer::vf01() {
    for (std::list<ColorFade*>::iterator it = m_active_list.begin(); it != m_active_list.end(); ++it) {
        (*it)->Update();
    }
}

void ColorFadeContainer::vf03(void* a, int b, int c) {
    MonitorLock lock(m_monitor);
    for (std::list<ColorFade*>::iterator it = m_active_list.begin(); it != m_active_list.end(); ++it) {
        (*it)->vf04(a, b, c);
    }
}

void ColorFadeContainer::vf04(void* owner, int id) {
    MonitorLock lock(m_monitor);
    for (std::list<ColorFade*>::iterator it = m_active_list.begin(); it != m_active_list.end(); ) {
        ColorFade* cf = *it;
        if (cf->vf23() == owner && cf->m_id88 == id) {
            cf->vf00();
            it = m_active_list.erase(it);
            m_free_pool[--m_used_count] = cf;
        } else {
            ++it;
        }
    }
}

void ColorFadeContainer::RemoveByOwner(void* owner) {
    MonitorLock lock(m_monitor);
    for (std::list<ColorFade*>::iterator it = m_active_list.begin(); it != m_active_list.end(); ) {
        ColorFade* cf = *it;
        if (cf->vf23() == owner) {
            cf->vf00();
            it = m_active_list.erase(it);
            m_free_pool[--m_used_count] = cf;
        } else {
            ++it;
        }
    }
}

void ColorFadeContainer::vf05() {
    MonitorLock lock(m_monitor);
    for (std::list<ColorFade*>::iterator it = m_active_list.begin(); it != m_active_list.end(); ++it) {
        (*it)->vf00();
    }
    m_active_list.clear();
    std::list<ColorFade*>::iterator it = m_chunks.begin();
    for (int chunk_idx = 0; it != m_chunks.end(); ++it, ++chunk_idx) {
        ColorFade* chunk = *it;
        for (int j = 0; j < m_chunk_size; ++j) {
            m_free_pool[chunk_idx * m_chunk_size + j] = &chunk[j];
        }
    }
    m_used_count = 0;
}

void ColorFadeContainer::vf07(void* owner, int value) {
    MonitorLock lock(m_monitor);
    for (std::list<ColorFade*>::iterator it = m_active_list.begin(); it != m_active_list.end(); ++it) {
        ColorFade* cf = *it;
        if (!owner || cf->vf23() == owner) {
            cf->vf05(value);
        }
    }
}

void ColorFadeContainer::vf08(void* owner, int value) {
    MonitorLock lock(m_monitor);
    for (std::list<ColorFade*>::iterator it = m_active_list.begin(); it != m_active_list.end(); ++it) {
        ColorFade* cf = *it;
        if (!owner || cf->vf23() == owner) {
            cf->vf06(value);
        }
    }
}

void ColorFadeContainer::vf09(void* owner, int value) {
    MonitorLock lock(m_monitor);
    for (std::list<ColorFade*>::iterator it = m_active_list.begin(); it != m_active_list.end(); ++it) {
        ColorFade* cf = *it;
        if (!owner || cf->vf23() == owner) {
            cf->vf07(value);
        }
    }
}

void ColorFadeContainer::vf10(void* owner, int value) {
    MonitorLock lock(m_monitor);
    for (std::list<ColorFade*>::iterator it = m_active_list.begin(); it != m_active_list.end(); ++it) {
        ColorFade* cf = *it;
        if (!owner || cf->vf23() == owner) {
            cf->vf08(value);
        }
    }
}

void ColorFadeContainer::vf11(int a, unsigned short b, void* owner, int c) {
    MonitorLock lock(m_monitor);
    for (std::list<ColorFade*>::iterator it = m_active_list.begin(); it != m_active_list.end(); ++it) {
        ColorFade* cf = *it;
        if (!owner || cf->vf23() == owner) {
            cf->vf09(a, b, c);
        }
    }
}

void ColorFadeContainer::vf12(void* owner) {
    MonitorLock lock(m_monitor);
    for (std::list<ColorFade*>::iterator it = m_active_list.begin(); it != m_active_list.end(); ++it) {
        ColorFade* cf = *it;
        if (!owner || cf->vf23() == owner) {
            cf->vf10();
        }
    }
}

int ColorFadeContainer::vf17(void* owner, int id) {
    MonitorLock lock(m_monitor);
    for (std::list<ColorFade*>::iterator it = m_active_list.begin(); it != m_active_list.end(); ++it) {
        ColorFade* cf = *it;
        if (cf != nullptr && cf->vf23() == owner && cf->m_id88 == id) {
            return 1;
        }
    }
    return 0;
}

int ColorFadeContainer::vf18() {
    MonitorLock lock(m_monitor);
    for (std::list<ColorFade*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        ColorFade* cf = *it;
        if (cf != nullptr) {
            Eva::EmVector v0 = cf->m_vecB0;
            const Eva::EmVector& w = Eva::EmMathConst::vW;
            if (v0.x == w.x && v0.y == w.y && v0.z == w.z && v0.w == w.w) {
                Eva::EmVector v1 = cf->m_vec140;
                const Eva::EmVector& y = Eva::EmMathConst::vY;
                if (v1.x == y.x && v1.y == y.y && v1.z == y.z && v1.w == y.w) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

void ColorFadeContainer::vf19(Job::QueuePrefix* q1, Job::QueuePrefix* q2, void* arg) {
    Clear();
    Job::Functor<ColorFadeContainer>::Callback cb = &ColorFadeContainer::JobCleanup;
    Job::HandlePrefix* job = q2->Submit(XG_NEW Job::Functor<ColorFadeContainer>(this, cb), nullptr);
    if (job != nullptr) {
        m_jobs.push_back(job);
    }
    for (std::list<ColorFade*>::iterator it = m_chunks.begin(); it != m_chunks.end(); ++it) {
        ColorFade* p = *it;
        for (int i = 0; i < m_chunk_size; ++i, ++p) {
            p->vf20(q1, arg);
        }
    }
}

void ColorFadeContainer::vf20(ResourceContainer* resource) {
    if (m_resource != resource) {
        return;
    }
    if (static_cast<int>(resource->m_color_fades.size()) == 0) {
        return;
    }
    unsigned int chunk_size = resource->GetPoolSize(4);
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
        ColorFade* chunk = XG_NEW ColorFade[m_chunk_size];
        if (chunk) {
            m_chunks.push_back(chunk);
        }
    }
    m_free_pool.resize(static_cast<std::size_t>(m_chunk_size) * m_chunks.size());
    std::list<ColorFade*>::iterator it = m_chunks.begin();
    for (std::size_t i = 0; i < old_count; ++i) {
        ++it;
    }
    for (std::size_t chunk_idx = old_count; it != m_chunks.end(); ++it, ++chunk_idx) {
        ColorFade* chunk = *it;
        for (int j = 0; j < m_chunk_size; ++j) {
            m_free_pool[chunk_idx * m_chunk_size + j] = &chunk[j];
        }
    }
}

void ColorFadeContainer::vf21(int value) {
    for (std::list<ColorFade*>::iterator it = m_chunks.begin(); it != m_chunks.end(); ++it) {
        ColorFade* p = *it;
        for (int i = 0; i < m_chunk_size; ++i, ++p) {
            p->vf17(value);
        }
    }
}

void ColorFadeContainer::vf22(int a, int b) {
    for (std::list<ColorFade*>::iterator it = m_chunks.begin(); it != m_chunks.end(); ++it) {
        ColorFade* p = *it;
        for (int i = 0; i < m_chunk_size; ++i, ++p) {
            p->vf18(static_cast<unsigned int>(a), b);
        }
    }
}

void ColorFadeContainer::JobCleanup(Job::HandlePrefix*) {
    MonitorLock lock(m_monitor);
    for (std::list<ColorFade*>::iterator it = m_active_list.begin(); it != m_active_list.end(); ) {
        ColorFade* cf = *it;
        if (!cf->IsActive()) {
            cf->vf00();
            it = m_active_list.erase(it);
            m_free_pool[--m_used_count] = cf;
        } else {
            ++it;
        }
    }
    SetActive(m_active_list.size() > 0 ? 1 : 0);
}

ColorFadeResource::~ColorFadeResource() {
    m_data = nullptr;
    if (m_file != nullptr) {
        Common::ReleaseFile(m_file);
        m_file = nullptr;
    }
}

void ColorFadeResource::Init(const Eva::ColorFadeEffectDescription* data) {
    if (data != nullptr) {
        m_data = data;
        return;
    }
    if (m_file != nullptr) {
        m_data = callHandle<const Eva::ColorFadeEffectDescription*, 4>(m_file);
    }
}

int ColorFadeResource::IsReady() const {
    if (m_file != nullptr) {
        return callHandle<int, 1>(m_file);
    }
    return 1;
}

void ColorFadeResource::Request(const char* path) {
    m_file = Common::RequestFile(path, 1, 0x80);
}

void ColorFadeResource::Release() {
    m_data = nullptr;
    if (m_file != nullptr) {
        Common::ReleaseFile(m_file);
        m_file = nullptr;
    }
}

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
