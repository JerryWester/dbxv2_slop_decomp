#include "Game/Common/Message/File.h"
#include "XG/Heap.h"
#include <cstring>
#include <cwchar>
#include <string>

// The game calls these members instead of expanding them.
namespace std {
extern template basic_string<char>::basic_string(const char*);  // 0x14013c5c0
extern template basic_string<wchar_t>::basic_string(const wchar_t*);  // 0x1401ca950
}

namespace XG {
namespace Game {
namespace Common {
namespace Message {

class OverrideMgr {
public:
    static OverrideMgr* GetInstance();
    const wchar_t* Find(const wchar_t* key);
};

File::File() : m_data(nullptr) {}

inline File::~File() {
    m_data = nullptr;
}

static __forceinline const MsgNameEntry* getNameTable(const MsgData* self) {
    return reinterpret_cast<const MsgNameEntry*>(reinterpret_cast<const char*>(self) + self->name_table_offset);
}

// The entry of a table that starts at an offset of the file.
template <typename T>
static __forceinline const T* getEntry(const MsgData* self, unsigned int offset, unsigned int index) {
    return reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset + index * sizeof(T));
}

static __forceinline const MsgTextList* getTextTable(const MsgData* self) {
    return reinterpret_cast<const MsgTextList*>(reinterpret_cast<const char*>(self) + self->text_table_offset);
}

const void* MsgData::GetName(const MsgData* data, unsigned int index) {
    return reinterpret_cast<const char*>(data) + getNameTable(data)[index].offset;
}

int MsgData::IsUtf16(const MsgData* data) {
    return data->is_utf16;
}

const wchar_t* MsgData::GetTextW(const MsgData* data, const wchar_t* name, unsigned int sub_index) {
    unsigned int idx = FindEntryW(data, name);
    if (idx >= data->count) {
        return nullptr;
    }
    const char* base = reinterpret_cast<const char*>(data);
    const MsgTextList* lists = getTextTable(data);
    const MsgTextEntry* entries = reinterpret_cast<const MsgTextEntry*>(base + lists[idx].offset);
    return reinterpret_cast<const wchar_t*>(base + entries[sub_index].offset);
}

const void* MsgData::GetText(const MsgData* data, unsigned int index, unsigned int sub_index) {
    const char* base = reinterpret_cast<const char*>(data);
    const MsgTextEntry* entries = reinterpret_cast<const MsgTextEntry*>(base + getTextTable(data)[index].offset);
    return base + entries[sub_index].offset;
}

const char* MsgData::GetTextA(const MsgData* data, const char* name, unsigned int sub_index) {
    unsigned int idx = FindEntryA(data, name);
    if (idx >= data->count) {
        return nullptr;
    }
    const char* base = reinterpret_cast<const char*>(data);
    const MsgTextList* lists = getTextTable(data);
    const MsgTextEntry* entries = reinterpret_cast<const MsgTextEntry*>(base + lists[idx].offset);
    return base + entries[sub_index].offset;
}

unsigned int MsgData::GetTextCount(const MsgData* data, unsigned int index) {
    return getTextTable(data)[index].count;
}

unsigned int MsgData::GetTextCountW(const MsgData* data, const wchar_t* name) {
    unsigned int idx = FindEntryW(data, name);
    if (idx >= data->count) {
        return 0;
    }
    const char* base = reinterpret_cast<const char*>(data);
    const MsgTextList* lists = reinterpret_cast<const MsgTextList*>(base + data->text_table_offset);
    return lists[idx].count;
}

const char* MsgData::ResolveTextA(const MsgData* data, const char* name, unsigned int sub_index) {
    std::string s(name);
    const char* result;
    {
        const std::wstring key(s.begin(), s.end());
        result = reinterpret_cast<const char*>(OverrideMgr::GetInstance()->Find(key.c_str()));
    }
    if (!result) {
        unsigned int idx = FindEntryA(data, name);
        if (idx >= data->count) {
            result = nullptr;
        } else {
            const char* base = reinterpret_cast<const char*>(data);
            const MsgTextList* lists = reinterpret_cast<const MsgTextList*>(base + data->text_table_offset);
            result = base + getEntry<MsgTextEntry>(data, lists[idx].offset, sub_index)->offset;
        }
    }
    return result;
}

const wchar_t* MsgData::ResolveTextW(const MsgData* data, const wchar_t* name, unsigned int sub_index) {
    const wchar_t* result = OverrideMgr::GetInstance()->Find(name);
    if (result) {
        return result;
    }
    unsigned int idx = FindEntryW(data, name);
    if (idx >= data->count) {
        return name;
    }
    const char* base = reinterpret_cast<const char*>(data);
    const MsgTextList* lists = reinterpret_cast<const MsgTextList*>(base + data->text_table_offset);
    const MsgTextEntry* entries = reinterpret_cast<const MsgTextEntry*>(base + lists[idx].offset);
    return reinterpret_cast<const wchar_t*>(base + entries[sub_index].offset);
}

unsigned int MsgData::FindPrefixA(const MsgData* data, const char* prefix) {
    std::size_t len = std::strlen(prefix);
    unsigned int n = data->count;
    const char* base = reinterpret_cast<const char*>(data);
    for (unsigned int i = 0; i < n; ++i) {
        const MsgNameEntry& entry = reinterpret_cast<const MsgNameEntry*>(base + data->name_table_offset)[i];
        if (entry.length >= static_cast<unsigned int>(len) &&
            std::strncmp(base + entry.offset, prefix, static_cast<unsigned int>(len)) == 0) {
            return i;
        }
    }
    return 0xffffffffu;
}

unsigned int MsgData::FindEntryA(const MsgData* data, const char* name) {
    unsigned int n = data->count;
    std::string qname("QLOC_");
    qname += name;
    const char* base = reinterpret_cast<const char*>(data);
    for (unsigned int i = 0; i < n; ++i) {
        if (std::strcmp(base + getEntry<MsgNameEntry>(data, data->name_table_offset, i)->offset, qname.c_str()) == 0) {
            return i;
        }
    }
    for (unsigned int i = 0; i < n; ++i) {
        if (std::strcmp(base + getEntry<MsgNameEntry>(data, data->name_table_offset, i)->offset, name) == 0) {
            return i;
        }
    }
    return 0xffffffffu;
}

unsigned int MsgData::FindEntryW(const MsgData* data, const wchar_t* name) {
    unsigned int n = data->count;
    std::wstring qname(L"QLOC_");
    qname += name;
    const char* base = reinterpret_cast<const char*>(data);
    for (unsigned int i = 0; i < n; ++i) {
        if (std::wcscmp(reinterpret_cast<const wchar_t*>(base + getEntry<MsgNameEntry>(data, data->name_table_offset, i)->offset), qname.c_str()) == 0) {
            return i;
        }
    }
    for (unsigned int i = 0; i < n; ++i) {
        if (std::wcscmp(reinterpret_cast<const wchar_t*>(base + getEntry<MsgNameEntry>(data, data->name_table_offset, i)->offset), name) == 0) {
            return i;
        }
    }
    return 0xffffffffu;
}

void File::Finalize() {
    m_data = nullptr;
}

unsigned int File::GetCount() const {
    return m_data->count;
}

unsigned int File::GetTextCount(unsigned int index) const {
    return getTextTable(m_data)[index].count;
}

unsigned int File::GetTextUnk0c(unsigned int index, unsigned int sub_index) const {
    const char* base = reinterpret_cast<const char*>(m_data);
    const MsgTextList* lists = getTextTable(m_data);
    const MsgTextEntry* entries = reinterpret_cast<const MsgTextEntry*>(base + lists[index].offset);
    return entries[sub_index].unk0c;
}

unsigned int File::GetTextUnk0cA(const char* name, unsigned int sub_index) const {
    unsigned int idx = MsgData::FindEntryA(m_data, name);
    if (idx >= m_data->count) {
        return 0;
    }
    const char* base = reinterpret_cast<const char*>(m_data);
    const MsgTextList* lists = getTextTable(m_data);
    const MsgTextEntry* entries = reinterpret_cast<const MsgTextEntry*>(base + lists[idx].offset);
    return entries[sub_index].unk0c;
}

const void* File::GetText(unsigned int index, unsigned int sub_index) const {
    const char* base = reinterpret_cast<const char*>(m_data);
    const MsgTextList* lists = getTextTable(m_data);
    const MsgTextEntry* entries = reinterpret_cast<const MsgTextEntry*>(base + lists[index].offset);
    return base + entries[sub_index].offset;
}

const char* File::ResolveTextA(const char* name, unsigned int sub_index) const {
    std::string s(name);
    const char* result;
    {
        const std::wstring key(s.begin(), s.end());
        result = reinterpret_cast<const char*>(OverrideMgr::GetInstance()->Find(key.c_str()));
    }
    if (!result) {
        unsigned int idx = MsgData::FindEntryA(m_data, name);
        if (idx >= m_data->count) {
            result = nullptr;
        } else {
            const char* base = reinterpret_cast<const char*>(m_data);
            const MsgTextList* lists = getTextTable(m_data);
            result = base + getEntry<MsgTextEntry>(m_data, lists[idx].offset, sub_index)->offset;
        }
    }
    return result;
}

const wchar_t* File::ResolveTextW(const wchar_t* name, unsigned int sub_index) const {
    const wchar_t* result = OverrideMgr::GetInstance()->Find(name);
    if (result) {
        return result;
    }
    unsigned int idx = MsgData::FindEntryW(m_data, name);
    if (idx >= m_data->count) {
        return name;
    }
    const char* base = reinterpret_cast<const char*>(m_data);
    const MsgTextList* lists = getTextTable(m_data);
    const MsgTextEntry* entries = reinterpret_cast<const MsgTextEntry*>(base + lists[idx].offset);
    return reinterpret_cast<const wchar_t*>(base + entries[sub_index].offset);
}

int File::Load(const void* data, unsigned int size) {
    m_data = static_cast<const MsgData*>(data);
    return 1;
}

unsigned int File::FindEntryA(const char* name) const {
    return MsgData::FindEntryA(m_data, name);
}

unsigned int File::FindEntryW(const wchar_t* name) const {
    return MsgData::FindEntryW(m_data, name);
}

}  // namespace Message
}  // namespace Common
}  // namespace Game
}  // namespace XG
