#include "Game/Lobby/ILobbyCharaManager.h"
#include <string.h>
#include <algorithm>
#include "Game/Common/CharaNames.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Lobby {

ILobbyCharaManager::ILobbyCharaManager() : m_unk548(0) {
    m_codes470[0] = 0;
    m_codes470[1] = 0;
    m_codes470[2] = 0;
    m_codes470[3] = 0;
    m_codes470[4] = 0;
    vf03();
}

ILobbyCharaManager::~ILobbyCharaManager() {
    m_codes470[0] = 0;
    m_codes470[1] = 0;
    m_codes470[2] = 0;
    m_codes470[3] = 0;
    m_codes470[4] = 0;
    vf03();
}

void ILobbyCharaManager::vf03() {
    m_data_mgr.Release();
    for (int i = 0; i < 75; ++i) {
        m_charas[i] = nullptr;
    }
    m_unk484 = 0;
    m_unk488 = 0;
    for (int i = 0; i < 4; ++i) {
        m_vec4a0[i].clear();
    }
    m_unk48c = -1.0f;
    m_unk490 = -1.0f;
    m_unk494 = 0;
    m_unk498 = false;
    m_unk518 = 0;
    m_unk51c = 0;
}

ILobbyChara* ILobbyCharaManager::Get(unsigned int id) const {
    return m_data_mgr.Get(id);
}

ILobbyChara* ILobbyCharaManager::GetChara(unsigned int id) const {
    return m_data_mgr.Get(id);
}

int ILobbyCharaManager::FindIdByUnk18(int value) {
    int result = -1;
    unsigned int count = m_data_mgr.GetCount();
    for (unsigned int i = 0; i < count; ++i) {
        int id = m_data_mgr.GetId(i);
        if (value == Get(id)->GetUnk18()) {
            result = id;
            break;
        }
    }
    return result;
}

int ILobbyCharaManager::FindIdByName(const char* name) {
    int result = -1;
    unsigned int count = m_data_mgr.GetCount();
    for (unsigned int i = 0; i < count; ++i) {
        int id = m_data_mgr.GetId(i);
        if (strcmp(Get(id)->GetData()->m_name.c_str(), name) == 0) {
            result = id;
            break;
        }
    }
    return result;
}

void ILobbyCharaManager::CollectIdsByKey(int key, std::list<int>* out) {
    unsigned int count = GetCount();
    for (unsigned int i = 0; i < count; ++i) {
        int id = GetId(i);
        ILobbyChara* chara = GetChara(id);
        if (*chara->GetUnk1c() == key) {
            out->push_back(id);
        }
    }
}

void ILobbyCharaManager::Initialize(unsigned int capacity) {
    vf03();
    m_data_mgr.Initialize(capacity);
    for (int i = 0; i < 4; ++i) {
        m_vec4a0[i].reserve(capacity);
    }
    m_vec500.reserve(capacity);
    m_vec40.reserve(78);
    m_vec3b0.reserve(9);
    m_vec3c8.reserve(58);
    m_vec3e0.reserve(7);
    m_vec3f8.reserve(3);
    m_vec410.reserve(5);
    m_vec428.reserve(1);
    m_vec440.reserve(2);
    m_vec458.reserve(2);
}

int ILobbyCharaManager::IsValid() const {
    return m_data_mgr.IsValid();
}

int ILobbyCharaManager::IsExist(unsigned int id) const {
    return m_data_mgr.IsExist(id);
}

void ILobbyCharaManager::vf17(float dt) {
    vf16(dt);
}

void ILobbyCharaManager::Remove(unsigned int id) {
    m_data_mgr.Remove(id);
}

void ILobbyCharaManager::Clear() {
    m_data_mgr.Clear();
}

void ILobbyCharaManager::RemoveFinished() {
    for (unsigned int i = 0; i < m_data_mgr.GetCount(); ++i) {
        int id = m_data_mgr.GetId(i);
        ILobbyChara* chara = m_data_mgr.Get(id);
        if (chara->GetState() == 2 && chara->vf08()) {
            Remove(id);
            --i;
        }
    }
}

int ILobbyCharaManager::sub_140497950(ILobbyChara* chara) {
    return m_data_mgr.Add(chara);
}

void ILobbyCharaManager::sub_140498820() {
    m_unk48c = -1.0f;
}

ILobbyChara* ILobbyCharaManager::sub_140498bd0() {
    return m_charas[33];
}

unsigned __int64 ILobbyCharaManager::sub_140498c20(unsigned int index) {
    return m_vec28[index].m_unk08;
}

int ILobbyCharaManager::sub_140498e30(const int& id, int kind) {
    static const struct {
        int kind;
        int index;
    } s_kinds[] = {{0, 33}, {1, 34}, {2, 35}, {3, 36}, {4, 37}};

    auto it = m_mapd8.find(id);
    int index = it != m_mapd8.end() ? it->second : 0;
    if (index == 33) {
        int of_kind = index;
        for (unsigned int i = 0; i < _countof(s_kinds); ++i) {
            if (kind == s_kinds[i].kind) {
                of_kind = s_kinds[i].index;
                break;
            }
        }
        return of_kind;
    }
    return index;
}

LobbyCharaMapped* ILobbyCharaManager::sub_140498f20(const int& id) {
    auto it = m_map58.find(id);
    if (it != m_map58.end()) return it->second;
    it = m_map58.find(0);
    if (it != m_map58.end()) return it->second;
    return nullptr;
}

LobbyCharaMapped* ILobbyCharaManager::sub_140498fc0(const int& id) {
    if (m_map98.empty()) return nullptr;
    auto it = m_map98.find(id);
    if (it != m_map98.end()) return it->second;
    it = m_map98.find(0);
    if (it != m_map98.end()) return it->second;
    return nullptr;
}

void ILobbyCharaManager::sub_140499070() {
    m_codes470[0] = CharCodeToId("HST");
    m_codes470[1] = CharCodeToId("GHM");
    m_codes470[2] = CharCodeToId("BRL");
    m_codes470[3] = CharCodeToId("SCR");
    m_codes470[4] = CharCodeToId("BRL");
}

int ILobbyCharaManager::sub_140499360(const ILobbyCharaData* data) {
    auto it = std::find(m_vec458.begin(), m_vec458.end(), data->m_id);
    if (it != m_vec458.end()) {
        return 1;
    } else {
        return 0;
    }
}

int ILobbyCharaManager::sub_1404993a0() const {
    return m_unk548;
}

int ILobbyCharaManager::sub_1404993b0(const int& id) {
    auto it = std::find(m_vec3f8.begin(), m_vec3f8.end(), id);
    if (it != m_vec3f8.end()) {
        return 1;
    } else {
        return 0;
    }
}

int ILobbyCharaManager::sub_1404993e0(const ILobbyCharaData* data) {
    auto it = std::find(m_vec3e0.begin(), m_vec3e0.end(), data->m_id);
    if (it != m_vec3e0.end()) {
        return 1;
    } else {
        return 0;
    }
}

int ILobbyCharaManager::sub_140499420(const int& id) {
    if (id >= 100 && id <= 107) {
        return 0;
    }
    auto it = std::find(m_vec3c8.begin(), m_vec3c8.end(), id);
    if (it == m_vec3c8.end()) {
        return 1;
    }
    auto found = std::find(m_vec3b0.begin(), m_vec3b0.end(), id);
    if (found != m_vec3b0.end()) {
        return 1;
    } else {
        return 0;
    }
}

int ILobbyCharaManager::sub_140499490(const ILobbyCharaData* data) {
    auto it = std::find(m_vec3c8.begin(), m_vec3c8.end(), data->m_id);
    if (it != m_vec3c8.end()) {
        return 1;
    } else {
        return 0;
    }
}

void ILobbyCharaManager::sub_1404994e0(int value) {
    m_unk548 = value;
    for (unsigned int i = 0; i < GetCount(); ++i) {
        int id = GetId(i);
        ILobbyChara* chara = GetChara(id);
        chara->sub_140489a30(value);
    }
}

void ILobbyCharaManager::sub_140499560() {
    for (unsigned int i = 0; i < _countof(m_charas); ++i) {
        if (m_charas[i] != nullptr) {
            delete m_charas[i];
            m_charas[i] = nullptr;
        }
    }
    m_map58.clear();
    m_map98.clear();
    for (unsigned int i = 0; i < m_vec40.size(); ++i) {
        if (m_vec40[i] != nullptr) {
            delete m_vec40[i];
        }
    }
    m_vec40.clear();
    m_mapd8.clear();
    m_map118.clear();
    m_vec3b0.clear();
    m_vec3c8.clear();
    m_vec3e0.clear();
    m_vec3f8.clear();
    m_vec410.clear();
    m_vec428.clear();
    m_vec440.clear();
    m_vec458.clear();
}

void ILobbyCharaManager::sub_1404997e0() {
    MonitorLock lock(m_monitor);
    m_unk494 = 0;
}

void ILobbyCharaManager::sub_1404998d0(int value) {
    if (m_unk51c != value) {
        m_unk518 = 1;
        m_unk51c = value;
    }
}

void ILobbyCharaManager::sub_1404998f0() {
    MonitorLock lock(m_monitor);
    m_unk494 = 1;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
