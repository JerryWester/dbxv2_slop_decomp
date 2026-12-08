#include "Eva/EmMaterial.h"
#include "Eva/EmTechniqueNameMap.h"
#include "XG/MD5Policy.h"
#include <cstdint>
#include <memory>
#include <new>
#include <string.h>
#include <vector>

namespace XG {
namespace Eva {

enum EmResult : int {};

enum {
    CMD_SET_VERTEX_SHADER = 0x2b,
    CMD_SET_PIXEL_SHADER = 0x2c,
};

template <class T>
static inline void pushShaderCommand(EmDrawContext* context, unsigned int id, T* shader) {
    if (!shader) return;
    shader->AddRef();
    unsigned long long* cmd = context->m_ge_device_context.m_device.m_command_list->Allocate(2, 8);
    cmd[0] = (id << 16) | 2;
    cmd[1] = reinterpret_cast<unsigned long long>(shader);
}

// ---- EmTechnique ----

EmTechnique::EmTechnique(void*) {
    memset(m_name, 0, sizeof(m_name));
    m_vertex_shader = nullptr;
    m_pixel_shader = nullptr;
    m_unk28 = -1;
    m_vs_index = -1;
    m_ps_index = -1;
    m_driver_flag.Clear();
}

EmTechnique::~EmTechnique() {}

const EmVertexShader* EmTechnique::GetVertexShader() const { return m_vertex_shader; }

const EmPixelShader* EmTechnique::GetPixelShader() const { return m_pixel_shader; }

void EmTechnique::GetShaderDriverFlag(EmShaderDriverFlagSet& flags) const { flags = m_driver_flag; }

void EmTechnique::GetShaderIndex(int& vs, int& ps) const {
    vs = m_vs_index;
    ps = m_ps_index;
}

void EmTechnique::ApplyTechnique(EmDrawContext* context) {
    pushShaderCommand(context, CMD_SET_VERTEX_SHADER, m_vertex_shader->m_shader);
    pushShaderCommand(context, CMD_SET_PIXEL_SHADER, m_pixel_shader->m_shader);
}

void EmTechnique::ApplyVertexShader(EmDrawContext* context) {
    pushShaderCommand(context, CMD_SET_VERTEX_SHADER, m_vertex_shader->m_shader);
}

void EmTechnique::ApplyPixelShader(EmDrawContext* context) {
    pushShaderCommand(context, CMD_SET_PIXEL_SHADER, m_pixel_shader->m_shader);
}

// ---- EmShaderDriverFlagSet ----

void EmShaderDriverFlagSet::SetEnableMatrixId(EmShaderDriverMatrixId id) { m_matrix |= 1 << id; }

int EmShaderDriverFlagSet::GetEnableMatrixId(EmShaderDriverMatrixId id) const { return m_matrix & (1 << id); }

int EmShaderDriverFlagSet::IsExistMatrixId() const { return m_matrix; }

void EmShaderDriverFlagSet::SetEnableGlobalId(EmShaderDriverGlobalId id) { m_global |= 1 << id; }

int EmShaderDriverFlagSet::GetEnableGlobalId(EmShaderDriverGlobalId id) const { return m_global & (1 << id); }

int EmShaderDriverFlagSet::IsExistGlobalId() const { return m_global; }

void EmShaderDriverFlagSet::SetEnableVsId(EmShaderDriverVsId id) {
    int word = id >> 5;
    int bit = id - (word << 5);
    m_vs[word] |= 1 << (bit & 0xff);
}

int EmShaderDriverFlagSet::GetEnableVsId(EmShaderDriverVsId id) const {
    int word = id >> 5;
    int bit = id - (word << 5);
    return m_vs[word] & (1 << (bit & 0xff));
}

int EmShaderDriverFlagSet::IsExistVsId() const { return m_vs[1] | m_vs[0]; }

void EmShaderDriverFlagSet::SetEnablePsId(EmShaderDriverPsId id) {
    int word = id >> 5;
    int bit = id - (word << 5);
    m_ps[word] |= 1 << (bit & 0xff);
}

int EmShaderDriverFlagSet::GetEnablePsId(EmShaderDriverPsId id) const {
    int word = id >> 5;
    int bit = id - (word << 5);
    return m_ps[word] & (1 << (bit & 0xff));
}

int EmShaderDriverFlagSet::IsExistPsId() const { return m_ps[1] | m_ps[0]; }

// ---- EmTechniqueContainer ----

extern const char* const g_default_techniques[420];  // dat_180110530

void EmTechniqueContainer::ApplyTechnique(EmDrawContext* context, int index) {
    m_techniques[index]->ApplyTechnique(context);
}

void EmTechniqueContainer::Initialize() { CreateDefaultTechnique(); }

void EmTechniqueContainer::Finalize() { Release(); }

EmResult EmTechniqueContainer::Create(const void* data, unsigned int size, int user) {
    return CreateAdd(data, size, user);
}

void EmTechniqueContainer::CreateDefaultTechnique() {
    m_techniques.Reserve(421);
    for (int i = 0; i < 420; ++i) CreateAddTechnique(g_default_techniques[i]);
    CreateAddTechnique("> Color_VS\tColor_PS\t/MtxP WVP");
    m_user_start = m_techniques.m_count;
}

void EmTechniqueContainer::Release() {
    unsigned int count = m_techniques.m_count;
    for (unsigned int i = 0; i < count; ++i) {
        if (m_techniques[i]) {
            m_techniques[i]->Uninstantiate();
            m_techniques[i] = nullptr;
        }
    }
    m_techniques.m_count = 0;
    m_techniques.Reserve(1);
}

void EmTechniqueContainer::ReleaseUser() {
    if (m_user_start == (unsigned int)-1) return;
    for (unsigned int i = m_techniques.m_count - 1; i >= m_user_start; --i) {
        if (m_techniques[i]) {
            m_techniques[i]->Uninstantiate();
            m_techniques[i] = nullptr;
        }
    }
    m_techniques.Reserve(m_user_start);
}

EmResult EmTechniqueContainer::GetTechniqueData(int& index, EmShaderDriverFlagSet& flags, const char* name) const {
    int found = GetIndex(name);
    if (found < 0) return (EmResult)-3;
    index = found;
    m_techniques[found]->GetShaderDriverFlag(flags);
    return (EmResult)0;
}

int EmTechniqueContainer::GetIndex(const char* name) const {
    for (int i = m_techniques.m_count - 1; i >= 0; --i)
        if (_stricmp(m_techniques[i]->m_name, name) == 0) return i;
    return -1;
}

const char* EmTechniqueContainer::GetName(int index) const { return m_techniques[index]->m_name; }

EmTechniqueContainer* EmTechniqueContainer::Instantiate(const char*, int, const char*) { return GetInstance(); }

void EmTechniqueContainer::GetShaderIndex(int& vs, int& ps, int index) const {
    m_techniques[index]->GetShaderIndex(vs, ps);
}

void EmTechniqueContainer::ApplyVertexShader(EmDrawContext* context, int index) {
    m_techniques[index]->ApplyVertexShader(context);
}

void EmTechniqueContainer::ApplyPixelShader(EmDrawContext* context, int index) {
    m_techniques[index]->ApplyPixelShader(context);
}

// ---- EmTechniqueNameMap ----

namespace {

using TechniqueKeyHash = std::array<unsigned char, 16>;

struct TechniqueKeyEntry {
    char name[32];
    std::vector<unsigned char> key;
};

struct TechniqueKeyFileHeader {
    std::uint32_t signature;
    std::uint16_t byte_order;
    std::uint16_t reserved06;
    std::uint32_t reserved08;
    std::uint32_t id;
    std::uint32_t version;
    std::uint32_t default_size;
    std::uint32_t default_offset;
    std::uint32_t entry_count;
    std::uint32_t entries_offset;
};

struct TechniqueKeyFileEntry {
    TechniqueKeyHash hash;
    char name[32];
    std::uint32_t key_size;
    std::uint32_t key_offset;
};

}  // namespace

struct EmTechniqueKeyFormat {
    unsigned int version;
    std::vector<unsigned char> default_key;
    std::multimap<TechniqueKeyHash, TechniqueKeyEntry> entries;
};

EmTechniqueNameMap::EmTechniqueNameMap() = default;

EmTechniqueNameMap::EmTechniqueNameMap(const EmTechniqueNameMap& other) : EmTechniqueNameMap() {
    for (const auto& format : other.m_formats) {
        auto copy = std::make_unique<EmTechniqueKeyFormat>(*format.second);
        m_formats.emplace(format.first, copy.get());
        copy.release();
    }
}

EmTechniqueNameMap& EmTechniqueNameMap::operator=(const EmTechniqueNameMap& other) {
    if (this != &other) {
        EmTechniqueNameMap copy(other);
        m_formats.swap(copy.m_formats);
    }
    return *this;
}

EmTechniqueNameMap::~EmTechniqueNameMap() { Release(); }

__declspec(noinline) EmTechniqueNameMap* EmTechniqueNameMap::GetInstance() {
    static EmTechniqueNameMap instance;
    return &instance;
}

EmTechniqueNameMap* EmTechniqueNameMap::Instantiate(const char*, int, const char*) {
    return GetInstance();
}

EmResult EmTechniqueNameMap::CreateAdd(const void* data, unsigned int size, unsigned int* id) {
    constexpr auto invalid_file = static_cast<EmResult>(-4);
    constexpr auto unavailable = static_cast<EmResult>(-3);
    if (!data || size < sizeof(TechniqueKeyFileHeader))
        return invalid_file;

    TechniqueKeyFileHeader header;
    memcpy(&header, data, sizeof(header));
    if (header.byte_order != 0xfffe || header.signature != 0x54415423)
        return invalid_file;
    if (header.default_offset > size || header.default_size > size - header.default_offset ||
        header.entries_offset > size ||
        header.entry_count > (size - header.entries_offset) / sizeof(std::uint32_t))
        return invalid_file;

    const auto* bytes = static_cast<const unsigned char*>(data);
    try {
        auto format = std::make_unique<EmTechniqueKeyFormat>();
        format->version = header.version;
        const auto* default_key = bytes + header.default_offset;
        format->default_key.assign(default_key, default_key + header.default_size);
        const auto* offsets = bytes + header.entries_offset;
        for (unsigned int i = 0; i < header.entry_count; ++i) {
            std::uint32_t offset;
            memcpy(&offset, offsets + i * sizeof(offset), sizeof(offset));
            if (offset > size || sizeof(TechniqueKeyFileEntry) > size - offset)
                return invalid_file;

            TechniqueKeyFileEntry entry;
            memcpy(&entry, bytes + offset, sizeof(entry));
            const auto remaining = size - offset;
            if (!entry.key_size || entry.key_offset > remaining || entry.key_size > remaining - entry.key_offset)
                return invalid_file;

            auto it = format->entries.emplace(entry.hash, TechniqueKeyEntry{});
            strncpy(it->second.name, entry.name, sizeof(entry.name) - 1);
            const auto* key = bytes + offset + entry.key_offset;
            it->second.key.assign(key, key + entry.key_size);
        }

        if (!m_formats.emplace(header.id, format.get()).second)
            return unavailable;
        format.release();
    } catch (const std::bad_alloc&) {
        return unavailable;
    }
    if (id)
        *id = header.id;
    return static_cast<EmResult>(0);
}

__declspec(noinline) void EmTechniqueNameMap::Release() {
    for (const auto& format : m_formats)
        delete format.second;
    m_formats.clear();
}

void EmTechniqueNameMap::Finalize() { Release(); }

unsigned int EmTechniqueNameMap::GetKeyFormatVersion(unsigned int id) const {
    std::map<unsigned int, EmTechniqueKeyFormat*>::const_iterator it = m_formats.find(id);
    if (it != m_formats.end() && it->second) return it->second->version;
    return 0;
}

int EmTechniqueNameMap::QueryTechniqueName(const char** name, TechniqueKeyHash* hash,
                                          unsigned int id, const void* data, unsigned int size) const {
    if (!data || !size)
        return 0;
    auto found = m_formats.find(id);
    if (found == m_formats.end() || !found->second)
        return 0;
    const auto& format = *found->second;
    const auto full_size = format.default_key.size();
    if (size > full_size)
        return 0;

    const HashKeyFragment<const void*> fragments[] = {
        {data, size},
        {format.default_key.data() + size, full_size - size},
    };
    const unsigned int count = size == full_size ? 1 : 2;
    TechniqueKeyHash digest;
    MD5Policy::HashFunction(fragments, count, digest);
    if (hash)
        *hash = digest;
    const auto matches = format.entries.equal_range(digest);
    for (auto it = matches.first; it != matches.second; ++it) {
        const auto& entry = it->second;
        if (entry.key.size() != full_size)
            continue;
        // After matching the hash and size, retail accepts a match on either fragment.
        if (memcmp(entry.key.data(), data, size) == 0 ||
            (count == 2 && memcmp(entry.key.data() + size, fragments[1].data, fragments[1].size) == 0)) {
            *name = entry.name;
            return 1;
        }
    }
    return 0;
}

int EmTechniqueNameMap::QueryKeyData(const void** key, unsigned int* size, unsigned int id,
                                   const char* name, const TechniqueKeyHash* hash) const {
    if (!name)
        return 0;
    auto found = m_formats.find(id);
    if (found == m_formats.end() || !found->second)
        return 0;

    const auto& entries = found->second->entries;
    auto first = entries.begin();
    auto last = entries.end();
    if (hash) {
        auto matches = entries.equal_range(*hash);
        first = matches.first;
        last = matches.second;
    }
    for (auto it = first; it != last; ++it) {
        const auto& entry = it->second;
        if (strncmp(entry.name, name, sizeof(entry.name)) == 0) {
            *key = entry.key.data();
            *size = static_cast<unsigned int>(entry.key.size());
            return 1;
        }
    }
    *key = nullptr;
    *size = 0;
    return 0;
}

}  // namespace Eva
}  // namespace XG
