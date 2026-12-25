#pragma once

#include <string>
#include <vector>
#include "Eva/EmMath.h"
#include "Eva/EmRandom.h"
#include "Game/Battle/CharacterFileTable.h"

namespace XG {
namespace Game {
namespace Quest {

// What a record of the layout file puts on the map.
enum LayoutKind {
    kLayoutPickUp = 0,         // id: record of the thing, value: chance in percent
    kLayoutNpc = 1,            // id: cast member
    kLayoutBall = 4,           // id: number of the dragon ball from 1, value: weight of this place
    kLayoutStagePart = 5,      // the name of a part of the stage
    kLayoutShenron = 6,
    kLayoutNpcAnim = 7,        // as 1, with one motion
};

struct LayoutRecord {
    char m_name00[0x20];  // point on the map
    short m_kind20;
    short m_id22;
    int m_value24;
    int m_link28;         // for characters: the cast member it belongs to
    short m_idle2c;
    short m_reply2e;
    short m_talk30;
    short m_motionKind32;
    unsigned char m_unknown34[0xc];
};
static_assert(sizeof(LayoutRecord) == 0x40, "record size");

// The records of one stage in the file.
struct LayoutStage {
    const LayoutRecord* GetRecord(unsigned int index) const {
        if (m_records0c != 0 && index < m_count0a) {
            unsigned int offset = index * sizeof(LayoutRecord) + m_records0c;
            if (offset != 0) {
                return reinterpret_cast<const LayoutRecord*>(reinterpret_cast<const char*>(this) + offset);
            }
        }
        return nullptr;
    }

    int m_stage00;  // 0x48: the stage at +0x448 of the quest
    unsigned char m_unknown04[6];
    unsigned short m_count0a;
    unsigned int m_records0c;
};

struct LayoutFile {
    const LayoutStage* GetStage(unsigned int index) const {
        if (m_stages14 == 0 || index >= m_count0c) {
            return nullptr;
        }
        const char* base = reinterpret_cast<const char*>(this);
        const unsigned int* offsets = reinterpret_cast<const unsigned int*>(base + m_stages14);
        if (offsets[index] == 0) {
            return nullptr;
        }
        return reinterpret_cast<const LayoutStage*>(base + offsets[index]);
    }

    unsigned char m_unknown00[0xc];
    unsigned short m_count0c;
    unsigned char m_unknown0e[6];
    unsigned int m_stages14;
};

// A stage of the file as it is kept while the quest runs.
struct PlacedStage {
    int m_stage00;
    std::vector<const LayoutRecord*> m_records08;
    unsigned __int64 m_used20;  // things of that number do not appear again
};
static_assert(sizeof(PlacedStage) == 0x28, "stage size");

// The object at +0x920 of the quest: reads the layout file of the quest
// ("data/quest/<folder>/<name>/<name>.qsl") and puts characters, things to
// pick up and dragon balls on the map. No RTTI. GUESS: all names.
struct QuestObjectPlacer {
    QuestObjectPlacer();   // 0x1408018d0
    ~QuestObjectPlacer();  // 0x140801920

    void Release();                                           // 0x140801960
    int PlaceBall(int ball, const Eva::EmVector* position);   // 0x140801af0
    const LayoutRecord* FindRecord(int id);                   // 0x140801cb0, in any stage
    const LayoutRecord* GetRecord(int index, int record);     // 0x140801de0
    std::string GetCharaName(int id, int stage);              // 0x140801ed0
    int GetRecordCount(int index);                            // 0x140802040
    const LayoutStage* GetStage(int index);                   // 0x1408020e0
    int FindStage(int stage);                                 // 0x140802120, -1: none
    int GetStageCount();                                      // 0x1408021c0
    void SetSeed();                                           // 0x1408021d0
    void Setup();                                             // 0x140802220
    int IsReady();                                            // 0x1408023d0
    int PlaceBalls(int stage);                                // 0x140802430
    int PlaceCharas(int stage);                               // 0x140802700
    int PlacePickUps(int stage);                              // 0x140802af0
    void Request(const char* name, int type);                 // 0x140802d20
    int RemoveBall(int ball);                                 // 0x140803040
    void ShowStageParts(int stage);                           // 0x140803700
    void SetUsed(int index, int number);                      // 0x1408037a0

private:
    const LayoutStage* GetStageInline(int index);
    int IsUsed(int index, int number);
    void SetUsedInline(int index, int number);

    Battle::CharacterFileTable m_files00;
    const LayoutFile* m_layout20;         // +0x20
    std::vector<PlacedStage> m_stages28;  // +0x28
    Eva::EmRandom m_random40;             // +0x40
};
static_assert(sizeof(QuestObjectPlacer) == 0x50, "observed layout end");

}  // namespace Quest
}  // namespace Game
}  // namespace XG
