#include <cstring>
#include "XG/Heap.h"
#include "Game/Vfx/ParticleContainer.h"
#include "Eva/EmDrawContext.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Common/LightingInterface.h"
#include "Game/Common/Scene.h"

namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::Scene>;
extern template class RENDERPASS_API Singleton<Game::Common::LightingInterface>;

namespace Job {

inline Helper::~Helper() {
    Clear();
}

}  // namespace Job

namespace Game {
namespace Vfx {

static_assert(offsetof(ParticleContainer, m_resource) == 0x20, "ParticleContainer::m_resource offset");
static_assert(offsetof(ParticleContainer, m_engine) == 0x28, "ParticleContainer::m_engine offset");
static_assert(offsetof(ParticleContainer, m_pool) == 0x30, "ParticleContainer::m_pool offset");
static_assert(offsetof(ParticleContainer, m_free_pool) == 0x38, "ParticleContainer::m_free_pool offset");
static_assert(offsetof(ParticleContainer, m_used_count) == 0x50, "ParticleContainer::m_used_count offset");
static_assert(offsetof(ParticleContainer, m_active_list) == 0x58, "ParticleContainer::m_active_list offset");
static_assert(offsetof(ParticleContainer, m_random) == 0x68, "ParticleContainer::m_random offset");
static_assert(offsetof(ParticleContainer, m_last_group) == 0x78, "ParticleContainer::m_last_group offset");
static_assert(offsetof(ParticleContainer, m_monitor) == 0x80, "ParticleContainer::m_monitor offset");
static_assert(sizeof(Particle) == 0x1b0, "Particle size");
static_assert(sizeof(ParticleResource) == 0x20, "ParticleResource size");
static_assert(sizeof(Eva::ParticleDebugConfig) == 0x38, "ParticleDebugConfig size");

struct GlobalBattle1415681C0 {
    int IsBattleScaleEnabled();  // sub_140156360
    int IsParticleDrawAllowed() const { return (~(m_flags24 >> 13)) & 1u; }

    unsigned char m_pad00[0x24];
    unsigned int m_flags24;      // 0x24
};

struct GlobalPause1415681E0Sub90 {
    int GetResult();             // 0x140046ee0
};

struct GlobalPause1415681E0Sub18 {
    unsigned char m_pad00[0x90];
    GlobalPause1415681E0Sub90* m_unk90;  // 0x90
};

struct GlobalPause1415681E0 {
    int GetFlag();               // 0x1400431a0
    GlobalPause1415681E0Sub90* GetSub90() const {
        if (m_unk18 == nullptr) {
            return nullptr;
        }
        return m_unk18->m_unk90;
    }

    unsigned char m_pad00[0x18];
    GlobalPause1415681E0Sub18* m_unk18;  // 0x18
};

extern GlobalBattle1415681C0* dat_1415681c0;
extern GlobalPause1415681E0* dat_1415681e0;

namespace {

template <typename Result, std::size_t slot>
__forceinline Result callHandle(const Battle::CharacterFileHandle* handle) {
    using Method = Result (*)(const Battle::CharacterFileHandle*);
    const auto* methods = *reinterpret_cast<const Method* const*>(handle);
    return methods[slot](handle);
}

struct VfxOwnerPrefix {
    virtual int FindBoneIndex(const char* name) = 0;               // [0]  +0x00
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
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
    virtual void GetScale(Eva::EmVector* out) = 0;                 // [15] +0x78
    virtual void GetBoneScale(Eva::EmVector* out, int bone) = 0;   // [16] +0x80
};

struct ParticleEngineCreateDesc {
    ParticleEngineCreateDesc() {}
    int m_c0;  // 0x00
    int m_c1;  // 0x04
    int m_c2;  // 0x08
    int m_c3;  // 0x0c
    int m_c4;  // 0x10
    int m_c5;  // 0x14
};

struct ParticleEngineHolderTyped {
    virtual void vf00() = 0;
    virtual ~ParticleEngineHolderTyped() = 0;
    virtual Eva::IEmParticleEngine* CreateEngine(const char* name,
                                                 const ParticleEngineCreateDesc* desc,
                                                 void* input2) = 0;
};

struct alignas(16) ParticleInitDesc {
    ParticleInitDesc()
        : m_vec50(Eva::EmMathConst::vOne),
          m_unk64(0),
          m_unk68(-1),
          m_param6c(0),
          m_unk70(nullptr),
          m_engine(nullptr),
          m_particle(nullptr),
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
    Eva::IEmParticleEngine* m_engine;          // 0x80
    Eva::ParticleObject* m_particle;           // 0x88
    Eva::EmMaterialContainer* m_material;      // 0x90
    Eva::EmTextureContainer* m_texture;        // 0x98
};

static_assert(sizeof(ParticleInitDesc) == 0xa0, "ParticleInitDesc size");

}  // namespace

ParticleContainer::ParticleContainer(ResourceContainer* resource)
    : m_resource(resource),
      m_engine(nullptr),
      m_pool(nullptr),
      m_used_count(0),
      m_last_group(-1),
      m_monitor(0) {
    unsigned int count = static_cast<unsigned int>(resource->m_particles.size());
    if (count == 0) {
        return;
    }
    const ParticlePoolConfig* cfg = resource->GetParticlePoolConfig(true);
    if (cfg == nullptr) {
        return;
    }
    int total = cfg->m_count0 > 0 ? cfg->m_count0 : 8;
    int mult = (resource->m_pool_count_a > resource->m_pool_count_b
                    ? resource->m_pool_count_a
                    : resource->m_pool_count_b) *
               4;
    total *= mult;

    ParticleEngineCreateDesc desc;
    desc.m_c0 = total;
    desc.m_c1 = cfg->m_count1 > 0 ? cfg->m_count1 * mult : total * 8;
    desc.m_c2 = cfg->m_count2 > 0 ? cfg->m_count2 * mult : total * 16;
    desc.m_c3 = desc.m_c2;
    desc.m_c4 = cfg->m_count3 >= 0 ? cfg->m_count3 * mult : total * 16;
    desc.m_c5 = desc.m_c2;

    m_engine = reinterpret_cast<ParticleEngineHolderTyped*>(
                   Eva::IEmParticleEngineHolder::GetInstance())
                   ->CreateEngine(resource->m_name.c_str(), &desc, nullptr);

    m_pool = XG_NEW Particle[static_cast<unsigned int>(total)];
    if (m_pool != nullptr) {
        m_free_pool.resize(static_cast<unsigned int>(total));
        for (unsigned int i = 0; i < m_free_pool.size(); ++i) {
            m_free_pool[i] = &m_pool[i];
        }
    }

    Eva::EmMaterialContainer* mat = m_resource->m_material;
    for (unsigned int i = 0; i < count; ++i) {
        const void* data = m_resource->m_particles[i].m_data;
        m_engine->RegisterResource(1, mat, data);
    }
    m_random.SetSeed(count);
}

void ParticleContainer::vf00(const SpawnEntry* entry, const SpawnParams* params, int group) {
    MonitorLock lock(m_monitor);
    if (m_used_count >= m_free_pool.size()) {
        return;
    }

    const ParticleResource& res = m_resource->m_particles[entry->m_motion_index];

    float scale = m_random.GetFlt() * (entry->m_scale_max - entry->m_scale_min) + entry->m_scale_min;

    if ((entry->m_flags24 & (1u << 20)) != 0) {
        Eva::EmVector owner_scale = Eva::EmMathConst::vOne;
        if (params->m_unk08 != nullptr) {
            static_cast<VfxOwnerPrefix*>(params->m_unk08)->GetScale(&owner_scale);
        }
        float max_xy = owner_scale.y > owner_scale.x ? owner_scale.y : owner_scale.x;
        float z = owner_scale.z;
        if (!(max_xy > z)) {
            max_xy = z;
        }
        scale *= max_xy;
    }

    if ((entry->m_flags24 & (1u << 21)) != 0) {
        Eva::EmVector bone_scale = Eva::EmMathConst::vOne;
        if (params->m_unk08 != nullptr) {
            VfxOwnerPrefix* owner = static_cast<VfxOwnerPrefix*>(params->m_unk08);
            const char* bone_name = nullptr;
            if (entry->m_bone_name_offset != 0) {
                bone_name = reinterpret_cast<const char*>(entry) + entry->m_bone_name_offset;
            }
            int bone_idx = owner->FindBoneIndex(bone_name);
            if (entry->m_attach_type == 2) {
                if (bone_idx > 0) {
                    static_cast<VfxOwnerPrefix*>(params->m_unk08)->GetBoneScale(&bone_scale, bone_idx);
                }
            } else {
                static_cast<VfxOwnerPrefix*>(params->m_unk08)->GetBoneScale(&bone_scale, 0);
            }
        }
        float max_xy = bone_scale.y > bone_scale.x ? bone_scale.y : bone_scale.x;
        float z = bone_scale.z;
        if (!(max_xy > z)) {
            max_xy = z;
        }
        scale *= max_xy;
    }

    if (dat_1415681c0 != nullptr && dat_1415681c0->IsBattleScaleEnabled() != 0 &&
        (entry->m_flags24 & 0x10000000u) != 0) {
        if (!(std::strstr(m_resource->m_name.c_str(), "2020_FOD_CFL") != nullptr &&
              (params->m_unk00 == 5 || params->m_unk00 == 6) && group == 6)) {
            Eva::EmVector owner_scale = Eva::EmMathConst::vOne;
            if (params->m_unk08 != nullptr) {
                static_cast<VfxOwnerPrefix*>(params->m_unk08)->GetScale(&owner_scale);
            }
            scale *= owner_scale.x;
        }
    }

    Eva::ParticleObject* obj = m_engine->CreateParticle(res.m_data, res.m_material, nullptr, scale);
    if (obj == nullptr) {
        return;
    }

    ParticleInitDesc desc;
    desc.m_unk00 = params->m_unk00;
    desc.m_entry = entry;
    desc.m_unk10 = params->m_unk08;
    desc.m_unk18 = params->m_unk54;
    desc.m_position = params->m_vec10;
    desc.m_vec30 = params->m_vec20;
    desc.m_vec40 = params->m_vec30;
    desc.m_flags = params->m_flags;
    desc.m_unk68 = params->m_max_count;

    if ((entry->m_flags20 & 0x40u) != 0) {
        desc.m_vec40.x = m_random.GetFlt() * (entry->m_rot_x_max - entry->m_rot_x_min) + entry->m_rot_x_min;
        desc.m_vec40.y = m_random.GetFlt() * (entry->m_rot_y_max - entry->m_rot_y_min) + entry->m_rot_y_min;
        desc.m_vec40.z = m_random.GetFlt() * (entry->m_rot_z_max - entry->m_rot_z_min) + entry->m_rot_z_min;
    }

    desc.m_vec50.v = _mm_mul_ps(params->m_vec40.v, Eva::EmMathConst::vOne.v);
    desc.m_particle = obj;
    desc.m_engine = m_engine;
    desc.m_material = res.m_material;
    desc.m_texture = res.m_texture;
    desc.m_unk70 = params->m_unk70;

    if (entry->GetBoneName() == nullptr) {
        std::list<Particle*>::iterator it = m_active_list.begin();
        std::list<Particle*>::iterator end = m_active_list.end();
        for (; it != end; ++it) {
            Particle* p = *it;
            if (p->IsActive() != 0 && p->vf15() != 0 && (p->m_flags152 & 4u) != 0 &&
                p->m_id88 == static_cast<int>(params->m_unk00) && !(p->m_fade_timer > 0.0f)) {
                Eva::EmVector diff;
                diff.v = _mm_sub_ps(p->vf22()->Row(3).v, params->m_vec10.v);
                float yy = diff.y * diff.y;
                float dist_sq = (yy + diff.x * diff.x) + diff.z * diff.z;
                if (dist_sq < 4.0f) {
                    p->m_fade_timer = 0.5f;
                    p->m_fade_duration = 0.5f;
                    break;
                }
            }
        }
    }

    if (entry->GetBoneName() == nullptr && params->m_max_count > 0) {
        int active_count = 0;
        std::list<Particle*>::iterator it = m_active_list.begin();
        std::list<Particle*>::iterator end = m_active_list.end();
        for (; it != end; ++it) {
            Particle* p = *it;
            int match = (p->IsActive() != 0 && (p->m_flags152 & 0x20u) != 0 &&
                         p->m_id88 == static_cast<int>(params->m_unk00));
            if (match != 0) {
                ++active_count;
            }
        }
        if (active_count > params->m_max_count) {
            int excess = active_count - params->m_max_count;
            MonitorLock inner_lock(m_monitor);
            int removed = 0;
            std::list<Particle*>::iterator erase_it = m_active_list.begin();
            std::list<Particle*>::iterator erase_end = m_active_list.end();
            while (erase_it != erase_end) {
                Particle* p = *erase_it;
                if (p->IsActive() != 0 && (p->m_flags152 & 0x20u) != 0 &&
                    p->m_id88 == static_cast<int>(params->m_unk00)) {
                    p->vf00();
                    erase_it = m_active_list.erase(erase_it);
                    m_free_pool[--m_used_count] = p;
                    ++removed;
                    if (removed >= excess) {
                        break;
                    }
                } else {
                    ++erase_it;
                }
            }
        }
    }

    Particle* p = m_free_pool[m_used_count++];
    p->Create(reinterpret_cast<const ParticleDesc*>(&desc));
    m_active_list.push_back(p);

    if (params->m_created != nullptr) {
        CreatedEffectRef ref;
        ref.effect = p;
        ref.type = 1;
        params->m_created->push_back(ref);
    }

    m_last_group = group;
    SetActive(1);
}

void ParticleContainer::vf03(void* a, int b, int c) {
    MonitorLock lock(m_monitor);
    std::list<Particle*>::iterator it = m_active_list.begin();
    std::list<Particle*>::iterator end = m_active_list.end();
    for (; it != end; ++it) {
        (*it)->vf04(a, b, c);
    }
}

void ParticleContainer::vf22(int a, int b) {
    for (unsigned int i = 0; i < m_free_pool.size(); ++i) {
        m_pool[i].vf18(static_cast<unsigned int>(a), b);
    }
    if (m_engine != nullptr && (a & 0xc) != 0) {
        Eva::ParticleDebugConfig cfg = *m_engine->GetDebugConfig();
        if (b != 0) {
            cfg.m_flags |= 1u;
        } else {
            cfg.m_flags &= ~1u;
        }
        m_engine->SetDebugConfig(&cfg);
    }
}

void ParticleContainer::vf05() {
    MonitorLock lock(m_monitor);
    std::list<Particle*>::iterator it = m_active_list.begin();
    std::list<Particle*>::iterator end = m_active_list.end();
    for (; it != end; ++it) {
        (*it)->vf00();
    }
    m_active_list.clear();
    for (unsigned int i = 0; i < m_free_pool.size(); ++i) {
        m_free_pool[i] = &m_pool[i];
    }
    m_used_count = 0;
}

void ParticleContainer::vf11(int a, unsigned short b, void* owner, int c) {
    MonitorLock lock(m_monitor);
    for (std::list<Particle*>::iterator it = m_active_list.begin(); it != m_active_list.end(); ++it) {
        Particle* p = *it;
        if (owner == nullptr || p->vf23() == owner) {
            p->vf09(a, b, c);
        }
    }
}

void ParticleContainer::vf12(void* owner) {
    MonitorLock lock(m_monitor);
    for (std::list<Particle*>::iterator it = m_active_list.begin(); it != m_active_list.end(); ++it) {
        Particle* p = *it;
        if (owner == nullptr || p->vf23() == owner) {
            p->vf10();
        }
    }
}

void ParticleContainer::vf10(void* owner, int value) {
    MonitorLock lock(m_monitor);
    std::list<Particle*>::iterator it = m_active_list.begin();
    std::list<Particle*>::iterator end = m_active_list.end();
    for (; it != end; ++it) {
        Particle* p = *it;
        if (owner == nullptr || p->vf23() == owner) {
            p->vf08(value);
        }
    }
}

void ParticleContainer::vf04(void* owner, int id) {
    MonitorLock lock(m_monitor);
    std::list<Particle*>::iterator it = m_active_list.begin();
    std::list<Particle*>::iterator end = m_active_list.end();
    while (it != end) {
        Particle* p = *it;
        if (p->vf23() == owner && p->m_id88 == id) {
            p->vf00();
            it = m_active_list.erase(it);
            m_free_pool[--m_used_count] = p;
        } else {
            ++it;
        }
    }
}

void ParticleContainer::vf06(void* owner) {
    MonitorLock lock(m_monitor);
    std::list<Particle*>::iterator it = m_active_list.begin();
    std::list<Particle*>::iterator end = m_active_list.end();
    for (; it != end; ++it) {
        Particle* p = *it;
        if (p->vf23() == owner) {
            p->vf00();
        }
    }
}

void ParticleContainer::vf02(void* arg) {
    if (m_active_list.empty() || Common::GameRenderPass::IsRenderingEnable() == 0) {
        return;
    }
    Eva::EmDrawContext* ctx = static_cast<Eva::EmDrawContext*>(arg);
    Eva::EmShaderContext* shader = ctx->GetShaderContext();
    Eva::EmGeDeviceContext* device = ctx->GetGeDeviceContext();
    Eva::EmMaterialContainer* mat = m_resource->m_material;
    Eva::EmTextureContainer* tex = m_resource->m_texture;
    Common::Scene* scene = Common::Scene::GetInstancePtr();

    shader->SetWorldMatrix(Eva::EmMathConst::mIdentity);
    scene->SetMrtGlare(ctx, Common::Scene::GLARE_TARGET_VFX);

    if (mat != nullptr) {
        ctx->SetMaterialEnable(1);
        ctx->SetMaterialContainer(mat);
    } else {
        ctx->SetMaterialEnable(0);
        ctx->SetMaterialContainer(nullptr);
    }

    if (tex != nullptr) {
        ctx->SetTextureEnable(1);
        ctx->SetTextureContainer(tex);
    } else {
        ctx->SetTextureEnable(0);
        ctx->SetTextureContainer(nullptr);
    }

    device->SetZBufferState(1, 1);
    Common::LightingInterface::GetInstancePtr()->Apply(ctx, 2, Eva::EmMathConst::mIdentity.Row(3), 0, 0);
    m_engine->DrawAll(ctx, 0, 1);
    scene->SetMrtGlare(ctx, Common::Scene::GLARE_TARGET_NONE);
}

void ParticleContainer::vf07(void* owner, int value) {
    MonitorLock lock(m_monitor);
    std::list<Particle*>::iterator it = m_active_list.begin();
    std::list<Particle*>::iterator end = m_active_list.end();
    for (; it != end; ++it) {
        Particle* p = *it;
        if (owner == nullptr || p->vf23() == owner) {
            p->vf05(value);
        }
    }
}

int ParticleContainer::vf18() {
    MonitorLock lock(m_monitor);
    std::list<Particle*>::iterator it = m_active_list.begin();
    std::list<Particle*>::iterator end = m_active_list.end();
    for (; it != end; ++it) {
        Particle* p = *it;
        if (p != nullptr) {
            Eva::EmVector v0 = p->m_vecB0;
            const Eva::EmVector& w = Eva::EmMathConst::vW;
            if (v0.x == w.x && v0.y == w.y && v0.z == w.z && v0.w == w.w) {
                Eva::EmVector v1 = p->m_vec140;
                const Eva::EmVector& y = Eva::EmMathConst::vY;
                if (v1.x == y.x && v1.y == y.y && v1.z == y.z && v1.w == y.w) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

int ParticleContainer::vf17(void* owner, int id) {
    MonitorLock lock(m_monitor);
    for (std::list<Particle*>::iterator it = m_active_list.begin(); it != m_active_list.end(); ++it) {
        Particle* p = *it;
        if (p != nullptr && p->vf23() == owner && p->m_id88 == id) {
            return 1;
        }
    }
    return 0;
}

void ParticleContainer::vf21(int value) {
    for (unsigned int i = 0; i < m_free_pool.size(); ++i) {
        m_pool[i].vf17(value);
    }
}

void ParticleContainer::vf19(Job::QueuePrefix* q1, Job::QueuePrefix* q2, void* arg) {
    Clear();
    RegisterJob(q2, this, &ParticleContainer::JobCleanup, nullptr);
    RegisterJob(static_cast<Job::QueuePrefix*>(arg), this, &ParticleContainer::JobDraw, nullptr);
    for (unsigned int i = 0; i < m_free_pool.size(); ++i) {
        m_pool[i].vf20(q1, arg);
    }
}

void ParticleContainer::vf09(void* owner, int value) {
    MonitorLock lock(m_monitor);
    std::list<Particle*>::iterator it = m_active_list.begin();
    std::list<Particle*>::iterator end = m_active_list.end();
    for (; it != end; ++it) {
        Particle* p = *it;
        if (owner == nullptr || p->vf23() == owner) {
            p->vf07(value);
        }
    }
}

void ParticleContainer::vf08(void* owner, int value) {
    MonitorLock lock(m_monitor);
    std::list<Particle*>::iterator it = m_active_list.begin();
    std::list<Particle*>::iterator end = m_active_list.end();
    for (; it != end; ++it) {
        Particle* p = *it;
        if (owner == nullptr || p->vf23() == owner) {
            p->vf06(value);
        }
    }
}

void ParticleContainer::vf01() {
    std::list<Particle*>::iterator it = m_active_list.begin();
    std::list<Particle*>::iterator end = m_active_list.end();
    for (; it != end; ++it) {
        (*it)->Update();
    }
}

void ParticleContainer::JobCleanup(Job::HandlePrefix*) {
    MonitorLock lock(m_monitor);
    std::list<Particle*>::iterator it = m_active_list.begin();
    std::list<Particle*>::iterator end = m_active_list.end();
    while (it != end) {
        Particle* p = *it;
        if (p->IsActive() == 0) {
            p->vf00();
            it = m_active_list.erase(it);
            m_free_pool[--m_used_count] = p;
        } else {
            ++it;
        }
    }
    SetActive(m_active_list.size() > 0);
}

void ParticleContainer::JobDraw(Job::HandlePrefix* handle) {
    if (m_last_group == 1 || m_last_group == 11) {
        if (dat_1415681c0 != nullptr && dat_1415681c0->IsParticleDrawAllowed() == 0) {
            return;
        }
        GlobalPause1415681E0* pause = dat_1415681e0;
        if (pause != nullptr && pause->GetFlag() != 0) {
            GlobalPause1415681E0Sub90* sub = pause->GetSub90();
            if (sub != nullptr && sub->GetResult() == 0) {
                return;
            }
        }
    }

    Eva::EmDrawContext* ctx = Eva::EmDraw::GetInstance()->GetContext(handle->GetContextId());
    Eva::EmGeDeviceContext* device = ctx->GetGeDeviceContext();
    device->PushPriority();
    device->SetPrioritySubScene(0x2e);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
    device->SetPriorityUser(0);
    device->ApplyPriority();
    vf02(ctx);
    device->PopPriority();
}

ParticleResource::~ParticleResource() {
    m_texture = nullptr;
    m_material = nullptr;
    m_data = nullptr;
    if (m_file != nullptr) {
        Common::ReleaseFile(m_file);
        m_file = nullptr;
    }
}

void ParticleResource::Init(Eva::EmMaterialContainer* material, Eva::EmTextureContainer* texture, const void* data) {
    if (data == nullptr) {
        if (m_file != nullptr) {
            m_data = callHandle<const void*, 4>(m_file);
        }
        m_material = material;
        m_texture = texture;
    } else {
        m_data = data;
        m_material = material;
        m_texture = texture;
    }
}

int ParticleResource::IsReady() const {
    if (m_file != nullptr) {
        return callHandle<int, 1>(m_file);
    }
    return 1;
}

void ParticleResource::Request(const char* path) {
    m_file = Common::RequestFile(path, 1, 0x80);
}

void ParticleResource::Release() {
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
