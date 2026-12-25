// XG::Game::Quest::QuestObjectPlacer
#include "Game/Quest/QuestObjectPlacer.h"

#include <sstream>
#include <unordered_map>

#include "Game/Battle/CharacterFileHandle.h"
#include "Game/Quest/QuestDBObject.h"
#include "Game/Quest/QuestNpcCharaAnimObject.h"
#include "Game/Quest/QuestNpcObject.h"
#include "Game/Quest/QuestObjectManager.h"
#include "Game/Quest/QuestPickUpObject.h"
#include "Game/Quest/QuestShenronObject.h"
#include "XG/DateTime.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {

int CharCodeToId(const char* code);  // 0x140290000

namespace Quest {

const char* sub_140814970(int type);  // folder of a quest type

// GUESS: views of the casts and of the quest, as far as they are used here.
struct PlacerSpec {
    const char* GetCharaCode();  // folded, 0x14004b9b0
    int GetCostume();            // folded, 0x1400433d0
    int GetQuestCharaId();       // folded, 0x140046ee0
};
struct PlacerCast {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual void vf10();
    virtual void vf11();
    virtual void vf12();
    virtual void vf13();
    virtual void vf14();
    virtual void vf15();
    virtual void vf16();
    virtual void vf17();
    virtual void vf18();
    virtual void vf19();
    virtual void vf20();
    virtual void vf21();
    virtual void vf22();
    virtual void vf23();
    virtual void vf24();
    virtual void vf25();
    virtual void vf26();
    virtual void vf27();
    virtual void vf28();
    virtual void vf29();
    virtual void vf30();
    virtual void vf31();
    virtual void vf32();
    virtual void vf33();
    virtual void vf34();
    virtual void vf35();
    virtual void vf36();
    virtual void vf37();
    virtual void vf38();
    virtual void vf39();
    virtual void vf40();
    virtual void vf41();
    virtual void vf42();
    virtual void vf43();
    virtual void vf44();
    virtual void vf45();
    virtual void vf46();
    virtual void vf47();
    virtual void vf48();
    virtual void vf49();
    virtual void vf50();
    virtual void vf51();
    virtual void vf52();
    virtual void vf53();
    virtual void vf54();
    virtual void vf55();
    virtual void vf56();
    virtual void vf57();
    virtual void vf58();
    virtual void vf59();
    virtual void vf60();
    virtual void vf61();
    virtual void vf62();
    virtual void vf63();
    virtual void vf64();
    virtual void vf65();
    virtual void vf66();
    virtual void vf67();
    virtual void vf68();
    virtual void vf69();
    virtual void vf70();
    virtual void vf71();
    virtual void vf72();
    virtual void vf73();
    virtual void vf74();
    virtual void vf75();
    virtual void vf76();
    virtual void vf77();
    virtual void vf78();
    virtual void vf79();
    virtual void vf80();
    virtual void vf81();
    virtual void vf82();
    virtual void vf83();
    virtual void vf84();
    virtual void vf85();
    virtual void vf86();
    virtual void vf87();
    virtual void vf88();
    virtual void vf89();
    virtual void vf90();
    virtual void vf91();
    virtual void vf92();
    virtual void vf93();
    virtual void vf94();
    virtual int vf95();
    virtual void vf96();
    virtual int vf97();
    virtual void vf98();
    virtual void vf99();
    virtual void vf100();
    virtual void vf101();
    virtual void vf102();
    virtual void vf103(int value);
    virtual void vf104();
    virtual void vf105();
    virtual void vf106();
    int GetPlayerIndex();               // 0x1407de420
    void CopyChara(PlacerCast* other);  // 0x1407ddeb0

    unsigned char m_unknown008[0x38];
    PlacerSpec m_spec40;
    unsigned char m_unknown041[0x2b7];
    unsigned int m_flags2f8;
    unsigned char m_unknown2fc[0x50];
    int m_team34c;
    unsigned char m_unknown350[8];
    int m_state358;
};
struct PlacerCasts {
    int GetCount();                // 0x1407e2eb0
    PlacerCast* GetCast(int index);  // 0x1407e2e30
};
struct PlacerQuest {
    PlacerCast* FindCast(int id);  // 0x14006a7a0
    int GetCastCount() { return m_casts960 == nullptr ? 0 : m_casts960->GetCount(); }
    // In the game also a function, FindCast.
    __forceinline PlacerCast* GetCast(int index) {
        if (m_casts960 != nullptr && index >= 0 && index < m_casts960->GetCount()) {
            return m_casts960->GetCast(index);
        }
        return nullptr;
    }

    unsigned char m_unknown000[0x448];
    int m_stage448;
    unsigned char m_unknown44c[0x4cc];
    QuestObjectManager* m_objects918;
    unsigned char m_unknown920[0x40];
    PlacerCasts* m_casts960;
};
extern DragonBallQuestView* g_1415681b8;
inline PlacerQuest* GetQuest() {
    return reinterpret_cast<PlacerQuest*>(g_1415681b8);
}

struct PlacerStage {
    void sub_14026b330(const char* name);  // shows a part of the stage
};
extern PlacerStage* g_1415827e8;

template <class T>
inline void FreeVector(std::vector<T>& v) {
    std::vector<T>().swap(v);
}

QuestObjectPlacer::QuestObjectPlacer() : m_files00(1), m_layout20(nullptr) {}

QuestObjectPlacer::~QuestObjectPlacer() {
    Release();
}

void QuestObjectPlacer::Release() {
    Battle::ReleaseCharacterFiles(&m_files00);
    m_layout20 = nullptr;
    for (unsigned int i = 0; i < m_stages28.size(); ++i) {
        FreeVector(m_stages28.at(i).m_records08);
    }
    FreeVector(m_stages28);
}

const LayoutRecord* QuestObjectPlacer::FindRecord(int id) {
    for (int i = 0; i < GetStageCount(); ++i) {
        PlacedStage stage = m_stages28.at(i);
        if (stage.m_records08.size() > 0) {
            for (auto it = stage.m_records08.begin(); it != stage.m_records08.end(); ++it) {
                const LayoutRecord* record = *it;
                if (record->m_id22 == id) {
                    return record;
                }
            }
        }
    }
    return nullptr;
}

const LayoutRecord* QuestObjectPlacer::GetRecord(int index, int record) {
    int count = static_cast<int>(m_stages28.size());
    if (count > 0 && index >= 0 && count > index) {
        PlacedStage stage = m_stages28.at(index);
        int records = static_cast<int>(stage.m_records08.size());
        if (records > 0 && record >= 0 && records > record) {
            return stage.m_records08.at(record);
        }
    }
    return nullptr;
}

std::string QuestObjectPlacer::GetCharaName(int id, int stage) {
    std::string name("");
    int index = FindStage(stage);
    int count = GetRecordCount(index);
    if (count > 0) {
        for (int i = 0; i < count; ++i) {
            const LayoutRecord* record = GetRecord(index, i);
            if (record != nullptr && record->m_id22 == id) {
                return record->m_name00;
            }
        }
    }
    return name;
}

int QuestObjectPlacer::GetRecordCount(int index) {
    int count = static_cast<int>(m_stages28.size());
    if (count > 0 && index >= 0 && count > index) {
        PlacedStage stage = m_stages28.at(index);
        return static_cast<int>(stage.m_records08.size());
    }
    return 0;
}

// FindStage has this expanded, GetStage is the function of the same.
__forceinline const LayoutStage* QuestObjectPlacer::GetStageInline(int index) {
    if (m_layout20 != nullptr && index >= 0 && index < m_layout20->m_count0c) {
        return m_layout20->GetStage(index);
    }
    return nullptr;
}

const LayoutStage* QuestObjectPlacer::GetStage(int index) {
    return GetStageInline(index);
}

int QuestObjectPlacer::FindStage(int stage) {
    if (stage >= 0) {
        for (int i = 0, count = GetStageCount(); i < count; ++i) {
            const LayoutStage* entry = GetStageInline(i);
            if (entry != nullptr) {
                int id = entry->m_stage00;
                if (id == 0x48) {
                    id = GetQuest()->m_stage448;
                }
                if (id == stage) {
                    return i;
                }
            }
        }
    }
    return -1;
}

int QuestObjectPlacer::GetStageCount() {
    return m_layout20 != nullptr ? m_layout20->m_count0c : 0;
}

void QuestObjectPlacer::SetSeed() {
    DateTime date;
    _FILETIME now;
    GetTickTimeLocal(now);
    ConvertDateTime(now, date);
    m_random40.SetSeed((date.millisecond << 16) | date.second);
}

void QuestObjectPlacer::Setup() {
    if (m_layout20 != nullptr) {
        return;
    }
    m_layout20 = static_cast<const LayoutFile*>(Battle::GetLoadedCharacterFile(&m_files00, 0));
    if (m_layout20 == nullptr) {
        return;
    }
    for (int i = 0; i < GetStageCount(); ++i) {
        const LayoutStage* entry = m_layout20->GetStage(i);
        if (entry == nullptr) {
            continue;
        }
        PlacedStage stage;
        stage.m_stage00 = entry->m_stage00;
        if (stage.m_stage00 == 0x48) {
            PlacerQuest* quest = GetQuest();
            if (quest != nullptr) {
                stage.m_stage00 = quest->m_stage448;
            }
        }
        for (int j = 0; j < entry->m_count0a; ++j) {
            stage.m_records08.push_back(entry->GetRecord(j));
        }
        stage.m_used20 = 0;
        m_stages28.push_back(stage);
    }
}

int QuestObjectPlacer::IsReady() {
    Battle::CharacterFileHandle* handle = Battle::GetCharacterFileHandle(&m_files00, 0);
    if (handle != nullptr && !handle->vf02() && handle->IsFailed()) {
        return Battle::AreCharacterFilesReady(&m_files00);
    }
    return 1;
}

int QuestObjectPlacer::PlaceBalls(int stage) {
    int index = FindStage(stage);
    int count = GetRecordCount(index);
    if (count <= 0) {
        return 0;
    }
    for (int i = 0; i < 7; ++i) {
        // One place for the ball, by the weights of its records.
        int place = -1;
        {
            std::unordered_map<int, float> places;
            float total = 0.0f;
            for (int j = 0; j < count; ++j) {
                const LayoutRecord* record = GetRecord(index, j);
                if (record != nullptr && record->m_kind20 == kLayoutBall && record->m_id22 - 1 == i) {
                    total += static_cast<float>(record->m_value24);
                    const std::pair<const int, float> place(j, total);
                    places.insert(place);
                }
            }
            if (!(total > 0.0f)) {
                continue;
            }
            float value = m_random40.GetFlt();
            place = 0;
            for (auto it = places.begin(); it != places.end(); ++it) {
                if (1.0f / total * it->second >= value) {
                    place = it->first;
                    break;
                }
            }
            GetRecord(index, place);
        }
        if (place == -1) {
            continue;
        }
        const LayoutRecord* record = GetRecord(index, place);
        if (record == nullptr || record->m_kind20 != kLayoutBall) {
            continue;
        }
        int ball = record->m_id22 - 1;
        if (static_cast<unsigned int>(ball) > 6) {
            continue;
        }
        QuestDBObject* object = new (nullptr, -1, nullptr) QuestDBObject();
        if (object != nullptr) {
            object->m_nameb0 = record->m_name00;
            object->m_index90 = ball;
            PlacerQuest* quest = GetQuest();
            if (quest != nullptr && quest->m_objects918 != nullptr) {
                quest->m_objects918->Add(object);
            } else {
                delete object;
            }
        }
    }
    return 1;
}

inline const int* GetLink(const LayoutRecord* record) {
    return record != nullptr ? &record->m_link28 : nullptr;
}

int QuestObjectPlacer::PlaceCharas(int stage) {
    int index = FindStage(stage);
    int count = GetRecordCount(index);
    if (count <= 0) {
        return 0;
    }
    PlacerQuest* quest = GetQuest();
    if (quest == nullptr) {
        return 0;
    }
    // Members that take the character of another one get it first.
    for (int i = 0; i < quest->GetCastCount(); ++i) {
        PlacerCast* cast = quest->GetCast(i);
        if (cast == nullptr || (cast->m_state358 != 2 && cast->m_state358 != 5 && cast->m_state358 != 6)) {
            continue;
        }
        const int* link = GetLink(FindRecord(cast->GetPlayerIndex()));
        if (link != nullptr && *link != 0) {
            PlacerCast* master = quest->FindCast(*link);
            if (master != nullptr) {
                cast->m_team34c = master->GetPlayerIndex();
                cast->CopyChara(master);
                if (!(cast->m_flags2f8 & 0x100000)) {
                    master->m_flags2f8 |= 0x8000000;
                }
            }
        }
        cast->m_flags2f8 |= 0x100000;
    }
    for (int i = 0; i < count; ++i) {
        const LayoutRecord* record = GetRecord(index, i);
        if (record == nullptr) {
            continue;
        }
        if (record->m_kind20 != kLayoutNpc && record->m_kind20 != kLayoutShenron && record->m_kind20 != kLayoutNpcAnim) {
            continue;
        }
        QuestNpcObject* object;
        if (record->m_kind20 == kLayoutShenron) {
            object = new (nullptr, -1, nullptr) QuestShenronObject();
        } else if (record->m_kind20 == kLayoutNpcAnim) {
            QuestNpcCharaAnimObject* anim = new (nullptr, -1, nullptr) QuestNpcCharaAnimObject();
            if (anim != nullptr) {
                anim->SetMotionId(record->m_talk30);
            }
            object = anim;
        } else {
            object = new (nullptr, -1, nullptr) QuestNpcObject();
        }
        if (object == nullptr) {
            continue;
        }
        object->m_namea8 = record->m_name00;
        PlacerCast* cast = quest->GetCast(record->m_id22);
        if (cast != nullptr) {
            int chara = CharCodeToId(cast->m_spec40.GetCharaCode());
            int costume = cast->m_spec40.GetCostume();
            if (!(cast->m_flags2f8 & 4)) {
                delete object;
                continue;
            }
            object->Load(chara, costume, cast->m_spec40.GetQuestCharaId());
            if (cast->vf95() <= 0) {
                cast->vf103(record->m_value24);
            }
            if (record->m_value24 < 0) {
                if (!cast->vf97()) {
                    cast->vf106();
                }
            } else {
                cast->vf105();
            }
        }
        object->m_castIda0 = record->m_id22;
        object->m_castIda4 = record->m_link28;
        object->m_modelc8->SetIdleMotion(record->m_idle2c, record->m_motionKind32);
        object->m_modelc8->SetReplyMotion(record->m_reply2e, record->m_motionKind32);
        object->m_modelc8->SetTalkMotion(record->m_talk30, record->m_motionKind32);
        if (quest->m_objects918 != nullptr) {
            quest->m_objects918->Add(object);
        }
    }
    return 1;
}

inline int QuestObjectPlacer::IsUsed(int index, int number) {
    int count = static_cast<int>(m_stages28.size());
    if (count > 0 && index >= 0 && count > index) {
        PlacedStage& stage = m_stages28.at(index);
        if (static_cast<unsigned int>(number) <= 0x3f) {
            return static_cast<int>(stage.m_used20 & (1ull << number));
        }
    }
    return 0;
}

// PlacePickUps has this expanded, SetUsed is the function of the same.
__forceinline void QuestObjectPlacer::SetUsedInline(int index, int number) {
    int count = static_cast<int>(m_stages28.size());
    if (count > 0 && index >= 0 && count > index) {
        PlacedStage& stage = m_stages28.at(index);
        if (static_cast<unsigned int>(number) <= 0x3f) {
            stage.m_used20 |= 1ull << number;
        }
    }
}

int QuestObjectPlacer::PlacePickUps(int stage) {
    int index = FindStage(stage);
    int count = GetRecordCount(index);
    if (count <= 0) {
        return 0;
    }
    int number = 0;
    for (int i = 0; i < count; ++i) {
        const LayoutRecord* record = GetRecord(index, i);
        if (record == nullptr || record->m_kind20 != kLayoutPickUp) {
            continue;
        }
        if (!IsUsed(index, number)) {
            if (record->m_value24 > static_cast<int>(m_random40.GetInt() % 100)) {
                QuestPickUpObject* object = new (nullptr, -1, nullptr) QuestPickUpObject();
                if (object != nullptr) {
                    object->m_name98 = record->m_name00;
                    object->m_item90 = record->m_id22;
                    object->m_unkb8 = index;
                    object->m_unkbc = number;
                    PlacerQuest* quest = GetQuest();
                    if (quest != nullptr && quest->m_objects918 != nullptr) {
                        quest->m_objects918->Add(object);
                    } else {
                        delete object;
                    }
                }
            } else {
                SetUsedInline(index, number);
            }
        }
        ++number;
    }
    return 1;
}

void QuestObjectPlacer::Request(const char* name, int type) {
    std::ostringstream path;
    std::string folder(sub_140814970(type));
    path << "data/quest/" << folder << '/' << name << '/' << name << ".qsl";
    Battle::SetCharacterFile(&m_files00, 0, path.str().c_str(), 1, 0x80);
}

void QuestObjectPlacer::ShowStageParts(int stage) {
    int index = FindStage(stage);
    int count = GetRecordCount(index);
    if (count <= 0) {
        return;
    }
    PlacerStage* parts = g_1415827e8;
    if (parts == nullptr) {
        return;
    }
    for (int i = 0; i < count; ++i) {
        const LayoutRecord* record = GetRecord(index, i);
        if (record != nullptr && record->m_kind20 == kLayoutStagePart && record->m_id22 == 0) {
            parts->sub_14026b330(record->m_name00);
        }
    }
}

void QuestObjectPlacer::SetUsed(int index, int number) {
    SetUsedInline(index, number);
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
