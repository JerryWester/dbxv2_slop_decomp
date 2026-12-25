#include "Game/Lobby/ILobbyCharaManager.h"
#include <string.h>
#include <algorithm>
#include "Game/Common/Chara.h"
#include "Game/Common/CharaNames.h"
#include "Game/Lobby/CConfig.h"
#include "XG/Heap.h"

namespace std {
extern template void vector<int>::_Tidy();  // 0x1400577f0
}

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
    for (int i = 0; i < 4; ++i) {
        m_rankCounts484[i] = 0;
    }
    for (int i = 0; i < 4; ++i) {
        m_ranks4a0[i].clear();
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
        m_ranks4a0[i].reserve(capacity);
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

// GUESS: what the kind of a character adds to its rank.
static inline float GetRankBase(ILobbyChara* chara) {
    if (chara->m_unk39c == 0) return 30000.0f;
    if (chara->sub_140489040() != 0) return 20000.0f;
    if ((chara->m_flags3c8 & 0x100) != 0) return 15000.0f;
    if ((chara->m_flags3c8 & 0x8000000) != 0) return -30000.0f;
    if ((chara->m_flags3c8 & 0x4000000) != 0) return 15000.0f;
    if (chara->m_unkbd0 != 0) return 10000.0f;
    if (chara->m_unk39c == 0 || chara->m_unk39c == 2) {
        return 5.0f;
    } else if (chara->m_unk39c == 1) {
        if (chara->m_unk3ac != 0) return 5.0f;
    }
    return 0.0f;
}

extern const float dat_14109dbd4;  // 0.5, how near two characters stand to be at one place

static inline bool HasId(const std::vector<int>& ids, int id) {
    return std::find(ids.begin(), ids.end(), id) != ids.end();
}

static int CompareRanks(const LobbyCharaRank& a, const LobbyCharaRank& b) {
    return b.m_rank < a.m_rank;
}

// Sorts the characters into four levels by kind, map and distance, picks those
// that stand alone at their place, and lists the ones to draw up to the limits
// of the configuration.
void ILobbyCharaManager::UpdateDetailLevels() {
    CConfig* config = CConfig::GetInstance();
    m_ranks4a0[0].clear();
    m_ranks4a0[1].clear();
    m_ranks4a0[2].clear();
    m_ranks4a0[3].clear();
    m_vec500.clear();
    float distance1 = config->GetLodDistance(0);
    float distance2 = config->GetLodDistance(1);
    for (unsigned int i = 0; i < GetCount(); ++i) {
        ILobbyChara* chara = m_data_mgr.Get(m_data_mgr.GetId(i));
        LobbyCharaRank rank;
        if (chara == nullptr) {
            continue;
        }
        chara->sub_14048bac0();
        float base = GetRankBase(chara);
        float distance = std::min(*chara->sub_1404aaac0(), 1000.0f);
        rank.m_rank = (1000.0f - distance) * 10.0f + base;
        rank.m_chara = chara;
        if (config->IsLodAllowed() != 0) {
            if (chara->m_unk39c == 0 || chara->sub_140489040() != 0 || chara->sub_140488f00() == 0) {
                m_ranks4a0[0].push_back(rank);
            } else if ((chara->m_flags3c8 & 0x100) != 0) {
                if (*chara->GetUnk1c() != 1 && HasId(m_vec440, chara->m_unk380)) {
                    m_ranks4a0[0].push_back(rank);
                } else {
                    m_ranks4a0[1].push_back(rank);
                }
            } else if (chara->IsOnCurrentMap() == 0) {
                m_ranks4a0[3].push_back(rank);
            } else if (*chara->GetUnk1c() == 1 ||
                       (static_cast<unsigned int>(*chara->GetUnk1c()) >= 13 &&
                        static_cast<unsigned int>(*chara->GetUnk1c()) <= 15)) {
                if (chara->m_unk39c == 0 || chara->m_unk39c == 2) {
                    m_ranks4a0[0].push_back(rank);
                } else if (distance < distance1) {
                    m_ranks4a0[1].push_back(rank);
                } else if (distance < distance2) {
                    m_ranks4a0[2].push_back(rank);
                } else {
                    m_ranks4a0[3].push_back(rank);
                }
            } else if (HasId(m_vec440, chara->m_unk380)) {
                m_ranks4a0[0].push_back(rank);
            } else {
                m_ranks4a0[1].push_back(rank);
            }
        } else {
            m_ranks4a0[0].push_back(rank);
            chara->m_unk9c4 = 0;
        }
        ILobbyChara* alone = chara;
        if (alone->sub_140488e30() != 0) {
            m_vec500.push_back(alone);
        } else {
            bool is_alone = true;
            for (ILobbyChara* other : m_vec500) {
                if (other == nullptr || other->sub_1400431a0() == chara->sub_1400431a0()) {
                    continue;
                }
                Eva::EmVector offset = other->m_position7f0 - chara->m_position7f0;
                const float distance_sq = offset.x * offset.x + offset.y * offset.y + offset.z * offset.z;
                const float limit = dat_14109dbd4 * dat_14109dbd4;
                if (distance_sq < limit + limit) {
                    is_alone = false;
                    break;
                }
            }
            if (is_alone) {
                chara->sub_14048bf40(1);
                m_vec500.push_back(alone);
            }
        }
        chara->sub_14048bf30(0);
        if (m_unk518 != 0) {
            chara->vf09(m_unk51c);
        }
        int is_reduced;
        if (chara->sub_140489040() == 0 && chara->m_unk5a8 != nullptr && chara->m_unk5a8->vf138() != 0 &&
            distance > 85.0f) {
            is_reduced = 1;
        } else {
            is_reduced = 0;
        }
        chara->m_unk9cc = is_reduced;
    }
    m_unk518 = 0;
    for (int i = 0; i < 4; ++i) {
        std::sort(m_ranks4a0[i].begin(), m_ranks4a0[i].end(), CompareRanks);
    }
    m_rankCounts484[0] = static_cast<unsigned short>(m_ranks4a0[0].size());
    m_rankCounts484[1] = static_cast<unsigned short>(m_ranks4a0[1].size());
    m_rankCounts484[2] = static_cast<unsigned short>(m_ranks4a0[2].size());
    m_rankCounts484[3] = static_cast<unsigned short>(m_ranks4a0[3].size());
    unsigned short count = 0;
    unsigned short full_limit = static_cast<unsigned short>(config->sub_1403d0e70());
    unsigned short full = 0;
    m_vec28.clear();
    unsigned short limit = static_cast<unsigned short>(CConfig::GetInstance()->GetCharaLimit());
    for (int level = 0; level < 4; ++level) {
        for (const LobbyCharaRank& rank : m_ranks4a0[level]) {
            ILobbyChara* chara = rank.m_chara;
            if (chara == nullptr) {
                continue;
            }
            int order = static_cast<int>(rank.m_rank);
            chara->m_unk9c4 = level;
            chara->sub_14048c280(order);
            if (count >= limit || chara->vf34(1) == 0) {
                continue;
            }
            if (chara->m_unk9cc == 0) {
                if (full > full_limit && chara->sub_140489040() == 0 && chara->m_unk5a8 != nullptr &&
                    chara->m_unk5a8->vf138() != 0) {
                    chara->m_unk9cc = 1;
                } else {
                    ++full;
                }
            }
            if (chara->vf34(1) != 0 && chara->m_unk5a8 != nullptr) {
                int key = 0xfffffff - static_cast<unsigned int>(*chara->sub_1404aaa90() * 65536.0f);
                switch (chara->sub_1400a83b0()) {
                case 0:
                    key += 0x40000000;
                    break;
                case 1:
                    key += 0x30000000;
                    break;
                case 2:
                    key += 0x20000000;
                    break;
                case 3:
                    key += 0x20000000;
                    break;
                case 4:
                    key += 0x20000000;
                    break;
                }
                LobbyEntry16 entry;
                entry.m_order = key;
                entry.m_chara = chara;
                m_vec28.push_back(entry);
            }
            ++count;
        }
    }
}

void ILobbyCharaManager::sub_140498820() {
    m_unk48c = -1.0f;
}

ILobbyChara* ILobbyCharaManager::sub_140498bd0() {
    return m_charas[33];
}

ILobbyChara* ILobbyCharaManager::sub_140498c20(unsigned int index) {
    return m_vec28[index].m_chara;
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
