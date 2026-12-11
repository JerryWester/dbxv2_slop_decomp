#include "Game/Lobby/ILobbyCharaManager.h"
#include <string.h>

namespace XG {
namespace Game {
namespace Lobby {

ILobbyCharaManager::~ILobbyCharaManager() {
    m_unk470 = 0;
    m_unk478 = 0;
    m_unk480 = 0;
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

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
