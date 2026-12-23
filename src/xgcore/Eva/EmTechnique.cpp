#include "Eva/EmMaterial.h"
#include "Eva/EmTechniqueNameMap.h"
#include "Eva/EmShader.h"
#include "Eva/EmTraceEngine.h"
#include "XG/Heap.h"
#include "XG/MD5Policy.h"
#include <memory>
#include <string.h>
#include <vector>

namespace XG {
namespace Eva {
class EmTechniqueKeyFormat;
}  // namespace Eva
}  // namespace XG

// Called in retail, not expanded.
extern template void std::_Tree<std::_Tmap_traits<
    unsigned int, XG::Eva::EmTechniqueKeyFormat*, std::less<unsigned int>,
    std::allocator<std::pair<const unsigned int, XG::Eva::EmTechniqueKeyFormat*>>, false>>::clear() noexcept;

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
    m_unk28 = -1;
    m_vs_index = -1;
    m_ps_index = -1;
    m_vertex_shader = nullptr;
    m_pixel_shader = nullptr;
    m_driver_flag.Clear();
}

EmTechnique::~EmTechnique() {}

EmTechnique* EmTechnique::Instantiate(const char* name, int line, const char* file, void* allocator) {
    return new (name, line, file) EmTechnique(allocator);
}

EmResult EmTechnique::Create(const char* name, int user, int vs, int ps, EmShaderDriverFlagSet& flags) {
    strncpy(m_name, name, sizeof(m_name) - 1);
    m_unk28 = user;
    m_ps_index = ps;
    m_vs_index = vs;
    m_vertex_shader = EmVsContainer::GetInstance()->m_shaders[vs];
    m_pixel_shader = EmPsContainer::GetInstance()->m_shaders[ps];
    m_driver_flag = flags;
    return (EmResult)0;
}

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

EmTechniqueContainer::EmTechniqueContainer() {
    unsigned int capacity = 61;
    m_techniques.m_data = XG_NEW EmTechnique*[capacity];
    m_techniques.m_capacity = capacity;
    m_techniques.m_count = 0;
    m_unk18 = 4;
    m_user_start = (unsigned int)-1;
}

EmTechniqueContainer::~EmTechniqueContainer() {
    Release();
    if (m_techniques.m_data) delete[] m_techniques.m_data;
}

EmTechniqueContainer* EmTechniqueContainer::GetInstance() {
    static EmTechniqueContainer instance;
    return &instance;
}

template <class T>
static inline void appendTechnique(EmPtrArray<T>& techniques, T* technique) {
    if (techniques.m_count == techniques.m_capacity) techniques.Reserve(techniques.m_capacity * 2);
    techniques.m_data[techniques.m_count] = technique;
    ++techniques.m_count;
}

__declspec(noinline) EmResult EmTechniqueContainer::CreateAddTechnique(const char* setting) {
    EmShaderDriverFlagSet flags;
    flags.Clear();
    int vs;
    int ps;
    char name[0x20];
    EmResult result = analyseSettingString(name, vs, ps, flags, setting);
    if (result != 0) return result;
    EmTechnique* technique = XG_NEW EmTechnique(nullptr);
    technique->Create(name, m_techniques.m_count, vs, ps, flags);
    appendTechnique(m_techniques, technique);
    return (EmResult)0;
}

// One line of a text technique list, without its line break.
static char* readSettingLine(char* buffer, const char* data, int& pos, unsigned int size) {
    int left = 0x200;
    char* p = buffer;
    int length = 0;
    for (; left > 1; --left) {
        if (pos >= size) break;
        char c = data[pos++];
        if (!c) break;
        if (length > 0) {
            if (c == '\r') {
                ++pos;
                break;
            }
            if (c == '\n') break;
        }
        *p++ = c;
        ++length;
        if (c == '\r') {
            ++pos;
            break;
        }
        if (c == '\n') break;
    }
    if (p != buffer) *p = '\0';
    return p != buffer ? buffer : nullptr;
}

// Header of a binary technique list: a table of offsets to setting strings.
struct EmTechniqueListHeader {
    unsigned int unk00[3];
    unsigned int count;    // 0x0c
    unsigned int offsets;  // 0x10
};

EmResult EmTechniqueContainer::CreateAdd(const void* data, unsigned int size, int user) {
    static char s_setting[0x200];
    const char* bytes = static_cast<const char*>(data);
    int pos = 0;
    if (user) {
        const EmTechniqueListHeader* header = static_cast<const EmTechniqueListHeader*>(data);
        const unsigned int* offset = reinterpret_cast<const unsigned int*>(bytes + header->offsets);
        for (int i = 0; i < header->count; ++i) {
            const char* setting = bytes + *offset++;
            strncpy(s_setting, setting, sizeof(s_setting) - 1);
            EmResult result = CreateAddTechnique(s_setting);
            if (result != 0) return result;
        }
    } else {
        while (readSettingLine(s_setting, bytes, pos, size)) {
            EmResult result = CreateAddTechnique(s_setting);
            if (result != 0) return result;
        }
    }
    return (EmResult)0;
}

static const char SETTING_DELIMITERS[] = " \t\r\n";

extern const EmShaderDriverInfo g_shader_driver_matrix_info[10];    // dat_180112b40
extern const EmShaderDriverInfo g_shader_driver_global_info[0x16];  // dat_180112810
extern const EmShaderDriverInfo g_shader_driver_vs_info[0x25];      // dat_1801131d0
extern const EmShaderDriverInfo g_shader_driver_ps_info[0x24];      // dat_180112cc0

static inline int findDriver(const EmShaderDriverInfo* table, int count, const char* name) {
    for (int i = 0; i < count; ++i)
        if (_stricmp(name, table[i].name) == 0) return i;
    return -1;
}

EmResult EmTechniqueContainer::analyseSettingString(char* name, int& vs, int& ps, EmShaderDriverFlagSet& flags,
                                                   const char* setting) {
    if (!setting) return (EmResult)-3;
    char buffer[0x200];
    memset(buffer, 0, sizeof(buffer));
    strncpy(buffer, setting, sizeof(buffer) - 1);
    flags.Clear();
    char* token = strtok(buffer, SETTING_DELIMITERS);
    if (!token) return (EmResult)-3;
    strncpy(name, token, 0x20);
    token = strtok(nullptr, SETTING_DELIMITERS);
    if (!token) return (EmResult)-3;
    vs = EmVsContainer::GetInstance()->GetIndex(token);
    if (vs < 0) return (EmResult)vs;
    token = strtok(nullptr, SETTING_DELIMITERS);
    if (!token) return (EmResult)-3;
    ps = EmPsContainer::GetInstance()->GetIndex(token);
    if (ps < 0) return (EmResult)ps;
    token = strtok(nullptr, SETTING_DELIMITERS);
    if (!token) return (EmResult)0;
    int category = -1;
    do {
        if (*token == '/') {
            ++token;
            if (strncmp(token, "MtxP", 4) == 0)
                category = 0;
            else if (strncmp(token, "GblP", 4) == 0)
                category = 1;
            else if (strncmp(token, "VsP", 4) == 0)
                category = 2;
            else if (strncmp(token, "PsP", 4) == 0)
                category = 3;
            token = strtok(nullptr, SETTING_DELIMITERS);
            if (!token) return (EmResult)-4;
        }
        int id;
        if (category == 0) {
            id = findDriver(g_shader_driver_matrix_info, 10, token);
            if (id < 0) return (EmResult)-4;
            flags.SetEnableMatrixId((EmShaderDriverMatrixId)id);
        } else if (category == 1) {
            id = findDriver(g_shader_driver_global_info, 0x16, token);
            if (id < 0) return (EmResult)-4;
            flags.SetEnableGlobalId((EmShaderDriverGlobalId)id);
        } else if (category == 2) {
            id = findDriver(g_shader_driver_vs_info, 0x25, token);
            if (id < 0) return (EmResult)-4;
            flags.SetEnableVsId((EmShaderDriverVsId)id);
        } else if (category == 3) {
            id = findDriver(g_shader_driver_ps_info, 0x24, token);
            if (id < 0) return (EmResult)-4;
            flags.SetEnablePsId((EmShaderDriverPsId)id);
        } else {
            return (EmResult)-4;
        }
        token = strtok(nullptr, SETTING_DELIMITERS);
    } while (token);
    return (EmResult)0;
}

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

typedef std::array<unsigned char, 16> TechniqueKeyHash;
typedef HashKeyFragment<const void*> TechniqueKeyFragment;

// The file of technique names (signature "#TAT"). All offsets of the header
// count from its start, key_offset of an entry from the start of the entry.
struct TechniqueKeyFileHeader {
    unsigned int signature;       // 0x00
    unsigned short byte_order;    // 0x04 0xfffe
    unsigned short unk06;         // 0x06
    unsigned int unk08;           // 0x08
    unsigned int id;              // 0x0c
    unsigned int version;         // 0x10
    unsigned int default_size;    // 0x14
    unsigned int default_offset;  // 0x18
    unsigned int entry_count;     // 0x1c
    unsigned int entries_offset;  // 0x20 one offset for each entry
};

struct TechniqueKeyFileEntry {
    TechniqueKeyHash hash;    // 0x00
    char name[0x20];          // 0x10
    unsigned int key_size;    // 0x30
    unsigned int key_offset;  // 0x34
};

// GUESS: the names of the three classes below; the layouts are from the code.

// The name of a technique and the key it was made for.
struct EmTechniqueKeyEntry {
    EmTechniqueKeyEntry(const char* name_, const void* key_, unsigned int size_) : name(), key(), size(size_) {
        strncpy(name, name_, sizeof(name) - 1);
        unsigned char* copy = XG_NEW_ALIGNED(16) unsigned char[size_];
        memcpy(copy, key_, size_);
        key.reset(copy);
    }

    char name[0x20];                       // 0x00
    std::unique_ptr<unsigned char[]> key;  // 0x20
    unsigned int size;                     // 0x28
};

// The pieces of a key that are hashed one after the other.
struct EmTechniqueKeyFragments {
    EmTechniqueKeyFragments() : count(0) {}
    explicit EmTechniqueKeyFragments(unsigned int count_)
        : fragments(XG_NEW_ALIGNED(16) TechniqueKeyFragment[count_]), count(count_) {}
    EmTechniqueKeyFragments(EmTechniqueKeyFragments&& other)
        : fragments(std::move(other.fragments)), count(other.count) {}

    std::unique_ptr<TechniqueKeyFragment[]> fragments;  // 0x00
    unsigned int count;                                 // 0x08
};

// The names of one key format: the hash of a key leads to the technique.
class EmTechniqueKeyFormat {
public:
    typedef std::multimap<TechniqueKeyHash, EmTechniqueKeyEntry*, std::less<TechniqueKeyHash>,
                          FixedSizeNodeAllocator<std::pair<const TechniqueKeyHash, EmTechniqueKeyEntry*>>>
        EntryMap;

    EmTechniqueKeyFormat(unsigned int version, const void* default_key, unsigned int default_size,
                         unsigned int entry_count);
    ~EmTechniqueKeyFormat();

    int Add(const TechniqueKeyHash& hash, const char* name, const void* key, unsigned int size);
    static EmTechniqueKeyFragments MakeFragments(const void* key, unsigned int size,
                                                 const EmTechniqueKeyFormat& format, unsigned int& total_size);

    unsigned int m_version;                          // 0x00
    std::unique_ptr<unsigned char[]> m_default_key;  // 0x08 completes a key that is too short
    unsigned int m_default_size;                     // 0x10
    FixedSizeAllocator m_entry_pool;                 // 0x18
    FixedSizeAllocator m_node_pool;                  // 0x70
    EntryMap m_entries;                              // 0xc8
};

EmTechniqueKeyFormat::EmTechniqueKeyFormat(unsigned int version, const void* default_key, unsigned int default_size,
                                           unsigned int entry_count)
    : m_version(version),
      m_default_size(default_size),
      m_entry_pool(FixedSizeAllocatorDesc(sizeof(EmTechniqueKeyEntry), entry_count, 8), FixedSizeAllocatorPoolBuf()),
      m_node_pool(FixedSizeAllocatorDesc(0x38, static_cast<size_t>(entry_count) + 2, 8), FixedSizeAllocatorPoolBuf()),
      m_entries(std::less<TechniqueKeyHash>(), EntryMap::allocator_type(&m_node_pool)) {
    unsigned char* copy = XG_NEW_ALIGNED(16) unsigned char[default_size];
    memcpy(copy, default_key, default_size);
    m_default_key.reset(copy);
}

EmTechniqueKeyFormat::~EmTechniqueKeyFormat() {
    for (EntryMap::iterator it = m_entries.begin(); it != m_entries.end(); ++it) {
        EmTechniqueKeyEntry* entry = it->second;
        if (entry) {
            entry->~EmTechniqueKeyEntry();
            m_entry_pool.Deallocate(entry);
        }
    }
}

int EmTechniqueKeyFormat::Add(const TechniqueKeyHash& hash, const char* name, const void* key, unsigned int size) {
    EmTechniqueKeyEntry* entry = nullptr;
    if (name && key && size) {
        void* memory = m_entry_pool.Allocate();
        if (memory) entry = ::new (memory) EmTechniqueKeyEntry(name, key, size);
    }
    if (!entry) return 0;
    m_entries.emplace(hash, entry);
    return 1;
}

// The key itself and, if it is shorter than the default key, the rest of that.
EmTechniqueKeyFragments EmTechniqueKeyFormat::MakeFragments(const void* key, unsigned int size,
                                                            const EmTechniqueKeyFormat& format,
                                                            unsigned int& total_size) {
    if (!key || !size || size > format.m_default_size) return EmTechniqueKeyFragments();
    unsigned int rest = format.m_default_size - size;
    if (rest) {
        EmTechniqueKeyFragments result(2);
        result.fragments[0] = TechniqueKeyFragment(key, size);
        result.fragments[1] = TechniqueKeyFragment(format.m_default_key.get() + size, rest);
        total_size = size + rest;
        return result;
    }
    EmTechniqueKeyFragments result(1);
    result.fragments[0] = TechniqueKeyFragment(key, size);
    total_size = size;
    return result;
}

EmTechniqueNameMap::EmTechniqueNameMap() {}

EmTechniqueNameMap::~EmTechniqueNameMap() { Release(); }

__declspec(noinline) EmTechniqueNameMap* EmTechniqueNameMap::GetInstance() {
    static EmTechniqueNameMap instance;
    return &instance;
}

EmTechniqueNameMap* EmTechniqueNameMap::Instantiate(const char*, int, const char*) {
    return GetInstance();
}

EmResult EmTechniqueNameMap::CreateAdd(const void* data, unsigned int size, unsigned int* id) {
    const unsigned char* base = static_cast<const unsigned char*>(data);
    const TechniqueKeyFileHeader* header = static_cast<const TechniqueKeyFileHeader*>(data);
    if (header->byte_order != 0xfffe) return (EmResult)-4;
    const char signature[4] = {'#', 'T', 'A', 'T'};
    if (header->signature != *reinterpret_cast<const unsigned int*>(signature)) return (EmResult)-4;

    const unsigned char* default_key = base + header->default_offset;
    std::unique_ptr<EmTechniqueKeyFormat> format(XG_NEW_ALIGNED(16) EmTechniqueKeyFormat(
        header->version, default_key, header->default_size, header->entry_count));
    if (!format) return (EmResult)-3;
    const unsigned int* offsets = reinterpret_cast<const unsigned int*>(base + header->entries_offset);
    for (unsigned int i = 0; i < header->entry_count; ++i) {
        const TechniqueKeyFileEntry* entry = reinterpret_cast<const TechniqueKeyFileEntry*>(base + offsets[i]);
        const unsigned char* key = reinterpret_cast<const unsigned char*>(entry) + entry->key_offset;
        TechniqueKeyHash hash = entry->hash;
        if (!format->Add(hash, entry->name, key, entry->key_size)) return (EmResult)-4;
    }
    if (!m_formats.emplace(header->id, format.release()).second) return (EmResult)-3;
    if (id) *id = header->id;
    return (EmResult)0;
}

__declspec(noinline) void EmTechniqueNameMap::Release() {
    for (const auto& format : m_formats) delete format.second;
    m_formats.clear();
}

void EmTechniqueNameMap::Finalize() { Release(); }

unsigned int EmTechniqueNameMap::GetKeyFormatVersion(unsigned int id) const {
    std::map<unsigned int, EmTechniqueKeyFormat*>::const_iterator it = m_formats.find(id);
    if (it != m_formats.end() && it->second) return it->second->m_version;
    return 0;
}

int EmTechniqueNameMap::QueryTechniqueName(const char** name, TechniqueKeyHash* hash, unsigned int id,
                                           const void* data, unsigned int size) const {
    if (!data || !size) return 0;
    std::map<unsigned int, EmTechniqueKeyFormat*>::const_iterator found = m_formats.find(id);
    if (found == m_formats.end()) return 0;
    EmTechniqueKeyFormat* format = found->second;
    if (!format) return 0;

    EmTechniqueKeyFormat::EntryMap& entries = format->m_entries;
    unsigned int total_size = 0;
    EmTechniqueKeyFragments key = EmTechniqueKeyFormat::MakeFragments(data, size, *format, total_size);
    if (!key.fragments) return 0;
    TechniqueKeyHash digest = {};
    MD5Policy::HashFunction(key.fragments.get(), key.count, digest);
    if (hash) *hash = digest;
    std::pair<EmTechniqueKeyFormat::EntryMap::iterator, EmTechniqueKeyFormat::EntryMap::iterator> range =
        entries.equal_range(digest);
    for (; range.first != range.second; ++range.first) {
        const EmTechniqueKeyEntry* entry = range.first->second;
        if (!entry || entry->size != total_size) continue;
        const unsigned char* entry_key = entry->key.get();
        size_t end = 0;
        // One equal piece is enough, as the hash is the same.
        for (unsigned int i = 0; i < key.count; ++i) {
            const TechniqueKeyFragment& fragment = key.fragments[i];
            size_t begin = end;
            end += fragment.size;
            if (end > entry->size) break;
            if (memcmp(entry_key + begin, fragment.data, fragment.size) == 0) {
                *name = entry->name;
                return 1;
            }
        }
    }
    return 0;
}

int EmTechniqueNameMap::QueryKeyData(const void** key, unsigned int* size, unsigned int id, const char* name,
                                     const TechniqueKeyHash* hash) const {
    if (!name) return 0;
    std::map<unsigned int, EmTechniqueKeyFormat*>::const_iterator found = m_formats.find(id);
    if (found == m_formats.end()) return 0;
    EmTechniqueKeyFormat* format = found->second;
    if (!format) return 0;

    EmTechniqueKeyFormat::EntryMap& entries = format->m_entries;
    EmTechniqueKeyFormat::EntryMap::iterator last = entries.end();
    EmTechniqueKeyFormat::EntryMap::iterator it = entries.begin();
    if (hash) {
        std::pair<EmTechniqueKeyFormat::EntryMap::iterator, EmTechniqueKeyFormat::EntryMap::iterator> range =
            entries.equal_range(*hash);
        it = range.first;
        last = range.second;
    }
    for (; it != last; ++it) {
        if (it->second && strncmp(it->second->name, name, sizeof(it->second->name)) == 0) {
            *key = it->second->key.get();
            *size = it->second->size;
            return 1;
        }
    }
    *key = nullptr;
    *size = 0;
    return 0;
}

}  // namespace Eva
}  // namespace XG
