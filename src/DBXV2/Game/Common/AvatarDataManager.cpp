#include "Game/Common/AvatarDataManager.h"
#include <string>
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Common {

AvatarDataManager::AvatarDataManager() : m_files(RACE_NUM), m_entries(nullptr), m_capacity(ENTRY_NUM), m_num(0) {}

AvatarDataManager::~AvatarDataManager() {
    Release();
}

Lobby::LobbyCharaEntry* AvatarDataManager::AddEntry() {
    MonitorLock lock(m_monitor);
    if (m_entries == nullptr) return nullptr;
    if (m_num >= m_capacity) return nullptr;
    for (unsigned int i = 0; i < m_capacity; ++i) {
        if (m_entries[i].m_id == -1) {
            ++m_num;
            return &m_entries[i];
        }
    }
    return nullptr;
}

void AvatarDataManager::RemoveEntry(int id) {
    MonitorLock lock(m_monitor);
    if (m_entries == nullptr) return;
    for (unsigned int i = 0; i < m_capacity; ++i) {
        Lobby::LobbyCharaEntry* entry = &m_entries[i];
        if (entry->m_id == id) {
            entry->Clear();
            --m_num;
            break;
        }
    }
}

void AvatarDataManager::RemoveEntry(Lobby::LobbyCharaEntry* entry) {
    MonitorLock lock(m_monitor);
    if (m_entries != nullptr) {
        entry->Clear();
        --m_num;
    }
}

void AvatarDataManager::Release() {
    Battle::ReleaseCharacterFiles(&m_files);
    if (m_entries != nullptr) {
        delete[] m_entries;
        m_entries = nullptr;
    }
}

const void* AvatarDataManager::GetRaceFile(int race) {
    int index = race - 100;
    if (index < 0) return nullptr;
    return Battle::GetLoadedCharacterFile(&m_files, index);
}

int AvatarDataManager::GetEntry(Lobby::LobbyCharaEntry& out, int id) {
    MonitorLock lock(m_monitor);
    int result = 0;
    if (id == -1) return result;
    for (unsigned int i = 0; i < m_capacity; ++i) {
        if (m_entries[i].m_id == id) {
            out = m_entries[i];
            result = 1;
            break;
        }
    }
    return result;
}

Lobby::LobbyCharaEntry* AvatarDataManager::FindEntry(int id) {
    if (id != -1) {
        for (unsigned int i = 0; i < m_capacity; ++i) {
            if (m_entries[i].m_id == id) return &m_entries[i];
        }
    }
    return nullptr;
}

void AvatarDataManager::Setup() {
    const char* codes[RACE_NUM] = {"HUM", "HUF", "HUM", "HUF", "NMC", "FRI", "MAM", "MAF"};
    for (unsigned int i = 0; i < RACE_NUM; ++i) {
        const char* code = codes[i];
        if (code == nullptr) continue;
        std::string path = "data/chara/";
        path += code;
        path += "/";
        path += code;
        path += ".bcs";
        Battle::SetCharacterFile(&m_files, i, path.c_str(), 1, 0x80);
    }
    Battle::RequestCharacterFiles(&m_files);
    if (m_entries != nullptr) {
        delete[] m_entries;
        m_entries = nullptr;
    }
    m_entries = XG_NEW Lobby::LobbyCharaEntry[m_capacity];
    m_num = 0;
    Lobby::LobbyCharaEntry* entry = AddEntry();
    entry->m_id = 0;
}

void AvatarDataManager::SetEntry(const Lobby::LobbyCharaEntry& entry, int id) {
    MonitorLock lock(m_monitor);
    for (unsigned int i = 0; i < m_capacity; ++i) {
        if (m_entries[i].m_id == id) {
            m_entries[i] = entry;
            break;
        }
    }
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
