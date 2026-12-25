#include "Game/Lobby/ResourceTables.h"
#include "Game/Sound/System.h"
#include "XG/Heap.h"
#include <string.h>
#include <string>

namespace XG {
namespace Game {

unsigned int sub_1402b9970();  // installed content level
void sub_140855da0(std::string* name);  // completes the name of a bank

namespace Lobby {

namespace {

// The parsed file: a header with the number and the offset of each table, then
// packed rows that are read value by value. GUESS: every name.
struct TableRef {
    int m_count;
    unsigned int m_offset;
};
struct TableHeader {
    enum { SIZE = 0x40 };

    // The first table decides for all of them.
    const char* GetRows(const TableRef& table) const {
        if (m_rows18.m_count <= 0) return nullptr;
        if (m_rows18.m_offset < SIZE) return nullptr;
        return reinterpret_cast<const char*>(this) + table.m_offset;
    }

    unsigned int m_unk00[2];
    TableRef m_rows18;  // +0x08
    TableRef m_places;  // +0x10
    TableRef m_ids88;   // +0x18
    TableRef m_ids08;   // +0x20
    TableRef m_charas;  // +0x28
    TableRef m_rows0c;  // +0x30
};

template <class T>
inline T Read(const char*& data) {
    T value = *reinterpret_cast<const T*>(data);
    data += sizeof(T);
    return value;
}

inline void ReadName(const char*& data, char (&name)[0x20]) {
    strcpy(name, data);
    data += sizeof(name);
}

}  // namespace

extern Sound::System* g_1415681f0;  // dat_1415681f0

ResourceTables::ResourceTables() : m_files(nullptr) {}

ResourceTables::~ResourceTables() {
    g_1415681f0->ReleaseBank(0x19e);
    m_placesc8.clear();
    m_rowsd8.clear();
    m_ids88.clear();
    if (m_files != nullptr) {
        delete m_files;
        m_files = nullptr;
    }
}

void ResourceTables::Setup() {
    if (sub_1402b9970() < 2 || m_files == nullptr) {
        return;
    }
    m_placesc8.clear();
    m_rowsd8.clear();
    m_ids88.clear();
    const TableHeader* header = static_cast<const TableHeader*>(Battle::GetLoadedCharacterFile(m_files, 0));
    const char* data = header->GetRows(header->m_ids88);
    for (int i = 0; i < header->m_ids88.m_count; ++i) {
        short id = Read<short>(data);
        ResourceIds88 value;
        for (int j = 0; j < 17; ++j) {
            value.m_ids[j] = Read<short>(data);
        }
        m_ids88.insert(std::make_pair(id, value));
    }
    data = header->GetRows(header->m_places);
    for (int i = 0; i < header->m_places.m_count; ++i) {
        short id = Read<short>(data);
        ResourcePlace value;
        for (int j = 0; j < 14; ++j) {
            value.m_unk00[j] = Read<short>(data);
        }
        value.m_unk1c = Read<float>(data);
        value.m_unk20 = Read<float>(data);
        m_placesc8.insert(std::make_pair(id, value));
    }
    data = header->GetRows(header->m_rows18);
    for (int i = 0; i < header->m_rows18.m_count; ++i) {
        const short* ids = reinterpret_cast<const short*>(data);
        ResourceRow18 value;
        memcpy(value.m_ids, ids, sizeof(value.m_ids));
        value.m_count = 0;
        for (int j = 0; j < 10; ++j) {
            if (ids[j] >= 0) {
                ++value.m_count;
            }
        }
        m_rowsd8.push_back(value);
        data += sizeof(value.m_ids);
    }
    data = header->GetRows(header->m_ids08);
    for (int i = 0; i < header->m_ids08.m_count; ++i) {
        short id = Read<short>(data);
        ResourceIds value;
        for (int j = 0; j < 17; ++j) {
            value.m_ids[j] = Read<short>(data);
        }
        m_ids08.insert(std::make_pair(id, value));
    }
    data = header->GetRows(header->m_charas);
    for (int i = 0; i < header->m_charas.m_count; ++i) {
        short id = Read<short>(data);
        ResourceChara value;
        for (int j = 0; j < 5; ++j) {
            value.m_unk00[j] = Read<short>(data);
        }
        ReadName(data, value.m_names[0]);
        ReadName(data, value.m_names[1]);
        ReadName(data, value.m_names[2]);
        ReadName(data, value.m_names[3]);
        m_charas48.insert(std::make_pair(id, value));
    }
    data = header->GetRows(header->m_rows0c);
    for (int i = 0; i < header->m_rows0c.m_count; ++i) {
        short id = Read<short>(data);
        ResourceRow0c value;
        value.m_count = 0;
        for (int j = 0; j < _countof(value.m_ids); ++j) {
            value.m_ids[j] = Read<short>(data);
            if (value.m_ids[j] >= 0) {
                ++value.m_count;
            }
        }
        m_rowsf0.insert(std::make_pair(id, value));
    }
    if (m_files != nullptr) {
        delete m_files;
        m_files = nullptr;
    }
}

void ResourceTables::Clear() {
    g_1415681f0->ReleaseBank(0x19e);
    m_placesc8.clear();
    m_rowsd8.clear();
    m_ids88.clear();
    if (m_files != nullptr) {
        delete m_files;
        m_files = nullptr;
    }
}

ResourceRow0c* ResourceTables::sub_140418830(short id) {
    auto it = m_rowsf0.find(id);
    if (it != m_rowsf0.end()) return &it->second;
    return nullptr;
}

ResourceIds88* ResourceTables::sub_140418880(short id) {
    return &m_ids88.find(id)->second;
}

int ResourceTables::sub_140418910(short id, int index) {
    auto it = m_ids08.find(id);
    if (it != m_ids08.end() && static_cast<unsigned int>(index) < _countof(it->second.m_ids)) {
        return it->second.m_ids[index];
    }
    return -1;
}

ResourceChara* ResourceTables::sub_1404189c0(short id, int index) {
    auto it = m_ids08.find(id);
    if (it != m_ids08.end() && static_cast<unsigned int>(index) < _countof(it->second.m_ids)) {
        const short chara_id = it->second.m_ids[index];
        auto chara = m_charas48.find(chara_id);
        return chara != m_charas48.end() ? &chara->second : nullptr;
    }
    return nullptr;
}

ResourceChara* ResourceTables::sub_140418b10(int id) {
    auto it = m_charas48.find(static_cast<short>(id));
    if (it != m_charas48.end()) return &it->second;
    return nullptr;
}

ResourceRow18* ResourceTables::sub_140418bb0(unsigned int index) {
    return &m_rowsd8[index];
}

ResourcePlace* ResourceTables::sub_140418bd0(short id) {
    return &m_placesc8.find(id)->second;
}

int ResourceTables::IsReady() {
    if (sub_1402b9970() >= 2) {
        if (m_files != nullptr && !Battle::AreCharacterFilesReady(m_files)) {
            return 0;
        }
        if (!g_1415681f0->IsRuntimeBankLoaded(0x19e)) {
            return 0;
        }
    }
    return 1;
}

void ResourceTables::Request() {
    if (sub_1402b9970() < 2) {
        return;
    }
    if (m_files != nullptr) {
        delete m_files;
        m_files = nullptr;
    }
    m_files = XG_NEW Battle::CharacterFileTable(1);
    Battle::SetCharacterFile(m_files, 0, "data/lobby/multiraid_event.med", 1, 0x80);
    Battle::RequestCharacterFiles(m_files);
    std::string name("VOX/Sys/CARM_FRZ_VOX", 20);
    sub_140855da0(&name);
    g_1415681f0->RequestBank(0x19e, name.c_str(), 0);
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
