#include "Game/Common/Message/File.h"
#include "XG/Heap.h"
#include <cstring>
#include <cwchar>
#include <string>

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

static __forceinline const MsgTextList* getTextTable(const MsgData* self) {
    return reinterpret_cast<const MsgTextList*>(reinterpret_cast<const char*>(self) + self->text_table_offset);
}

const void* MsgData::GetName(unsigned int index) const {
    return reinterpret_cast<const char*>(this) + getNameTable(this)[index].offset;
}

int MsgData::IsUtf16() const {
    return is_utf16;
}

const wchar_t* MsgData::GetTextW(const wchar_t* name, unsigned int sub_index) const {
    unsigned int idx = FindEntryW(name);
    if (idx >= count) {
        return nullptr;
    }
    const char* base = reinterpret_cast<const char*>(this);
    const MsgTextList* lists = getTextTable(this);
    const MsgTextEntry* entries = reinterpret_cast<const MsgTextEntry*>(base + lists[idx].offset);
    return reinterpret_cast<const wchar_t*>(base + entries[sub_index].offset);
}

const void* MsgData::GetText(unsigned int index, unsigned int sub_index) const {
    const char* base = reinterpret_cast<const char*>(this);
    const MsgTextEntry* entries = reinterpret_cast<const MsgTextEntry*>(base + getTextTable(this)[index].offset);
    return base + entries[sub_index].offset;
}

const char* MsgData::GetTextA(const char* name, unsigned int sub_index) const {
    unsigned int idx = FindEntryA(name);
    if (idx >= count) {
        return nullptr;
    }
    const char* base = reinterpret_cast<const char*>(this);
    const MsgTextList* lists = getTextTable(this);
    const MsgTextEntry* entries = reinterpret_cast<const MsgTextEntry*>(base + lists[idx].offset);
    return base + entries[sub_index].offset;
}

unsigned int MsgData::GetTextCount(unsigned int index) const {
    return getTextTable(this)[index].count;
}

unsigned int MsgData::GetTextCountW(const wchar_t* name) const {
    unsigned int idx = FindEntryW(name);
    if (idx >= count) {
        return 0;
    }
    const char* base = reinterpret_cast<const char*>(this);
    const MsgTextList* lists = reinterpret_cast<const MsgTextList*>(base + text_table_offset);
    return lists[idx].count;
}

const char* MsgData::ResolveTextA(const char* name, unsigned int sub_index) const {
    std::string s(name);
    const char* result = reinterpret_cast<const char*>(OverrideMgr::GetInstance()->Find(std::wstring(s.begin(), s.end()).c_str()));
    if (!result) {
        unsigned int idx = FindEntryA(name);
        if (idx >= count) {
            return nullptr;
        }
        const char* base = reinterpret_cast<const char*>(this);
        const MsgTextList* lists = reinterpret_cast<const MsgTextList*>(base + text_table_offset);
        const MsgTextEntry* entries = reinterpret_cast<const MsgTextEntry*>(base + lists[idx].offset);
        result = base + entries[sub_index].offset;
    }
    return result;
}

const wchar_t* MsgData::ResolveTextW(const wchar_t* name, unsigned int sub_index) const {
    const wchar_t* result = OverrideMgr::GetInstance()->Find(name);
    if (result) {
        return result;
    }
    unsigned int idx = FindEntryW(name);
    if (idx >= count) {
        return name;
    }
    const char* base = reinterpret_cast<const char*>(this);
    const MsgTextList* lists = reinterpret_cast<const MsgTextList*>(base + text_table_offset);
    const MsgTextEntry* entries = reinterpret_cast<const MsgTextEntry*>(base + lists[idx].offset);
    return reinterpret_cast<const wchar_t*>(base + entries[sub_index].offset);
}

unsigned int MsgData::FindPrefixA(const char* prefix) const {
    std::size_t len = std::strlen(prefix);
    unsigned int n = count;
    const char* base = reinterpret_cast<const char*>(this);
    for (unsigned int i = 0; i < n; ++i) {
        const MsgNameEntry& entry = reinterpret_cast<const MsgNameEntry*>(base + name_table_offset)[i];
        if (entry.length >= static_cast<unsigned int>(len) &&
            std::strncmp(base + entry.offset, prefix, static_cast<unsigned int>(len)) == 0) {
            return i;
        }
    }
    return 0xffffffffu;
}

unsigned int MsgData::FindEntryA(const char* name) const {
    unsigned int n = count;
    std::string qname("QLOC_");
    qname += name;
    const char* base = reinterpret_cast<const char*>(this);
    for (unsigned int i = 0; i < n; ++i) {
        const MsgNameEntry* names = reinterpret_cast<const MsgNameEntry*>(base + name_table_offset);
        if (std::strcmp(base + names[i].offset, qname.c_str()) == 0) {
            return i;
        }
    }
    for (unsigned int i = 0; i < n; ++i) {
        const MsgNameEntry* names = reinterpret_cast<const MsgNameEntry*>(base + name_table_offset);
        if (std::strcmp(base + names[i].offset, name) == 0) {
            return i;
        }
    }
    return 0xffffffffu;
}

unsigned int MsgData::FindEntryW(const wchar_t* name) const {
    unsigned int n = count;
    std::wstring qname(L"QLOC_");
    qname += name;
    const char* base = reinterpret_cast<const char*>(this);
    for (unsigned int i = 0; i < n; ++i) {
        const MsgNameEntry* names = reinterpret_cast<const MsgNameEntry*>(base + name_table_offset);
        if (std::wcscmp(reinterpret_cast<const wchar_t*>(base + names[i].offset), qname.c_str()) == 0) {
            return i;
        }
    }
    for (unsigned int i = 0; i < n; ++i) {
        const MsgNameEntry* names = reinterpret_cast<const MsgNameEntry*>(base + name_table_offset);
        if (std::wcscmp(reinterpret_cast<const wchar_t*>(base + names[i].offset), name) == 0) {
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
    unsigned int idx = m_data->FindEntryA(name);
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
    const char* result = reinterpret_cast<const char*>(OverrideMgr::GetInstance()->Find(std::wstring(s.begin(), s.end()).c_str()));
    if (!result) {
        unsigned int idx = m_data->FindEntryA(name);
        if (idx >= m_data->count) {
            return nullptr;
        }
        const char* base = reinterpret_cast<const char*>(m_data);
        const MsgTextList* lists = getTextTable(m_data);
        const MsgTextEntry* entries = reinterpret_cast<const MsgTextEntry*>(base + lists[idx].offset);
        result = base + entries[sub_index].offset;
    }
    return result;
}

const wchar_t* File::ResolveTextW(const wchar_t* name, unsigned int sub_index) const {
    const wchar_t* result = OverrideMgr::GetInstance()->Find(name);
    if (result) {
        return result;
    }
    unsigned int idx = m_data->FindEntryW(name);
    if (idx >= m_data->count) {
        return name;
    }
    const char* base = reinterpret_cast<const char*>(m_data);
    const MsgTextList* lists = getTextTable(m_data);
    const MsgTextEntry* entries = reinterpret_cast<const MsgTextEntry*>(base + lists[idx].offset);
    return reinterpret_cast<const wchar_t*>(base + entries[sub_index].offset);
}

int File::Load(const void* data) {
    m_data = static_cast<const MsgData*>(data);
    return 1;
}

unsigned int File::FindEntryA(const char* name) const {
    return m_data->FindEntryA(name);
}

unsigned int File::FindEntryW(const wchar_t* name) const {
    return m_data->FindEntryW(name);
}

}  // namespace Message
}  // namespace Common
}  // namespace Game
}  // namespace XG
