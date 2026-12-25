// XG::Game::Quest::QuestObjectManager
#include "Game/Quest/QuestObjectManager.h"

#include <algorithm>
#include <math.h>

#include "Game/Quest/QuestDBObject.h"
#include "Game/Quest/QuestNpcObject.h"
#include "Game/Quest/QuestObjectPlacer.h"
#include "XG/Heap.h"

int nt_training_qol_140092050(const void* local);  // 0x140092050, not read: the slot of the local player

namespace XG {
namespace Game {

int IsAvatar(int chara);              // 0x1402900c0
int CharCodeToId(const char* code);   // 0x140290000

namespace Quest {

// GUESS: views of the battle and the quest, as far as they are used here.
struct ObjectsMob {
    unsigned char m_unknown0000[0x1a70];
    Eva::EmVector m_position1a70;
};
struct ObjectsBattleState {
    unsigned char m_unknown00[0x34];
    int m_state34;
};
struct ObjectsBattle {
    int Func155F70();  // 0x140155f70: two screens
    int IsStopped();   // 0x140156180
    // In the game expanded here and in most users.
    __forceinline ObjectsMob* GetPlayer(int slot) {
        if (static_cast<unsigned int>(slot) >= 14) {
            return nullptr;
        }
        return m_players3a58[slot];
    }

    unsigned char m_unknown0000[0x7c];
    unsigned char m_local7c[0x39dc];
    ObjectsMob* m_players3a58[14];
    unsigned char m_unknown3ac8[0xfb8];
    ObjectsBattleState* m_state4a80;
};
extern ObjectsBattle* g_1415681c0;

inline QuestObjectManager* GetObjects() {
    DragonBallQuestView* quest = g_1415681b8;
    return quest != nullptr ? static_cast<QuestObjectManager*>(quest->m_items918) : nullptr;
}

inline float GetLength(const Eva::EmVector& v) {
    return sqrtf(v.y * v.y + v.x * v.x + v.z * v.z);
}

QuestObjectManager::QuestObjectManager() : m_monitor60(0) {
    m_objects08.clear();
    m_removed20.clear();
    m_collected38.clear();
    m_unk54 = 0;
    m_unk58 = -1;
    m_unk5c = -1;
    m_touched50 = -1;
}

inline QuestObjectManager::~QuestObjectManager() {
    Release();
}

void QuestObjectManager::Add(QuestObject* object) {
    MonitorLock lock(m_monitor60);
    m_objects08.push_back(object);
}

void QuestObjectManager::MarkCollected(int ball) {
    for (int i = 0; i < static_cast<int>(m_collected38.size()); ++i) {
        if (m_collected38.at(i) == ball) {
            return;
        }
    }
    m_collected38.push_back(ball);
}

__forceinline QuestObject* QuestObjectManager::GetObjectInline(int index) {
    if (index >= 0 && m_objects08.size() > 0 && m_objects08.size() > static_cast<unsigned int>(index)) {
        return m_objects08.at(index);
    }
    return nullptr;
}

int QuestObjectManager::IsUsed(int ball) {
    for (int i = 0; i < static_cast<int>(m_objects08.size()); ++i) {
        QuestObject* object = GetObjectInline(i);
        if (object != nullptr && object->GetKind() == 2 && static_cast<QuestDBObject*>(object)->m_index90 == ball) {
            return 1;
        }
    }
    for (int i = 0; i < static_cast<int>(m_collected38.size()); ++i) {
        if (m_collected38.at(i) == ball) {
            return 1;
        }
    }
    return 0;
}

void QuestObjectManager::RequestRemove(QuestObject* object) {
    MonitorLock lock(m_monitor60);
    m_removed20.push_back(object);
}

void QuestObjectManager::Clear() {
    if (m_objects08.size() == 0) {
        return;
    }
    MonitorLock lock(m_monitor60);
    for (auto it = m_objects08.begin(); it != m_objects08.end(); ++it) {
        if (*it != nullptr) {
            delete *it;
            *it = nullptr;
        }
    }
    m_objects08.clear();
    m_removed20.clear();
}

void QuestObjectManager::ClearExcept(QuestObject* object) {
    if (object == nullptr) {
        return;
    }
    m_objects08.erase(std::remove(m_objects08.begin(), m_objects08.end(), object), m_objects08.end());
    Clear();
    m_objects08.push_back(object);
}

void QuestObjectManager::Release() {
    for (auto it = m_objects08.begin(); it != m_objects08.end(); ++it) {
        if (*it != nullptr) {
            delete *it;
        }
    }
    std::vector<QuestObject*>().swap(m_objects08);
    std::vector<QuestObject*>().swap(m_removed20);
    std::vector<int>().swap(m_collected38);
}

int QuestObjectManager::GetCollected(int index) {
    return m_collected38.at(index);
}

int QuestObjectManager::GetCollectedCount() {
    return static_cast<int>(m_collected38.size());
}

// Remembers which object the fighter stands at: for the local player the one
// that says so itself, for the others the first within 1.5.
int QuestObjectManager::FindTouched(int player) {
    ObjectsBattle* battle = g_1415681c0;
    if (!battle->Func155F70() && player != nt_training_qol_140092050(battle->m_local7c)) {
        return 0;
    }
    if (battle->m_state4a80 != nullptr && battle->m_state4a80->m_state34 == 1) {
        return 0;
    }
    if (battle->IsStopped()) {
        return 0;
    }
    m_touched50 = -1;
    for (int i = 0; i < static_cast<int>(m_objects08.size()); ++i) {
        QuestObject* object = GetObjectInline(i);
        if (object == nullptr) {
            continue;
        }
        if (player == nt_training_qol_140092050(battle->m_local7c)) {
            if (!object->IsChildFlag2()) {
                continue;
            }
        } else {
            ObjectsMob* mob = battle->GetPlayer(player);
            Eva::EmVector position = mob->m_position1a70;
            if (!(GetLength(position - *object->GetPosition()) < 1.5f)) {
                continue;
            }
        }
        m_touched50 = i;
        return 1;
    }
    return 0;
}

int QuestObjectManager::IsCollected(int ball) {
    for (int i = 0; i < static_cast<int>(m_collected38.size()); ++i) {
        if (m_collected38.at(i) == ball) {
            return 1;
        }
    }
    return 0;
}

int QuestObjectManager::IsReady() {
    if (m_objects08.size() != 0) {
        for (auto it = m_objects08.begin(); it != m_objects08.end(); ++it) {
            if (*it != nullptr && !(*it)->vf08()) {
                return 0;
            }
        }
    }
    return 1;
}

inline int GetNpcChara(const QuestNpcObject* npc) {
    return npc->m_modelc8 != nullptr ? npc->m_modelc8->m_chara18 : -1;
}

inline int GetNpcCostume(const QuestNpcObject* npc) {
    return npc->m_modelc8 != nullptr ? npc->m_modelc8->m_costume1c : -1;
}

// The young Gohan and Goku of some costumes stand for each other.
void QuestObjectManager::SetTalk(int chara, int state, int sound, int kind) {
    for (auto it = m_objects08.begin(); it != m_objects08.end(); ++it) {
        QuestObject* object = *it;
        if (object == nullptr || object->GetKind() != 1) {
            continue;
        }
        QuestNpcObject* npc = static_cast<QuestNpcObject*>(object);
        if (IsAvatar(GetNpcChara(npc))) {
            if (chara != 0x42) {
                continue;
            }
        } else {
            if (chara == CharCodeToId("GOK")) {
                if (GetNpcChara(npc) == CharCodeToId("GNY") && (GetNpcCostume(npc) == 2 || GetNpcCostume(npc) == 3)) {
                    chara = CharCodeToId("GNY");
                }
            } else if (chara == CharCodeToId("GNY")) {
                if (GetNpcChara(npc) == CharCodeToId("GOK") && GetNpcCostume(npc) == 0xe) {
                    chara = CharCodeToId("GOK");
                }
            }
            if (GetNpcChara(npc) != chara) {
                continue;
            }
        }
        npc->m_soundKind9c = kind;
        npc->m_talkState94 = state;
        npc->m_sound98 = sound;
    }
}

void QuestObjectManager::RemoveRequested() {
    MonitorLock lock(m_monitor60);
    for (auto it = m_removed20.begin(); it != m_removed20.end();) {
        QuestObject* wanted = *it;
        for (auto object = m_objects08.begin(); object != m_objects08.end(); ++object) {
            if (*object == wanted) {
                delete *object;
                m_objects08.erase(object);
                break;
            }
        }
        it = m_removed20.erase(it);
    }
    m_removed20.clear();
}

int QuestObjectPlacer::PlaceBall(int ball, const Eva::EmVector* position) {
    if (static_cast<unsigned int>(ball) <= 6) {
        QuestDBObject* object = new (nullptr, -1, nullptr) QuestDBObject();
        if (object != nullptr) {
            object->m_index90 = ball;
            QuestObjectManager* objects = GetObjects();
            if (objects != nullptr) {
                objects->Add(object);
                object->Setup(ball, *position);
                return 0;
            }
            delete object;
        }
    }
    return 0;
}

int QuestObjectPlacer::RemoveBall(int ball) {
    if (static_cast<unsigned int>(ball) <= 6) {
        QuestObjectManager* objects = GetObjects();
        if (objects != nullptr) {
            for (int i = 0; i < objects->GetCount(); ++i) {
                QuestObject* object = objects->sub_1408015c0(i);
                if (object != nullptr && object->GetKind() == 2 &&
                    static_cast<QuestDBObject*>(object)->m_index90 == ball) {
                    static_cast<QuestDBObject*>(object)->Remove(ball);
                    objects->RequestRemove(object);
                    return 1;
                }
            }
        }
    }
    return 0;
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
