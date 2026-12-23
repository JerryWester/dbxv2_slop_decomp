#include "XG/Heap.h"
#include "XG/HeapManager.h"
#include "Game/Vfx/Manager.h"
#include "Game/Vfx/ResourceContainer.h"
#include "Game/Common/FileSystemAccess.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Vfx/LightContainer.h"
#include "Game/Vfx/ColorFadeContainer.h"
#include "Game/Vfx/MassiveParticlesContainer.h"
#include "Game/Vfx/ObjectContainer.h"
#include "Game/Vfx/ParticleContainer.h"
#include "Game/Vfx/TraceContainer.h"
#include "Game/Battle/CharacterFileHandle.h"
#include "Game/Vfx/IVfxOwner.h"
#include "Game/Vfx/VfxUtil.h"
#include "Game/Battle/MobVfxParam.h"
#include "Game/Common/GameRenderPass.h"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

// The owned entry destructor calls the shared pointer-vector cleanup boundary.
// Keep that real SDK instantiation external, as in existing exact callers.
extern template void std::vector<XG::Game::Vfx::IContainer*>::_Tidy();

namespace XG { namespace Game { namespace Battle {
// Existing Shot::Manager caller contract; the lookup implementation is external.
struct SkillTableEntry {
    std::uint8_t m_unk00[0x0a];
    std::int16_t m_skillId0a;
    std::uint32_t m_flags0c;

    // GUESS: names. The kind of the effect file of the skill, 5 to 12.
    unsigned int GetSubtype() const {
        if (!(m_flags0c & 0xf00)) return 0;
        return ((m_flags0c >> 8) & 0xf) - 1;
    }
    int GetVfxType() const {
        unsigned int subtype = GetSubtype();
        if (subtype == 5) return 12;
        return subtype + 5;
    }
};
extern const SkillTableEntry* LookupSkillEntry(int id, int flag);
}}}

namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::GameRenderPass>;

namespace Game {
namespace Vfx {

// The list of the effect files, data/vfx/vfx_spec.ers. GUESS: names.
struct SpecEntry {
    unsigned short m_id00;
    unsigned short m_unknown02;
    char m_name04[8];
    unsigned int m_path0c;  // offset of the path, read by ResourceContainer
};

struct SpecGroup {
    unsigned char m_unknown00[0x0a];
    unsigned short m_entryNum0a;
    unsigned int m_entries0c;  // offset of the offsets of the entries

    const SpecEntry* GetEntry(unsigned int index) const {
        if (m_entries0c && index < m_entryNum0a) {
            const unsigned int* offsets = reinterpret_cast<const unsigned int*>(reinterpret_cast<const unsigned char*>(this) + m_entries0c);
            unsigned int offset = offsets[index];
            if (offset) return reinterpret_cast<const SpecEntry*>(reinterpret_cast<const unsigned char*>(this) + offset);
        }
        return nullptr;
    }
    const SpecEntry* Find(const char* name) const;  // 0x140963e90
};

struct SpecFile {
    unsigned char m_unknown00[0x0c];
    unsigned short m_groupNum0c;
    unsigned short m_unknown0e;
    unsigned int m_unknown10;
    unsigned int m_groups14;  // offset of the offsets of the groups

    const SpecGroup* GetGroup(unsigned int type) const {
        if (m_groups14 && type < m_groupNum0c) {
            const unsigned int* offsets = reinterpret_cast<const unsigned int*>(reinterpret_cast<const unsigned char*>(this) + m_groups14);
            unsigned int offset = offsets[type];
            if (offset) return reinterpret_cast<const SpecGroup*>(reinterpret_cast<const unsigned char*>(this) + offset);
        }
        return nullptr;
    }
};

struct ManagerEntry {
    ResourceContainer* resource;
    std::vector<IContainer*> containers;
    int m_value20;
    int m_unknown24;

    explicit ManagerEntry(ResourceContainer* source);
    ~ManagerEntry();
    void ForwardOwner(void* owner, int id, int mode);
    void Reset();
    void RemoveColorFade(void* owner);
    int Matches(int type, int id, int mode) const;
    void Forward12(void* owner);
    void Stop(void* owner, int id);
    void RemoveOwner(void* owner);
    int HasDefaultTransform(void* owner);
    int HasEffect(void* owner, int id);
    void Spawn(int arg, unsigned short node, void* owner, int id);
    Effect* FindEffect(void* owner, int id);
    void Forward01();
    void Resume(void* owner, int id);
    void Pause(void* owner, int id);
    void ClearFlag4(void* owner, int id);
    void SetFlag4(void* owner, int id);
    void SetQueues(Job::QueuePrefix* update, Job::QueuePrefix* draw, void* context);
    void ReloadPools(ResourceContainer* source);
    void SetValue20(int value);
    Eva::EmVector GetStartPosition(const SpawnEntry* entry, IVfxOwner* owner, float ground,
                                   const Eva::EmVector& place);
    int GetType() const { return resource ? resource->m_type : -1; }
    // C689: body deferred until the outside callee 0x140384060 is identified.
    void Dispatch(const MobVfxParam* param, int type);

    bool Selected(unsigned int mask) const {
        const ResourceContainer* routing = resource;
        if (!routing || routing->m_type == -1) return false;
        return (mask & (1u << routing->m_type)) != 0;
    }
};

struct ManagerLayoutChecks {
    static_assert(offsetof(Manager, m_file) == 0x08, "owned file handle");
    static_assert(offsetof(Manager, m_resources) == 0x10, "owned resource vector");
    static_assert(offsetof(Manager, m_entries) == 0x28, "owned entry vector");
    static_assert(offsetof(Manager, m_current_id) == 0x58, "owned current id");
    static_assert(offsetof(Manager, m_monitor) == 0x68, "owned monitor");
    static_assert(offsetof(Manager, m_callback) == 0x90, "owned callback");
    static_assert(offsetof(Manager, m_callback_context) == 0x98, "owned callback data");
    static_assert(offsetof(ManagerEntry, resource) == 0, "owned entry resource");
    static_assert(offsetof(ManagerEntry, containers) == 8, "owned entry container vector");
    static_assert(sizeof(ManagerEntry) == 0x28, "allocation of Manager::Update");
};

Manager::Manager()
    : m_file(nullptr), m_update_queue(nullptr), m_draw_queue(nullptr), m_context(nullptr),
      m_current_id(0), m_value5c(0), m_unknown60(0), m_monitor(0),
      m_callback(nullptr), m_callback_context(nullptr) {}

inline Manager::~Manager() {
    Func49A0();
    Common::ReleaseFile(m_file);
    m_file = nullptr;
}

void Manager::Func49A0() {
    MonitorLock lock(m_monitor);
    for (auto it = m_entries.begin(), end = m_entries.end(); it != end; ++it) {
        delete *it;
    }
    {
        std::vector<ManagerEntry*> empty;
        m_entries.swap(empty);
    }
    for (auto it = m_resources.begin(), end = m_resources.end(); it != end; ++it) {
        delete *it;
    }
    {
        std::vector<ResourceContainer*> empty;
        m_resources.swap(empty);
    }
}

void Manager::Func963930(IVfxOwner* owner, unsigned int mask, int mode) {
    std::for_each(m_entries.begin(), m_entries.end(), [owner, mask, mode](ManagerEntry* entry) {
        if (entry->Selected(mask)) entry->ForwardOwner(owner, -1, mode);
    });
}

void Manager::Func39D0(int mask) {
    for (auto it = m_entries.begin(), end = m_entries.end(); it != end; ++it) {
        ManagerEntry* entry = *it;
        if (entry->Selected(mask)) entry->Reset();
    }
}

void Manager::Func963A60(IVfxOwner* owner) {
    std::for_each(m_entries.begin(), m_entries.end(), [owner](ManagerEntry* entry) {
        entry->RemoveColorFade(owner);
    });
}

inline int Manager::ResolveId(int type, int id, int fallback) const {
    if (type == 1) id = -1;
    int current = m_current_id;
    if (id < 0) {
        switch (type) {
        case 1:
            id = current;
            break;
        case 11:
            id = current;
            break;
        case 2:
            id = fallback;
            break;
        default:
            id = 0;
            break;
        }
    }
    return id;
}

int Manager::Func963B00(IVfxOwner* owner, int type, int id, int fallback) {
    ManagerEntry* entry = FindEntry(type, ResolveId(type, id, fallback), 0);
    if (!entry) return 0;
    return entry->HasDefaultTransform(owner);
}

int Manager::Func963B70(IVfxOwner* owner, int effect, int type, int id, int fallback) {
    ManagerEntry* entry = FindEntry(type, ResolveId(type, id, fallback), 0);
    if (!entry) return 0;
    return entry->HasEffect(owner, effect);
}

void Manager::Func963CF0(IVfxOwner* owner) {
    for (auto it = m_entries.begin(); it != m_entries.end(); ++it) {
        (*it)->Forward12(owner);
    }
}

void Manager::Stop(const MobVfxParam* param, int type, int id) {
    ManagerEntry* entry = FindEntry(type, id, 0);
    if (entry) entry->Stop(param->m_owner08, param->m_effectId00);
}

void Manager::Func964270(IVfxOwner* owner) {
    std::for_each(m_entries.begin(), m_entries.end(), [owner](ManagerEntry* entry) {
        entry->RemoveOwner(owner);
    });
}

void Manager::Play(const MobVfxParam* param, int type, int id, int flags, int value, int override_id) {
    if (m_callback) m_callback(param, type, id, &flags, value, override_id, m_callback_context);
    const int dispatch_mode = flags & 1;
    if (dispatch_mode == 0 && Common::GetFrameDeltaScale() < 0.1f) return;

    int current = m_current_id;
    if (type == 1) id = -1;
    if (override_id >= 0) current = override_id;
    if (id < 0) {
        switch (type) {
        case 1:
        case 11:
            id = current;
            break;
        case 2:
            id = param->m_owner08->vf14();
            break;
        default:
            id = 0;
            break;
        }
    }
    ManagerEntry* entry = FindEntry(type, id, (param->m_value58 >> 1) & 1);
    if (!entry) return;

    struct OutputRange { void* begin; void* end; };
    OutputRange* output;
    // The older request view leaves this optional output pointer opaque.
    std::memcpy(&output, reinterpret_cast<const unsigned char*>(param) + 0x78, sizeof(output));
    if (output) output->end = output->begin;
    if (dispatch_mode) entry->ForwardOwner(param->m_owner08, param->m_effectId00, value);
    else entry->Dispatch(param, type);
}

ManagerEntry* Manager::FindEntry(int type, int id, int mode) {
    if (type == 3) {
        const Battle::SkillTableEntry* skill = Battle::LookupSkillEntry(id, 0x40000);
        if (skill) {
            type = skill->GetVfxType();
            id = skill->m_skillId0a;
        }
    }
    for (auto it = m_entries.begin(), end = m_entries.end(); it != end; ++it) {
        if ((*it)->Matches(type, id, mode)) return *it;
    }
    return nullptr;
}

ManagerEntry::~ManagerEntry() {
    for (auto it = containers.begin(); it != containers.end(); ++it) {
        if (*it) {
            delete *it;
            *it = nullptr;
        }
    }
    containers.clear();
}

void ManagerEntry::ForwardOwner(void* owner, int id, int mode) {
    for (auto it = containers.begin(); it != containers.end(); ++it) (*it)->vf03(owner, id, mode);
}

void ManagerEntry::Reset() {
    for (auto it = containers.begin(); it != containers.end(); ++it) (*it)->vf05();
}

void ManagerEntry::RemoveColorFade(void* owner) {
    if (!containers.empty()) {
        ColorFadeContainer* color = static_cast<ColorFadeContainer*>(containers.at(4));
        if (color) color->RemoveByOwner(owner);
    }
}

int ManagerEntry::Matches(int type, int id, int mode) const {
    const ResourceContainer* routing = resource;
    if (!routing) return 0;
    switch (mode) {
    case 0:
        return routing->m_type == type && routing->m_id == id && !routing->m_alternate;
    case 1:
        return routing->m_type == type && routing->m_id == id && routing->m_alternate;
    }
    return 0;
}

void ManagerEntry::Forward12(void* owner) {
    for (auto it = containers.begin(); it != containers.end(); ++it) (*it)->vf12(owner);
}

void ManagerEntry::Stop(void* owner, int id) {
    for (auto it = containers.begin(); it != containers.end(); ++it) (*it)->vf04(owner, id);
}

void ManagerEntry::RemoveOwner(void* owner) {
    for (auto it = containers.begin(); it != containers.end(); ++it) (*it)->vf06(owner);
}

int ManagerEntry::HasDefaultTransform(void* owner) {
    for (auto it = containers.begin(); it != containers.end(); ++it) {
        if (*it && (*it)->vf18(owner)) return 1;
    }
    return 0;
}

int ManagerEntry::HasEffect(void* owner, int id) {
    for (auto it = containers.begin(); it != containers.end(); ++it) {
        if (*it && (*it)->vf17(owner, id)) return 1;
    }
    return 0;
}

const SpecEntry* SpecGroup::Find(const char* name) const {
    if (m_entries0c) {
        const unsigned int* offsets = reinterpret_cast<const unsigned int*>(reinterpret_cast<const unsigned char*>(this) + m_entries0c);
        for (unsigned short i = 0; i < m_entryNum0a; ++i) {
            unsigned int offset = offsets[i];
            if (!offset) continue;
            const SpecEntry* entry = reinterpret_cast<const SpecEntry*>(reinterpret_cast<const unsigned char*>(this) + offset);
            if (entry && _stricmp(name, entry->m_name04) == 0) return entry;
        }
    }
    return nullptr;
}

void Manager::Release() {
    Func49A0();
    Common::ReleaseFile(m_file);
    m_file = nullptr;
}

void Manager::Init() {
    Func49A0();
    Common::ReleaseFile(m_file);
    m_file = nullptr;
    m_file = Common::RequestFile("data/vfx/vfx_spec.ers", 0, 0x80);
}

void Manager::Func963C00(const MobVfxParam* param, int type, int id, int arg, short node) {
    if (type == 3) {
        const Battle::SkillTableEntry* skill = Battle::LookupSkillEntry(id, 0x40000);
        if (skill) {
            type = skill->GetVfxType();
            id = skill->m_skillId0a;
        }
    }
    for (auto it = m_entries.begin(); it != m_entries.end(); ++it) {
        ManagerEntry* entry = *it;
        if (entry->Matches(type, id, 0)) entry->Spawn(arg, node, param->m_owner08, param->m_effectId00);
    }
}

int Manager::GetIdByName(unsigned int type, const char* name) {
    const SpecFile* file = nullptr;
    if (m_file && m_file->IsLoaded()) file = static_cast<const SpecFile*>(m_file->GetData());
    if (!file) return 0;
    const SpecGroup* group = file->GetGroup(type);
    if (!group) return 0;
    const SpecEntry* entry = group->Find(name);
    if (!entry) return 0;
    return entry->m_id00;
}

Effect* Manager::FindEffect(IVfxOwner* owner, int mask) {
    for (auto it = m_entries.begin(); it != m_entries.end(); ++it) {
        if ((*it)->Selected(mask)) {
            Effect* effect = (*it)->FindEffect(owner, -1);
            if (effect) return effect;
        }
    }
    return nullptr;
}

EffectSfix32 Manager::GetFrame12(const std::vector<CreatedEffectRef>& effects, IVfxOwner* owner) {
    for (auto it = effects.begin(), end = effects.end(); it != end; ++it) {
        Effect* effect = it->effect;
        if (effect->vf23() == owner) {
            EffectSfix32 frame = effect->vf12(owner, -1);
            if (frame.value >= 0) return frame;
        }
    }
    return EffectSfix32(-1);
}

EffectSfix32 Manager::GetFrame11(const std::vector<CreatedEffectRef>& effects, IVfxOwner* owner) {
    for (auto it = effects.begin(), end = effects.end(); it != end; ++it) {
        Effect* effect = it->effect;
        if (effect->vf23() == owner) {
            EffectSfix32 frame = effect->vf11(owner, -1);
            if (frame.value >= 0) return frame;
        }
    }
    return EffectSfix32(-1);
}

int Manager::IsRequested(int type, int id, int alternate) {
    return FindContainer(type, id, alternate) != nullptr;
}

void Manager::SetFlag4(const MobVfxParam* param, int type, int id) {
    ManagerEntry* entry = FindEntry(type, id, 0);
    if (entry) entry->SetFlag4(param->m_owner08, param->m_effectId00);
}

void Manager::SetFlag4(int type) {
    for (auto it = m_entries.begin(), end = m_entries.end(); it != end; ++it) {
        ManagerEntry* entry = *it;
        if (entry->GetType() == type) entry->SetFlag4(nullptr, -1);
    }
}

void Manager::SetFlag4(IVfxOwner* owner) {
    std::for_each(m_entries.begin(), m_entries.end(), [owner](ManagerEntry* entry) {
        entry->SetFlag4(owner, -1);
    });
}

int Manager::IsReady(int type, int id, int alternate) {
    ResourceContainer* resource = FindContainer(type, id, alternate);
    if (!resource || resource->m_state == 0) return 1;
    return resource->m_state == 3;
}

int Manager::IsAllReady() {
    for (auto it = m_resources.begin(), end = m_resources.end(); it != end; ++it) {
        ResourceContainer* resource = *it;
        if (resource->m_state != 0 && resource->m_state != 3) return 0;
    }
    return 1;
}

void Manager::Update() {
    MonitorLock lock(m_monitor);
    const std::intptr_t has_queues = HasQueues();
    for (auto it = m_resources.begin(), end = m_resources.end(); it != end; ++it) {
        ResourceContainer* resource = *it;
        const int state = resource->m_state;
        resource->Update();
        if (state != 3 && resource->m_state == 3) {
            ManagerEntry* entry = XG_NEW ManagerEntry(resource);
            if (has_queues) entry->SetQueues(m_update_queue, m_draw_queue, m_context);
            m_entries.push_back(entry);
        }
    }
}

void Manager::Request(int type, int id, int pool_count, int set_current, unsigned int load_flags) {
    if (!m_file || !m_file->IsLoaded()) return;
    MonitorLock lock(m_monitor);
    ResourceContainer* resource = FindContainer(type, id, 0);
    if (!resource) {
        const SpecEntry* source = nullptr;
        const SpecFile* file = static_cast<const SpecFile*>(m_file->GetData());
        if (file) {
            const SpecGroup* group = file->GetGroup(type);
            if (group) {
                source = group->GetEntry(id);
                if (!source) return;
            }
        }
        resource = XG_NEW ResourceContainer(source);
        if (!resource) return;
        m_resources.push_back(resource);
        if (set_current && type == 1) m_current_id = id;
    }
    resource->Request(type, id, pool_count, load_flags);
    const std::intptr_t has_queues = HasQueues();
    for (auto it = m_entries.begin(), end = m_entries.end(); it != end; ++it) {
        ManagerEntry* entry = *it;
        entry->ReloadPools(resource);
        if (has_queues) entry->SetQueues(m_update_queue, m_draw_queue, m_context);
    }
}

void Manager::RequestByName(int type, const char* name, int pool_count, int set_current, unsigned int load_flags) {
    if (!m_file || !m_file->IsLoaded()) return;
    MonitorLock lock(m_monitor);
    const SpecFile* file = static_cast<const SpecFile*>(m_file->GetData());
    if (file) {
        const SpecGroup* group = file->GetGroup(type);
        if (group) {
            const SpecEntry* entry = group->Find(name);
            if (entry) Request(type, entry->m_id00, pool_count, set_current, load_flags);
        }
    }
}

void Manager::RequestAlternate(const AlternateSource* source, int type, int id) {
    if (!m_file || !m_file->IsLoaded()) return;
    MonitorLock lock(m_monitor);
    ResourceContainer* resource = FindContainer(type, id, 1);
    if (!resource) {
        resource = XG_NEW ResourceContainer(nullptr);
        if (!resource) return;
        m_resources.push_back(resource);
    }
    resource->RequestAlternate(source, type, id);
}

void Manager::Unload(int type, int id, bool is_skill) {
    Remove(type, id, is_skill, false);
}

void Manager::UnloadByName(int type, const char* name) {
    MonitorLock lock(m_monitor);
    if (m_file && m_file->IsLoaded()) {
        const SpecFile* file = static_cast<const SpecFile*>(m_file->GetData());
        if (file) {
            const SpecGroup* group = file->GetGroup(type);
            if (group) {
                const SpecEntry* entry = group->Find(name);
                if (entry) Remove(type, entry->m_id00, true, false);
            }
        }
    }
}

void Manager::UnloadAlternate(int type, int id, bool is_skill) {
    Remove(type, id, is_skill, true);
}

void Manager::Remove(int type, int id, bool is_skill, bool alternate) {
    MonitorLock lock(m_monitor);
    if (is_skill && type == 3) {
        const Battle::SkillTableEntry* skill = Battle::LookupSkillEntry(id, 0x40000);
        if (skill) {
            type = skill->GetVfxType();
            id = skill->m_skillId0a;
        }
    }
    const int preserve_alternate = alternate;
    for (auto it = m_resources.begin(), end = m_resources.end(); it != end; ++it) {
        ResourceContainer* resource = *it;
        if (resource->m_type == type && resource->m_id == id) {
            resource->Release(0, preserve_alternate);
            if (resource->m_state == 0) {
                for (auto entry = m_entries.begin(), last = m_entries.end(); entry != last; ++entry) {
                    ManagerEntry* candidate = *entry;
                    if (candidate->Matches(type, id, alternate)) {
                        delete candidate;
                        m_entries.erase(entry);
                        break;
                    }
                }
                delete resource;
                m_resources.erase(it);
            }
            break;
        }
    }
}

void Manager::Resume(int type) {
    for (auto it = m_entries.begin(), end = m_entries.end(); it != end; ++it) {
        ManagerEntry* entry = *it;
        if (entry->GetType() == type) entry->Resume(nullptr, -1);
    }
}

void Manager::SetValue5c(int value) {
    for (auto it = m_entries.begin(); it != m_entries.end(); ++it) (*it)->SetValue20(value);
    m_value5c = value;
}

void Manager::SetQueues(Job::QueuePrefix* update, Job::QueuePrefix* draw, void* context) {
    if (update && draw && context) {
        std::for_each(m_entries.begin(), m_entries.end(), [update, draw, context](ManagerEntry* entry) {
            entry->SetQueues(update, draw, context);
        });
        m_update_queue = update;
        m_draw_queue = draw;
        m_context = context;
    }
}

void Manager::ClearFlag4(const MobVfxParam* param, int type, int id) {
    ManagerEntry* entry = FindEntry(type, id, 0);
    if (entry) entry->ClearFlag4(param->m_owner08, param->m_effectId00);
}

void Manager::ClearFlag4(int type) {
    for (auto it = m_entries.begin(), end = m_entries.end(); it != end; ++it) {
        ManagerEntry* entry = *it;
        if (entry->GetType() == type) entry->ClearFlag4(nullptr, -1);
    }
}

void Manager::ClearFlag4(IVfxOwner* owner) {
    std::for_each(m_entries.begin(), m_entries.end(), [owner](ManagerEntry* entry) {
        entry->ClearFlag4(owner, -1);
    });
}

void Manager::Pause(int type) {
    for (auto it = m_entries.begin(), end = m_entries.end(); it != end; ++it) {
        ManagerEntry* entry = *it;
        if (entry->GetType() == type) entry->Pause(nullptr, -1);
    }
}

void Manager::Forward01() {
    std::for_each(m_entries.begin(), m_entries.end(), [](ManagerEntry* entry) {
        entry->Forward01();
    });
}

ResourceContainer* Manager::FindContainer(int type, int id, int alternate) {
    if (type == 3) {
        const Battle::SkillTableEntry* skill = Battle::LookupSkillEntry(id, 0x40000);
        if (skill) {
            type = skill->GetVfxType();
            id = skill->m_skillId0a;
        }
    }
    for (auto it = m_resources.begin(), end = m_resources.end(); it != end; ++it) {
        ResourceContainer* resource = *it;
        if (resource->m_type == type && resource->m_id == id && (alternate == 0) == (resource->m_alternate == 0)) return resource;
    }
    return nullptr;
}

ManagerEntry::ManagerEntry(ResourceContainer* source) : resource(source), m_value20(0), m_unknown24(0) {
    containers.push_back(XG_NEW ObjectContainer(source));
    containers.push_back(XG_NEW ParticleContainer(source));
    containers.push_back(XG_NEW TraceContainer(source));
    containers.push_back(XG_NEW LightContainer(source));
    containers.push_back(XG_NEW ColorFadeContainer(source));
    containers.push_back(XG_NEW MassiveParticlesContainer());
}

void ManagerEntry::Spawn(int arg, unsigned short node, void* owner, int id) {
    for (auto it = containers.begin(); it != containers.end(); ++it) (*it)->vf11(arg, node, owner, id);
}

Effect* ManagerEntry::FindEffect(void* owner, int id) {
    for (auto it = containers.begin(); it != containers.end(); ++it) {
        Effect* effect = (*it)->vf15(owner, id);
        if (effect) return effect;
    }
    return nullptr;
}

void ManagerEntry::SetFlag4(void* owner, int id) {
    for (auto it = containers.begin(); it != containers.end(); ++it) (*it)->vf10(owner, id);
}

void ManagerEntry::ReloadPools(ResourceContainer* source) {
    for (auto it = containers.begin(); it != containers.end(); ++it) (*it)->vf20(source);
}

void ManagerEntry::Resume(void* owner, int id) {
    for (auto it = containers.begin(); it != containers.end(); ++it) (*it)->vf07(owner, id);
}

void ManagerEntry::SetValue20(int value) {
    for (auto it = containers.begin(); it != containers.end(); ++it) (*it)->vf21(value);
    m_value20 = value;
}

void ManagerEntry::SetQueues(Job::QueuePrefix* update, Job::QueuePrefix* draw, void* context) {
    for (auto it = containers.begin(); it != containers.end(); ++it) (*it)->vf19(update, draw, context);
}

void ManagerEntry::ClearFlag4(void* owner, int id) {
    for (auto it = containers.begin(); it != containers.end(); ++it) (*it)->vf09(owner, id);
}

void ManagerEntry::Pause(void* owner, int id) {
    for (auto it = containers.begin(); it != containers.end(); ++it) (*it)->vf08(owner, id);
}

void ManagerEntry::Forward01() {
    std::for_each(containers.begin(), containers.end(), [](IContainer* container) { container->vf01(); });
}

// Where an effect of this entry starts: at the given place, at a bone of the
// owner or before the camera, and on the ground if the entry asks for it.
Eva::EmVector ManagerEntry::GetStartPosition(const SpawnEntry* entry, IVfxOwner* owner, float ground,
                                             const Eva::EmVector& place) {
    Eva::EmVector position = place;
    float height = ground;
    int bone = -1;
    int a = -1;
    int b = -1;
    int between = 0;
    const char* name = nullptr;
    if (entry->m_bone_name_offset) name = reinterpret_cast<const char*>(entry) + entry->m_bone_name_offset;
    if (owner && name) {
        if (FindOwnerBone(owner, name, &bone, &a, &b)) between = 1;
    }
    switch (entry->m_attach_type) {
    case kAttachBone:
        if (owner) GetOwnerBonePosition(&position, owner, bone, a, b, between);
        break;
    case kAttachCamera:
        PlaceBeforeCamera(&position);
        break;
    }
    position.w = 1.0f;
    if (entry->m_flags20 & kOnGround) {
        if (entry->m_flags20 & kFollowPosition) {
            EffectRayHit hit;
            const Eva::EmVector reach(2.0f, 2.0f, 2.0f, 2.0f);
            Eva::EmVector to = position - reach * Eva::EmMathConst::vY;
            Eva::EmVector from = position + reach * Eva::EmMathConst::vY;
            Eva::EmVector stop;
            Eva::EmVector normal;
            if (EffectCastRay(&from, &to, 0x1e, &stop, &normal, &hit)) {
                height = stop.y;
            } else {
                height = position.y - 3.0f;
            }
        }
        position.y = height;
    }
    return position;
}

// GUESS names: borrowed caller-only views for the existing query boundaries.
struct CameraManagerView {
    const Eva::EmCamera* GetScreenCamera(unsigned int screen);  // 0x1400b90a0
};
struct MapCameraView {
    const Eva::EmCamera* GetCamera();  // ICF 0x140022660
};
struct CameraProviderView {
    const Eva::EmCamera* GetCamera();  // 0x140376380
};
struct CameraLinkPrefix {
    unsigned char unknown00[0x88];
    CameraProviderView* camera;  // 0x88

    CameraProviderView* GetCamera() const { return camera; }
};
struct CameraStateView {
    unsigned char unknown00[0x18];
    CameraLinkPrefix* link;  // 0x18

    CameraLinkPrefix* GetLink() const { return link; }
    int GetFlag();  // ICF 0x1400431a0, C615 +0x0c int getter
    CameraProviderView* GetProvider() {
        CameraLinkPrefix* p = GetLink();
        return p ? p->GetCamera() : nullptr;
    }
};
static_assert(offsetof(CameraStateView, link) == 0x18, "borrowed camera link offset");
static_assert(offsetof(CameraLinkPrefix, camera) == 0x88, "borrowed camera provider offset");

extern CameraManagerView* dat_14157f168;
extern MapCameraView* dat_1415851c8;
extern CameraStateView* dat_1415681e0;

const Eva::EmCamera* Manager::GetCamera() {
    CameraManagerView* manager = dat_14157f168;
    if (manager) {
        unsigned int screen = 0;
        Common::GameRenderPass* render_pass =
            Singleton<Common::GameRenderPass>::GetInstancePtr();
        if (render_pass) screen = render_pass->GetDevidedScreenIndex();
        return manager->GetScreenCamera(screen);
    }
    MapCameraView* map = dat_1415851c8;
    if (map) return map->GetCamera();

    CameraStateView* state = dat_1415681e0;
    if (state) {
        CameraProviderView* camera = state->GetProvider();
        if (camera && state->GetFlag()) return camera->GetCamera();
    }
    return nullptr;
}

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
