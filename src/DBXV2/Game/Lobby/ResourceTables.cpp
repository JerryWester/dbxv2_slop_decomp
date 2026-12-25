#include "Game/Lobby/ResourceTables.h"
#include "Game/Sound/System.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Lobby {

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

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
