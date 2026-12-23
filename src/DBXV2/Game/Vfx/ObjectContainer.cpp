#include <cstring>
#include "XG/Heap.h"
#include "Game/Vfx/ObjectContainer.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmMaterialContainer.h"
#include "Eva/EmObject.h"

namespace XG {
namespace Job {

inline Helper::~Helper() {
    Clear();
}

}  // namespace Job

namespace Game {
namespace Vfx {

static_assert(offsetof(ObjectContainer, m_resource) == 0x20, "ObjectContainer::m_resource offset");
static_assert(offsetof(ObjectContainer, m_chunk_size) == 0x28, "ObjectContainer::m_chunk_size offset");
static_assert(offsetof(ObjectContainer, m_chunks) == 0x30, "ObjectContainer::m_chunks offset");
static_assert(offsetof(ObjectContainer, m_free_pool) == 0x40, "ObjectContainer::m_free_pool offset");
static_assert(offsetof(ObjectContainer, m_used_count) == 0x58, "ObjectContainer::m_used_count offset");
static_assert(offsetof(ObjectContainer, m_active_list) == 0x60, "ObjectContainer::m_active_list offset");
static_assert(offsetof(ObjectContainer, m_random) == 0x70, "ObjectContainer::m_random offset");
static_assert(offsetof(ObjectContainer, m_last_group) == 0x80, "ObjectContainer::m_last_group offset");
static_assert(offsetof(ObjectContainer, m_monitor) == 0x88, "ObjectContainer::m_monitor offset");
static_assert(sizeof(Object) == 0x230, "Object size");
static_assert(sizeof(ObjectDesc) == 0xb0, "ObjectDesc size");
static_assert(sizeof(ObjectResource) == 0x98, "ObjectResource size");
static_assert(offsetof(ResourceContainer, m_objects) == 0x48, "ResourceContainer::m_objects offset");

struct GlobalBattle1415681C0 {
    int IsObjectDrawAllowed() const { return (~(m_flags24 >> 13)) & 1u; }

    unsigned char m_pad00[0x24];
    unsigned int m_flags24;  // 0x24
};

struct GlobalPause1415681E0Sub90 {
    int GetResult();  // 0x140046ee0
};

struct GlobalPause1415681E0Sub18 {
    GlobalPause1415681E0Sub90* GetSub90() const { return m_unk90; }

    unsigned char m_pad00[0x90];
    GlobalPause1415681E0Sub90* m_unk90;  // 0x90
};

struct GlobalPause1415681E0 {
    int GetFlag();  // 0x1400431a0
    GlobalPause1415681E0Sub90* GetSub90() const {
        return m_unk18 != nullptr ? m_unk18->GetSub90() : nullptr;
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

}  // namespace

// Whether an effect counts for the limit of the parameters. GUESS: the counting
// loop calls a predicate, the removing loop has the test written out; only this
// gives the code of both.
static inline int IsLimited(const Effect* effect, const SpawnParams* params) {
    if (effect->IsActive() == 0) return 0;
    if ((effect->m_flags152 & 0x20u) == 0) return 0;
    return effect->GetId() == static_cast<int>(params->m_unk00);
}

// GUESS: a macro as in the Windows headers; it repeats the inner maximum, which
// an inline function would not do.
#define VFX_MAX(a, b) (((a) > (b)) ? (a) : (b))

ObjectContainer::ObjectContainer(ResourceContainer* resource)
    : m_resource(resource), m_chunk_size(0), m_used_count(0), m_last_group(-1), m_monitor(0) {
    unsigned int count = static_cast<unsigned int>(resource->m_objects.size());
    if (count > 0) {
        int chunk_size = static_cast<int>(resource->GetPoolSize(0));
        int pool_count = resource->m_pool_count_b > resource->m_pool_count_a
                             ? resource->m_pool_count_b
                             : resource->m_pool_count_a;
        int max_nodes = 1;
        int max_groups = 1;
        int max_materials = 1;
        for (unsigned int i = 0; i < count; ++i) {
            ObjectResource& res = resource->m_objects[i];
            if (res.m_object != nullptr) {
                if (max_nodes <= res.m_object->GetNodeCount()) {
                    max_nodes = res.m_object->GetNodeCount();
                }
                if (max_groups <= res.m_object->GetModelGroupCount()) {
                    max_groups = res.m_object->GetModelGroupCount();
                }
                if (max_materials <= res.m_object->GetMaterialCount()) {
                    max_materials = res.m_object->GetMaterialCount();
                }
            }
        }
        for (unsigned int i = 0; i < static_cast<unsigned int>(pool_count); ++i) {
            Object* chunk = XG_NEW Object[chunk_size];
            if (chunk != nullptr) {
                m_chunks.push_back(chunk);
            }
        }
        m_free_pool.resize(chunk_size * m_chunks.size());
        int chunk_idx = 0;
        for (std::list<Object*>::iterator it = m_chunks.begin(); it != m_chunks.end(); ++it, ++chunk_idx) {
            Object* chunk = *it;
            for (int j = 0; j < chunk_size; ++j) {
                chunk[j].InitPool(max_nodes, max_groups, max_materials);
                m_free_pool[chunk_idx * chunk_size + j] = &chunk[j];
            }
        }
        m_chunk_size = static_cast<unsigned int>(chunk_size);
    }
}

void ObjectContainer::vf00(const SpawnEntry* entry, const SpawnParams* params, int) {
    MonitorLock lock(m_monitor);
    if (m_used_count >= m_free_pool.size()) {
        return;
    }

    ObjectResource& res = m_resource->m_objects[entry->m_motion_index];

    ObjectDesc desc;
    desc.m_unk00 = params->m_unk00;
    desc.m_entry = entry;
    desc.m_unk10 = params->m_unk08;
    desc.m_unk18 = params->m_unk54;
    desc.m_position = params->m_vec10;
    desc.m_vec30 = params->m_vec20;
    desc.m_vec40 = params->m_vec30;
    desc.m_flags = params->m_flags;
    desc.m_unk68 = params->m_max_count;
    desc.m_unk70 = params->m_unk70;

    if ((entry->m_flags20 & 0x40u) != 0) {
        desc.m_vec40.x = m_random.GetFlt() * (entry->m_rot_x_max - entry->m_rot_x_min) + entry->m_rot_x_min;
        desc.m_vec40.y = m_random.GetFlt() * (entry->m_rot_y_max - entry->m_rot_y_min) + entry->m_rot_y_min;
        desc.m_vec40.z = m_random.GetFlt() * (entry->m_rot_z_max - entry->m_rot_z_min) + entry->m_rot_z_min;
    }

    float scale = m_random.GetFlt() * (entry->m_scale_max - entry->m_scale_min) + entry->m_scale_min;

    if ((entry->m_flags24 & 0x100000u) != 0) {
        Eva::EmVector owner_scale = Eva::EmMathConst::vOne;
        if (params->m_unk08 != nullptr) {
            static_cast<VfxOwnerPrefix*>(params->m_unk08)->GetScale(&owner_scale);
        }
        scale *= VFX_MAX(VFX_MAX(owner_scale.x, owner_scale.y), owner_scale.z);
    }

    if ((entry->m_flags24 & 0x200000u) != 0) {
        Eva::EmVector bone_scale = Eva::EmMathConst::vOne;
        if (params->m_unk08 != nullptr) {
            VfxOwnerPrefix* owner = static_cast<VfxOwnerPrefix*>(params->m_unk08);
            const char* bone_name = entry->GetBoneName();
            int bone_idx = owner->FindBoneIndex(bone_name);
            if (entry->m_attach_type == 2) {
                if (bone_idx > 0) {
                    static_cast<VfxOwnerPrefix*>(params->m_unk08)->GetBoneScale(&bone_scale, bone_idx);
                }
            } else {
                static_cast<VfxOwnerPrefix*>(params->m_unk08)->GetBoneScale(&bone_scale, 0);
            }
        }
        scale *= VFX_MAX(VFX_MAX(bone_scale.x, bone_scale.y), bone_scale.z);
    }

    const Eva::EmVector& vOne = Eva::EmMathConst::vOne;
    __m128 scaled_one = _mm_mul_ps(vOne.v, _mm_set1_ps(scale));
    __m128 combined = _mm_mul_ps(params->m_vec40.v, scaled_one);
    desc.m_vec50.v = _mm_mul_ps(desc.m_vec50.v, combined);

    desc.m_object = res.m_object;
    desc.m_material = res.m_material;
    desc.m_texture = res.m_texture;
    desc.m_motions[0] = res.m_motions[0];
    desc.m_motions[1] = res.m_motions[1];

    if (entry->GetBoneName() == nullptr && params->m_max_count > 0) {
        int active_count = 0;
        for (std::list<Object*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
            Object* obj = *it;
            if (IsLimited(obj, params)) {
                ++active_count;
            }
        }
        if (active_count > params->m_max_count) {
            int to_remove = active_count - params->m_max_count;
            int removed = 0;
            MonitorLock lock2(m_monitor);
            for (std::list<Object*>::iterator it2 = m_active_list.begin(), end2 = m_active_list.end(); it2 != end2; ) {
                Object* obj = *it2;
                if (obj->IsActive() != 0 && (obj->m_flags152 & 0x20u) != 0 &&
                    obj->GetId() == static_cast<int>(params->m_unk00)) {
                    obj->vf00();
                    it2 = m_active_list.erase(it2);
                    m_free_pool[--m_used_count] = obj;
                    ++removed;
                    if (removed >= to_remove) {
                        break;
                    }
                } else {
                    ++it2;
                }
            }
        }
    }

    Object* obj = m_free_pool[m_used_count++];
    obj->Create(&desc);
    m_active_list.push_back(obj);

    if (params->m_created != nullptr) {
        CreatedEffectRef ref;
        ref.effect = obj;
        ref.type = 0;
        params->m_created->push_back(ref);
    }
    SetActive(1);
}

void ObjectContainer::vf01() {
    for (std::list<Object*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        (*it)->Update();
    }
}

void ObjectContainer::vf02(void* arg) {
    for (std::list<Object*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        (*it)->vf02(arg);
    }
}

void ObjectContainer::vf03(void* a, int b, int c) {
    MonitorLock lock(m_monitor);
    for (std::list<Object*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        (*it)->vf04(a, b, c);
    }
}

void ObjectContainer::vf22(int a, int b) {
    for (std::list<Object*>::iterator it = m_chunks.begin(), end = m_chunks.end(); it != end; ++it) {
        Object* chunk = *it;
        for (unsigned int j = 0; j < m_chunk_size; ++j) {
            chunk[j].vf18(a, b);
        }
    }
}

void ObjectContainer::vf05() {
    MonitorLock lock(m_monitor);
    for (std::list<Object*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        (*it)->vf00();
    }
    m_active_list.clear();
    std::list<Object*>::iterator it = m_chunks.begin(), end = m_chunks.end();
    for (unsigned int chunk_idx = 0; it != end; ++it, ++chunk_idx) {
        Object* chunk = *it;
        for (unsigned int j = 0; j < m_chunk_size; ++j) {
            m_free_pool[chunk_idx * m_chunk_size + j] = &chunk[j];
        }
    }
    m_used_count = 0;
}

void ObjectContainer::vf11(int a, unsigned short b, void* owner, int c) {
    MonitorLock lock(m_monitor);
    for (std::list<Object*>::iterator it = m_active_list.begin(); it != m_active_list.end(); ++it) {
        Object* obj = *it;
        if (owner == nullptr || obj->vf23() == owner) {
            obj->vf09(a, b, c);
        }
    }
}

void ObjectContainer::vf12(void* owner) {
    MonitorLock lock(m_monitor);
    for (std::list<Object*>::iterator it = m_active_list.begin(); it != m_active_list.end(); ++it) {
        Object* obj = *it;
        if (owner == nullptr || obj->vf23() == owner) {
            obj->vf10();
        }
    }
}

Effect* ObjectContainer::vf15(void* owner, int id) {
    MonitorLock lock(m_monitor);
    for (std::list<Object*>::iterator it = m_active_list.begin(); it != m_active_list.end(); ++it) {
        Object* obj = *it;
        if (obj->vf23() == owner) {
            return obj;
        }
    }
    return nullptr;
}

EffectSfix32 ObjectContainer::vf14(void* a, int b) {
    MonitorLock lock(m_monitor);
    for (std::list<Object*>::iterator it = m_active_list.begin(); it != m_active_list.end(); ++it) {
        EffectSfix32 res = (*it)->vf12(a, b);
        if (res.value >= 0) {
            return res;
        }
    }
    return EffectSfix32(-1);
}

EffectSfix32 ObjectContainer::vf13(void* a, int b) {
    MonitorLock lock(m_monitor);
    for (std::list<Object*>::iterator it = m_active_list.begin(); it != m_active_list.end(); ++it) {
        EffectSfix32 res = (*it)->vf11(a, b);
        if (res.value >= 0) {
            return res;
        }
    }
    return EffectSfix32(-1);
}

void ObjectContainer::vf10(void* owner, int value) {
    MonitorLock lock(m_monitor);
    for (std::list<Object*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        Object* obj = *it;
        if (owner == nullptr || obj->vf23() == owner) {
            obj->vf08(value);
        }
    }
}

void ObjectContainer::vf04(void* owner, int id) {
    MonitorLock lock(m_monitor);
    for (std::list<Object*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ) {
        Object* obj = *it;
        if (obj->vf23() == owner && obj->m_id88 == id) {
            obj->vf00();
            it = m_active_list.erase(it);
            m_free_pool[--m_used_count] = obj;
        } else {
            ++it;
        }
    }
}

void ObjectContainer::vf06(void* owner) {
    MonitorLock lock(m_monitor);
    for (std::list<Object*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        Object* obj = *it;
        if (obj->vf23() == owner) {
            obj->vf00();
        }
    }
}

void ObjectContainer::vf20(ResourceContainer* resource) {
    if (m_resource == resource && static_cast<unsigned int>(m_resource->m_objects.size()) != 0) {
        unsigned int count = static_cast<unsigned int>(m_resource->m_objects.size());
        unsigned int chunk_size = resource->GetPoolSize(0);
        int pool_count = resource->m_pool_count_b > resource->m_pool_count_a
                             ? resource->m_pool_count_b
                             : resource->m_pool_count_a;
        if (chunk_size == m_chunk_size) {
            int max_nodes = 1;
            int max_groups = 1;
            int max_materials = 1;
            for (unsigned int i = 0; i < count; ++i) {
                ObjectResource& res = m_resource->m_objects[i];
                if (res.m_object != nullptr) {
                    if (max_nodes <= res.m_object->GetNodeCount()) {
                        max_nodes = res.m_object->GetNodeCount();
                    }
                    if (max_groups <= res.m_object->GetModelGroupCount()) {
                        max_groups = res.m_object->GetModelGroupCount();
                    }
                    if (max_materials <= res.m_object->GetMaterialCount()) {
                        max_materials = res.m_object->GetMaterialCount();
                    }
                }
            }
            size_t old_count = m_chunks.size();
            if (old_count < static_cast<unsigned int>(pool_count)) {
                for (size_t i = old_count; i < static_cast<unsigned int>(pool_count); ++i) {
                    Object* chunk = XG_NEW Object[m_chunk_size];
                    if (chunk != nullptr) {
                        m_chunks.push_back(chunk);
                        for (unsigned int j = 0; j < m_chunk_size; ++j) {
                            chunk[j].InitPool(max_nodes, max_groups, max_materials);
                        }
                    }
                }
                m_free_pool.resize(m_chunk_size * m_chunks.size());
                std::list<Object*>::iterator it = m_chunks.begin();
                std::list<Object*>::iterator end = m_chunks.end();
                for (size_t k = 0; k < old_count; ++k) {
                    ++it;
                }
                for (size_t idx = old_count; it != end; ++it, ++idx) {
                    Object* chunk = *it;
                    for (unsigned int j = 0; j < m_chunk_size; ++j) {
                        m_free_pool[idx * m_chunk_size + j] = &chunk[j];
                    }
                }
            }
        }
    }
}

void ObjectContainer::vf07(void* owner, int value) {
    MonitorLock lock(m_monitor);
    for (std::list<Object*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        Object* obj = *it;
        if (owner == nullptr || obj->vf23() == owner) {
            obj->vf05(value);
        }
    }
}

// The first operand is a copy, as in the exact TraceContainer::vf18.
static inline bool equalsVec(Eva::EmVector a, const Eva::EmVector& b) {
    return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
}

int ObjectContainer::vf18(void*) {
    MonitorLock lock(m_monitor);
    for (std::list<Object*>::iterator it = m_active_list.begin(); it != m_active_list.end(); ++it) {
        Object* obj = *it;
        if (obj && equalsVec(obj->m_vecB0, Eva::EmMathConst::vW) &&
            equalsVec(obj->m_vec140, Eva::EmMathConst::vY)) {
            return 1;
        }
    }
    return 0;
}

int ObjectContainer::vf17(void* owner, int id) {
    MonitorLock lock(m_monitor);
    for (std::list<Object*>::iterator it = m_active_list.begin(); it != m_active_list.end(); ++it) {
        Object* obj = *it;
        if (obj != nullptr && obj->vf23() == owner && obj->m_id88 == id) {
            return 1;
        }
    }
    return 0;
}

void ObjectContainer::vf21(int value) {
    for (std::list<Object*>::iterator it = m_chunks.begin(); it != m_chunks.end(); ++it) {
        Object* chunk = *it;
        for (unsigned int j = 0; j < m_chunk_size; ++j) {
            chunk[j].vf17(value);
        }
    }
}

void ObjectContainer::vf19(Job::QueuePrefix* q1, Job::QueuePrefix* q2, void* arg) {
    Clear();
    RegisterJob(q1, this, reinterpret_cast<void (ObjectContainer::*)(Job::HandlePrefix*)>(&ObjectContainer::vf01), nullptr);
    RegisterJob(q2, this, &ObjectContainer::JobCleanup, nullptr);
    RegisterJob(static_cast<Job::QueuePrefix*>(arg), this, &ObjectContainer::JobDraw, nullptr);
    for (std::list<Object*>::iterator it = m_chunks.begin(), end = m_chunks.end(); it != end; ++it) {
        Object* chunk = *it;
        for (unsigned int j = 0; j < m_chunk_size; ++j) {
            chunk[j].vf20(q1, arg);
        }
    }
}

void ObjectContainer::vf09(void* owner, int value) {
    MonitorLock lock(m_monitor);
    for (std::list<Object*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        Object* obj = *it;
        if (owner == nullptr || obj->vf23() == owner) {
            obj->vf07(value);
        }
    }
}

void ObjectContainer::vf08(void* owner, int value) {
    MonitorLock lock(m_monitor);
    for (std::list<Object*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        Object* obj = *it;
        if (owner == nullptr || obj->vf23() == owner) {
            obj->vf06(value);
        }
    }
}

void ObjectContainer::JobCleanup(Job::HandlePrefix*) {
    MonitorLock lock(m_monitor);
    for (std::list<Object*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ) {
        Object* obj = *it;
        if (!obj->IsActive()) {
            obj->vf00();
            it = m_active_list.erase(it);
            m_free_pool[--m_used_count] = obj;
        } else {
            ++it;
        }
    }
    SetActive(m_active_list.size() > 0 ? 1 : 0);
}

void ObjectContainer::JobDraw(Job::HandlePrefix* handle) {
    if (m_last_group == 1 || m_last_group == 11) {
        if (dat_1415681c0 != nullptr && dat_1415681c0->IsObjectDrawAllowed() == 0) {
            return;
        }
        GlobalPause1415681E0* pause = dat_1415681e0;
        if (pause != nullptr && pause->GetFlag() != 0) {
            GlobalPause1415681E0Sub90* sub90 = pause->GetSub90();
            if (sub90 != nullptr && sub90->GetResult() == 0) {
                return;
            }
        }
    }

    unsigned int ctx_id = handle->GetContextId();
    Eva::EmDrawContext* ctx = Eva::EmDraw::GetInstance()->GetContext(ctx_id);
    for (std::list<Object*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        (*it)->vf02(ctx);
    }
}

ObjectResource::ObjectResource()
    : m_object(nullptr), m_material(nullptr), m_texture(nullptr), m_motions() {
    std::memset(m_files, 0, sizeof(m_files));
}

ObjectResource::~ObjectResource() {
    for (int i = 0; i < 2; ++i) {
        if (m_motions[i] != nullptr) {
            m_motions[i]->Uninstantiate();
            m_motions[i] = nullptr;
        }
    }
    m_tex_resource.Release();
    if (m_material != nullptr) {
        m_material->Uninstantiate();
        m_material = nullptr;
    }
    if (m_object != nullptr) {
        m_object->Uninstantiate();
        m_object = nullptr;
    }
    for (int i = 0; i < 5; ++i) {
        if (m_files[i] != nullptr) {
            Common::ReleaseFile(m_files[i]);
            m_files[i] = nullptr;
        }
    }
}

void ObjectResource::Init() {
    if (m_files[0] != nullptr) {
        const Eva::EMO_HEADER* hdr = callHandle<const Eva::EMO_HEADER*, 4>(m_files[0]);
        m_object = Eva::EmObject::Instantiate(nullptr, -1, nullptr, hdr, 0, 0);
    }
    if (m_files[1] != nullptr) {
        const Eva::EMM_HEADER* hdr = callHandle<const Eva::EMM_HEADER*, 4>(m_files[1]);
        const char* name = callHandle<const char*, 5>(m_files[1]);
        m_material = Eva::EmMaterialContainer::Instantiate(nullptr, -1, nullptr, nullptr);
        m_material->Create(hdr, name);
        if (m_object != nullptr) {
            m_object->AssignMaterial(m_material);
        }
    }
    if (m_tex_resource.m_state == 0 || m_tex_resource.m_state == 3) {
        m_texture = m_tex_resource.m_texture;
    }
    for (int i = 0; i < 2; ++i) {
        if (m_files[3 + i] != nullptr) {
            const Eva::EMA_HEADER* hdr = callHandle<const Eva::EMA_HEADER*, 4>(m_files[3 + i]);
            int slot = 0;
            const unsigned int* table = reinterpret_cast<const unsigned int*>(
                reinterpret_cast<const char*>(hdr) + hdr->motion_table_offset);
            const Eva::EmMotionInfo* info = reinterpret_cast<const Eva::EmMotionInfo*>(
                reinterpret_cast<const char*>(hdr) + table[0]);
            if (info != nullptr && info->kind == 3) {
                slot = 1;
            }
            if (m_motions[slot] != nullptr) {
                for (int j = 0; j < 2; ++j) {
                    if (m_motions[j] != nullptr) {
                        m_motions[j]->Uninstantiate();
                        m_motions[j] = nullptr;
                    }
                }
                break;
            }
            m_motions[slot] = Eva::EmMotion::Instantiate(
                nullptr, -1, nullptr, static_cast<Eva::EMA_MOTIONTYPE>(-1));
            m_motions[slot]->Create(hdr);
        }
    }
}

void ObjectResource::Update() {
    m_tex_resource.Update();
}

int ObjectResource::IsReady() const {
    for (int i = 0; i < 5; ++i) {
        if (m_files[i] != nullptr && !callHandle<int, 1>(m_files[i])) {
            return 0;
        }
    }
    if (m_tex_resource.m_state != 0 && m_tex_resource.m_state != 3) {
        return 0;
    }
    return 1;
}

void ObjectResource::Request(const char* path, int type) {
    if (type == 2) {
        m_tex_resource.Request(path, 0, 0x80);
    } else {
        m_files[type] = Common::RequestFile(path, 1, 0x80);
    }
}

void ObjectResource::Release() {
    for (int i = 0; i < 2; ++i) {
        if (m_motions[i] != nullptr) {
            m_motions[i]->Uninstantiate();
            m_motions[i] = nullptr;
        }
    }
    m_tex_resource.Release();
    if (m_material != nullptr) {
        m_material->Uninstantiate();
        m_material = nullptr;
    }
    if (m_object != nullptr) {
        m_object->Uninstantiate();
        m_object = nullptr;
    }
    for (int i = 0; i < 5; ++i) {
        if (m_files[i] != nullptr) {
            Common::ReleaseFile(m_files[i]);
            m_files[i] = nullptr;
        }
    }
}

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
