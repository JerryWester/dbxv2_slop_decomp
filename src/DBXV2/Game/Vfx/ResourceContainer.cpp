#include "XG/Heap.h"
#include "XG/HeapManager.h"
#include "Game/Vfx/Effect.h"
#include "Game/Vfx/ResourceContainer.h"
#include "Eva/EmMaterialContainer.h"
#include "Eva/EmTextureContainer.h"
#include "Game/Battle/CharacterFileHandle.h"
#include <cstdint>
#include <cstring>

namespace XG {
namespace Game {
namespace Vfx {

static_assert(offsetof(ResourceContainer, m_file) == 0x40, "ResourceContainer file offset");
static_assert(offsetof(ResourceContainer, m_objects) == 0x48, "ResourceContainer objects offset");
static_assert(offsetof(ResourceContainer, m_pool_count_a) == 0x108, "ResourceContainer pool count offset");
static_assert(sizeof(ResourceContainer) == 0x178, "ResourceContainer full allocation");

namespace {
// GUESS names: borrowed prefixes observed in the owned resource methods.
// File contents and external parsing remain opaque.
struct PoolElement {
    unsigned char unknown00[3];
    unsigned char name_count;
    unsigned int kinds_offset;
    unsigned int names_offset;
    signed char Kind(unsigned short index) const {
        if (!kinds_offset) return -1;
        if (index >= name_count) return -1;
        const signed char* kinds = reinterpret_cast<const signed char*>(this) + kinds_offset;
        return kinds[index];
    }
    const char* Name(unsigned short index) const {
        if (!names_offset) return nullptr;
        if (index >= name_count) return nullptr;
        const unsigned int* offsets = reinterpret_cast<const unsigned int*>(reinterpret_cast<const unsigned char*>(this) + names_offset);
        unsigned int offset = offsets[index];
        if (offset) return reinterpret_cast<const char*>(this) + offset;
        return nullptr;
    }
};
static_assert(sizeof(PoolElement) == 12, "owned subrecord stride");

struct LoadedArrayEntry {
    unsigned int offset;  // from this entry, 0 for none
    unsigned int unknown04;
};

struct LoadedArrayView {
    unsigned char unknown00[0x0c];
    int count;
    unsigned char unknown10[8];
    unsigned int entries_offset;
    const LoadedArrayEntry* Entries() const {
        return reinterpret_cast<const LoadedArrayEntry*>(reinterpret_cast<const unsigned char*>(this) + entries_offset);
    }
    const void* Entry(int index) const {
        if (index >= 0 && index < count) {
            const LoadedArrayEntry* entry = Entries() + index;
            if (entry->offset) return reinterpret_cast<const unsigned char*>(entry) + entry->offset;
        }
        return nullptr;
    }
};

struct PathSourceView {
    unsigned char unknown00[0x0c];
    unsigned int path_offset;
    const char* Path() const {
        if (!path_offset) return nullptr;
        return reinterpret_cast<const char*>(this) + path_offset;
    }
};
struct SkillPathView {
    unsigned char unknown00[0x0a];
    short skill_id;
    unsigned int flags;
    unsigned char unknown10[0x0c];
    unsigned int path_offset;

    // As in Vfx/Manager: the kind of the effect file of the skill.
    unsigned int GetSubtype() const {
        if (!(flags & 0xf00)) return 0;
        return ((flags >> 8) & 0xf) - 1;
    }
    int GetVfxType() const {
        unsigned int subtype = GetSubtype();
        if (subtype == 5) return 12;
        return subtype + 5;
    }
};
struct CharacterFilesView {
    const void* GetData(int index);  // 0x140113d60; C695 opaque caller view
};
extern CharacterFilesView* g_141568238;  // C695 pointer declaration only
extern const SkillPathView* sub_140263180(int id, int flag);
extern void sub_140262520(const SkillPathView* skill, char* directory, char* name);
extern void sub_140032a20(char* output, const char* format, ...);
extern int sub_140388490(const LightMotionResource* resource);

struct PoolRecord {
    ParticlePoolConfig config;  // 0x00
    unsigned char type;        // 0x10
    unsigned char unknown11[0x0d];
    unsigned short element_count;  // 0x1e
    unsigned int elements_offset;  // 0x20, relative to this record
    unsigned int collection_file;  // 0x24
    unsigned int material_file;    // 0x28
    unsigned int texture_file;     // 0x2c

    const PoolElement* GetElement(unsigned short index) const {
        if (elements_offset && index < element_count) {
            unsigned int offset = elements_offset + index * sizeof(PoolElement);
            if (offset) return reinterpret_cast<const PoolElement*>(reinterpret_cast<const unsigned char*>(this) + offset);
        }
        return nullptr;
    }
    const char* Text(unsigned int offset) const {
        if (!offset) return nullptr;
        return reinterpret_cast<const char*>(this) + offset;
    }
};

struct PoolFilePrefix {
    unsigned char unknown00[0x0c];
    unsigned short count;         // 0x0c
    unsigned short entry_count;  // 0x0e
    unsigned int records_offset;  // 0x10; relative to the file data
    unsigned int entry_offsets;   // 0x14; offsets are relative to file data

    const void* GetEntry(unsigned short index) const {
        if (entry_offsets && index < entry_count) {
            const unsigned int* offsets = reinterpret_cast<const unsigned int*>(reinterpret_cast<const unsigned char*>(this) + entry_offsets);
            unsigned int offset = offsets[index];
            if (offset) return reinterpret_cast<const unsigned char*>(this) + offset;
        }
        return nullptr;
    }
    const PoolRecord* GetRecord(unsigned short index) const {
        if (records_offset && index < count) {
            unsigned int offset = records_offset + index * sizeof(PoolRecord);
            if (offset) {
                return reinterpret_cast<const PoolRecord*>(
                    reinterpret_cast<const unsigned char*>(this) + offset);
            }
        }
        return nullptr;
    }
};

static_assert(sizeof(PoolRecord) == 0x30, "Pool record stride");
static_assert(offsetof(PoolRecord, type) == 0x10, "Pool record type offset");
static_assert(offsetof(PoolFilePrefix, count) == 0x0c, "Pool file count offset");
static_assert(offsetof(PoolFilePrefix, records_offset) == 0x10, "Pool file records offset");
}  // namespace

static_assert(offsetof(ResourceContainer, m_files) == 0xc0, "owned file table");
static_assert(offsetof(ResourceContainer, m_type) == 0x100, "owned routing type");
static_assert(offsetof(ResourceContainer, m_id) == 0x104, "owned routing id");
static_assert(offsetof(ResourceContainer, m_state) == 0x110, "owned loading state");
static_assert(offsetof(ResourceContainer, m_source) == 0x118, "owned borrowed source");
static_assert(offsetof(ResourceContainer, m_alternate) == 0x120, "owned alternate flag");
static_assert(offsetof(ResourceContainer, m_buffer) == 0x128, "owned allocation");
static_assert(offsetof(ResourceContainer, m_texture_resource) == 0x130, "owned texture member");

ResourceContainer::ResourceContainer(const void* source)
    : m_file(nullptr), m_files(9), m_material(nullptr), m_texture(nullptr),
      m_trace_material(nullptr), m_trace_texture(nullptr), m_type(-1), m_id(0),
      m_pool_count_a(0), m_pool_count_b(0), m_state(0), m_source(source),
      m_alternate(0), m_buffer(nullptr) {}

ResourceContainer::~ResourceContainer() {
    Release(1, 0);
}

void ResourceContainer::Release(int force, int preserve_alternate) {
    --m_pool_count_a;
    if (!force && m_pool_count_a > 0) return;
    for (auto it = m_objects.begin(); it != m_objects.end(); ++it) it->Release();
    m_objects.clear();
    for (auto it = m_particles.begin(); it != m_particles.end(); ++it) it->Release();
    m_particles.clear();
    for (auto it = m_traces.begin(); it != m_traces.end(); ++it) it->Release();
    m_traces.clear();
    for (auto it = m_light_motions.begin(); it != m_light_motions.end(); ++it) it->Release();
    m_light_motions.clear();
    for (auto it = m_color_fades.begin(); it != m_color_fades.end(); ++it) it->Release();
    m_color_fades.clear();
    if (m_material) {
        m_material->Uninstantiate();
        m_material = nullptr;
    }
    m_texture = nullptr;
    m_texture_resource.Release();
    if (m_trace_material) {
        m_trace_material->Uninstantiate();
        m_trace_material = nullptr;
    }
    if (m_trace_texture) {
        m_trace_texture->Uninstantiate();
        m_trace_texture = nullptr;
    }
    Battle::ReleaseCharacterFiles(&m_files);
    Common::ReleaseFile(m_file);
    m_file = nullptr;
    m_path.clear();
    m_pool_count_a = 0;
    m_state = 0;
    if (!preserve_alternate) m_alternate = 0;
    if (m_buffer) {
        delete m_buffer;
        m_buffer = nullptr;
    }
}

const void* ResourceContainer::GetEntry(int index) {
    if (m_file) {
        const PoolFilePrefix* data = static_cast<const PoolFilePrefix*>(m_file->GetData());
        if (data) return data->GetEntry(index);
    }
    return nullptr;
}

void ResourceContainer::Request(int type, int id, int pool_count, unsigned int load_flags) {
    if (!m_file) {
        std::string path;
        if (!BuildPath(path, type, id)) return;
        m_file = Common::RequestFile(path.c_str(), load_flags, 0x80);
        m_state = 1;
    }
    ++m_pool_count_a;
    m_pool_count_b = pool_count;
}

void ResourceContainer::RequestAlternate(const AlternateSource* source, int type, int id) {
    if (!source) return;
    m_alternate = 1;
    if (!m_buffer) {
        SpawnEntry* entry = XG_NEW SpawnEntry;
        m_buffer = entry;
        std::memset(entry, 0, sizeof(SpawnEntry));
        entry->m_motion_index = 0;
        entry->m_pad02 = 0;
        switch (source->m_kind00) {
        case 0:
            entry->m_attach_type = 0;
            break;
        case 1:
            entry->m_attach_type = 2;
            break;
        default:
            entry->m_attach_type = 0;
            break;
        }
        entry->m_pad04 = 0;
        entry->m_release_mode = 1;
        entry->m_pad06[0] = 0;
        entry->m_timer = 0;
        entry->m_motion_id = 0;
        entry->m_flags20 = 0;
        entry->m_offset_scale = 0.0f;
        entry->m_flags24 = 0;
        if (source->m_flags04 & 1) entry->m_flags20 |= 1;
        entry->m_scale28 = source->m_scale08;
        entry->m_scale2c = source->m_scale0c;
        entry->m_scale30 = source->m_scale10;
        entry->m_rot_x_min = 0.0f;
        entry->m_rot_x_max = 0.0f;
        entry->m_rot_y_min = 0.0f;
        entry->m_rot_y_max = 0.0f;
        entry->m_rot_z_min = 0.0f;
        entry->m_rot_z_max = 0.0f;
        entry->m_scale_min = 1.0f;
        entry->m_scale_max = 1.0f;
        entry->m_fade_near = 0.0f;
        entry->m_fade_far = 0.0f;
        entry->m_loop_start = 0;
        entry->m_loop_end = 0;
        entry->m_bone_name_offset = 0;
    }
    ++m_pool_count_a;
    m_state = 1;
    m_type = type;
    m_id = id;
}

void ResourceContainer::Update() {
    switch (m_state) {
    case 1: {
        if (m_alternate) {
            m_state = 3;
            return;
        }
        if (!m_file || !m_file->IsLoaded()) return;
        const PoolFilePrefix* data = static_cast<const PoolFilePrefix*>(m_file->GetData());
        for (unsigned short i = 0; i < data->count; ++i) {
            const PoolRecord* record = data->GetRecord(i);
            switch (record->type) {
            case 0: LoadObjects(record); break;
            case 1: LoadParticles(record); break;
            case 2: LoadTraces(record); break;
            case 3: LoadLightMotions(record); break;
            case 4: LoadColorFades(record); break;
            }
        }
        Battle::RequestCharacterFiles(&m_files);
        m_state = 2;
        break;
    }
    case 2:
        for (auto it = m_objects.begin(); it != m_objects.end(); ++it) it->Update();
        m_texture_resource.Update();
        if (!Battle::AreCharacterFilesReady(&m_files)) return;
        if (m_texture_resource.m_state != 0 && m_texture_resource.m_state != 3) return;
        for (auto it = m_objects.begin(); it != m_objects.end(); ++it) if (!it->IsReady()) return;
        for (auto it = m_particles.begin(); it != m_particles.end(); ++it) if (!it->IsReady()) return;
        for (auto it = m_traces.begin(); it != m_traces.end(); ++it) if (!it->IsReady()) return;
        for (auto it = m_light_motions.begin(); it != m_light_motions.end(); ++it) if (!sub_140388490(&*it)) return;
        for (auto it = m_color_fades.begin(); it != m_color_fades.end(); ++it) if (!it->IsReady()) return;
        ApplyLoadedFiles();
        m_state = 3;
        break;
    }
}

void ResourceContainer::ApplyLoadedFiles() {
    for (auto it = m_objects.begin(); it != m_objects.end(); ++it) it->Init();
    const void* data = Battle::GetLoadedCharacterFile(&m_files, 2);
    if (data) {
        const Battle::CharacterFileEntry* entry = Battle::GetCharacterFileEntry(&m_files, 2);
        m_material = Eva::EmMaterialContainer::Instantiate(nullptr, -1, nullptr, nullptr);
        m_material->Create(static_cast<const Eva::EMM_HEADER*>(data), entry->path);
    }
    m_texture = m_texture_resource.m_texture;
    for (unsigned int i = 0; i < m_particles.size(); ++i) {
        const void* record = nullptr;
        const LoadedArrayView* file = static_cast<const LoadedArrayView*>(Battle::GetLoadedCharacterFile(&m_files, 1));
        if (file) record = file->Entry(i);
        m_particles[i].Init(m_material, m_texture, record);
    }
    data = Battle::GetLoadedCharacterFile(&m_files, 5);
    if (data) {
        const Battle::CharacterFileEntry* entry = Battle::GetCharacterFileEntry(&m_files, 5);
        m_trace_material = Eva::EmMaterialContainer::Instantiate(nullptr, -1, nullptr, nullptr);
        m_trace_material->Create(static_cast<const Eva::EMM_HEADER*>(data), entry->path);
    }
    data = Battle::GetLoadedCharacterFile(&m_files, 6);
    if (data) {
        m_trace_texture = Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, static_cast<void*>(nullptr));
        m_trace_texture->Create(data, 0, 0);
        Battle::ResetCharacterFile(&m_files, 6);
    }
    for (unsigned int i = 0; i < m_traces.size(); ++i) {
        const void* record = nullptr;
        const LoadedArrayView* file = static_cast<const LoadedArrayView*>(Battle::GetLoadedCharacterFile(&m_files, 4));
        if (file) record = file->Entry(i);
        m_traces[i].Init(m_trace_material, m_trace_texture, record);
    }
    for (unsigned int i = 0; i < m_light_motions.size(); ++i) {
        const void* record = nullptr;
        const LoadedArrayView* file = static_cast<const LoadedArrayView*>(Battle::GetLoadedCharacterFile(&m_files, 7));
        if (file) record = file->Entry(i);
        m_light_motions[i].Create(static_cast<const Eva::EMA_HEADER*>(record));
    }
    for (unsigned int i = 0; i < m_color_fades.size(); ++i) {
        const void* record = nullptr;
        const LoadedArrayView* file = static_cast<const LoadedArrayView*>(Battle::GetLoadedCharacterFile(&m_files, 8));
        if (file) record = file->Entry(i);
        m_color_fades[i].Init(static_cast<const Eva::ColorFadeEffectDescription*>(record));
    }
}

void ResourceContainer::LoadColorFades(const void* raw) {
    const PoolRecord* record = static_cast<const PoolRecord*>(raw);
    if (m_color_fades.size() != 0) return;
    m_color_fades.resize(record->element_count);
    if (record->collection_file) {
        std::string path(m_path);
        path += record->Text(record->collection_file);
        Battle::SetCharacterFile(&m_files, 8, path.c_str(), 1, 0x80);
        return;
    }
    for (unsigned short i = 0; i < record->element_count; ++i) {
        const PoolElement* element = record->GetElement(i);
        for (unsigned short j = 0; j < element->name_count; ++j) {
            const char* name = element->Name(j);
            if (name) {
                std::string path(m_path);
                path += name;
                m_color_fades[i].Request(path.c_str());
            }
        }
    }
}

void ResourceContainer::LoadLightMotions(const void* raw) {
    const PoolRecord* record = static_cast<const PoolRecord*>(raw);
    if (m_light_motions.size() != 0) return;
    m_light_motions.resize(record->element_count);
    if (record->collection_file) {
        std::string path(m_path);
        path += record->Text(record->collection_file);
        Battle::SetCharacterFile(&m_files, 7, path.c_str(), 1, 0x80);
        return;
    }
    for (unsigned short i = 0; i < record->element_count; ++i) {
        const PoolElement* element = record->GetElement(i);
        for (unsigned short j = 0; j < element->name_count; ++j) {
            const char* name = element->Name(j);
            if (name) {
                std::string path(m_path);
                path += name;
                m_light_motions[i].Request(path.c_str());
            }
        }
    }
}

void ResourceContainer::LoadObjects(const void* raw) {
    const PoolRecord* record = static_cast<const PoolRecord*>(raw);
    if (m_objects.size() != 0) return;
    m_objects.resize(record->element_count);
    for (unsigned short i = 0; i < record->element_count; ++i) {
        const PoolElement* element = record->GetElement(i);
        int next = 3;
        for (unsigned short j = 0; j < element->name_count; ++j) {
            const char* name = element->Name(j);
            if (name) {
                std::string path(m_path);
                path += name;
                int index = -1;
                switch (element->Kind(j)) {
                case 0: index = 0; break;
                case 1: index = 1; break;
                case 2: index = 2; break;
                case 3: index = next++; break;
                }
                if (index < 0) continue;
                m_objects[i].Request(path.c_str(), index);
            }
        }
    }
}

void ResourceContainer::LoadParticles(const void* raw) {
    const PoolRecord* record = static_cast<const PoolRecord*>(raw);
    if (m_particles.size() != 0) return;
    if (record->material_file) {
        std::string path(m_path);
        path += record->Text(record->material_file);
        Battle::SetCharacterFile(&m_files, 2, path.c_str(), 1, 0x80);
    }
    if (record->texture_file) {
        std::string path(m_path);
        path += record->Text(record->texture_file);
        m_texture_resource.Request(path.c_str(), 0, 0x80);
    }
    m_particles.resize(record->element_count);
    if (record->collection_file) {
        std::string path(m_path);
        path += record->Text(record->collection_file);
        Battle::SetCharacterFile(&m_files, 1, path.c_str(), 1, 0x80);
        return;
    }
    for (unsigned short i = 0; i < record->element_count; ++i) {
        const PoolElement* element = record->GetElement(i);
        for (unsigned short j = 0; j < element->name_count; ++j) {
            if (element->Kind(j) == 4) {
                const char* name = element->Name(j);
                if (name) {
                    std::string path(m_path);
                    path += name;
                    m_particles[i].Request(path.c_str());
                }
            }
        }
    }
}

void ResourceContainer::LoadTraces(const void* raw) {
    const PoolRecord* record = static_cast<const PoolRecord*>(raw);
    if (m_traces.size() != 0) return;
    if (record->material_file) {
        std::string path(m_path);
        path += record->Text(record->material_file);
        Battle::SetCharacterFile(&m_files, 5, path.c_str(), 1, 0x80);
    }
    if (record->texture_file) {
        std::string path(m_path);
        path += record->Text(record->texture_file);
        Battle::SetCharacterFile(&m_files, 6, path.c_str(), 1, 0x80);
    }
    m_traces.resize(record->element_count);
    if (record->collection_file) {
        std::string path(m_path);
        path += record->Text(record->collection_file);
        Battle::SetCharacterFile(&m_files, 4, path.c_str(), 1, 0x80);
        return;
    }
    for (unsigned short i = 0; i < record->element_count; ++i) {
        const PoolElement* element = record->GetElement(i);
        for (unsigned short j = 0; j < element->name_count; ++j) {
            if (element->Kind(j) == 5) {
                const char* name = element->Name(j);
                if (name) {
                    std::string path(m_path);
                    path += name;
                    m_traces[i].Request(path.c_str());
                }
            }
        }
    }
}

int ResourceContainer::BuildPath(std::string& path, int type, int id) {
    if (m_source) {
        const PathSourceView* source = static_cast<const PathSourceView*>(m_source);
        if (!source->Path()) return 0;
        path.assign("data/vfx/", 9);
        path += static_cast<const PathSourceView*>(m_source)->Path();
    } else {
        if (type != 3) return 0;
        const SkillPathView* skill = sub_140263180(id, 0x40000);
        if (!skill) return 0;
        const void* files = g_141568238->GetData(1);
        char directory[0x80];
        if (files && skill->path_offset && reinterpret_cast<const unsigned char*>(files) + skill->path_offset) {
            const char* name = reinterpret_cast<const char*>(files) + skill->path_offset;
            sub_140032a20(directory, "data/skill/%s/", name);
            std::string suffix(name);
            suffix.erase(0, 4);
            path += directory;
            path += suffix;
            path += ".eepk";
        } else {
            char name[0x20];
            sub_140262520(skill, directory, name);
            path += directory;
            path += name;
            path += ".eepk";
        }
        type = skill->GetVfxType();
        id = skill->skill_id;
    }
    m_type = type;
    m_id = id;
    m_path = path;
    m_name = path;
    std::size_t slash = m_path.rfind("/");
    if (slash != std::string::npos) {
        m_path.erase(slash + 1);
        m_name.erase(0, slash + 1);
    }
    std::size_t dot = m_name.rfind(".");
    if (dot != std::string::npos) m_name.erase(dot);
    return 1;
}

const ParticlePoolConfig* ResourceContainer::GetParticlePoolConfig(bool flag) {
    const ParticlePoolConfig* result = nullptr;
    const PoolFilePrefix* data = static_cast<const PoolFilePrefix*>(m_file->GetData());
    if (data) {
        for (unsigned short i = 0; i < data->count; ++i) {
            const PoolRecord* record = data->GetRecord(i);
            if (record->type == static_cast<unsigned char>(flag)) {
                result = &record->config;
                break;
            }
        }
    }
    return result;
}

unsigned int ResourceContainer::GetPoolSize(unsigned char type) {
    unsigned int size = 8;
    const PoolFilePrefix* data = static_cast<const PoolFilePrefix*>(m_file->GetData());
    if (data) {
        for (unsigned short i = 0; i < data->count; ++i) {
            const PoolRecord* record = data->GetRecord(i);
            if (record->type == type) {
                if (record->config.m_count0 > 0) {
                    size = record->config.m_count0;
                }
                break;
            }
        }
    }
    return size;
}

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
