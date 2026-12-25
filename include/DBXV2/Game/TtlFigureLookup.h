#pragma once

// Lookups in the tables that Game/TtlTdbData hands out. GUESS: all names here;
// the file names, the strides and the compared fields are observed.
namespace XG { namespace Game {

// The start of every .tdb file: one or two lists of records.
struct TtlTable {
    unsigned char unk00[8];
    int numFirst08;
    unsigned int offsetFirst0c;
    int numSecond10;
    unsigned int offsetSecond14;
    unsigned char unk18[8];

    template <class T> const T* GetFirst() const {
        if (offsetFirst0c < sizeof(TtlTable)) return nullptr;
        return reinterpret_cast<const T*>(reinterpret_cast<const char*>(this) + offsetFirst0c);
    }
    template <class T> const T* GetSecond() const {
        if (offsetSecond14 < sizeof(TtlTable)) return nullptr;
        return reinterpret_cast<const T*>(reinterpret_cast<const char*>(this) + offsetSecond14);
    }
};
static_assert(sizeof(TtlTable) == 0x20, "smallest offset");

// TTL_skill_list.tdb, both lists
struct TtlSkillRow {
    int id00;
    int level04;  // GUESS
    int unk08;
    int type0c;   // selects the text
    unsigned char unk10[0x88];
    int unk98;
};
static_assert(sizeof(TtlSkillRow) == 0x9c, "record stride");

// TtlEnemyDataList.tdb
struct TtlEnemyRow {
    int id00;
    unsigned char unk04[0x14];
};
struct TtlEnemyGroupRow {
    int id00;
    unsigned char unk04[0x3c];
};

// TtlFigureDataList.tdb, the first and the second list
struct TtlFigureMasterRow {
    short id00;
    short picture02;      // number of its pictures
    unsigned char unk04;
    unsigned char rank05;  // GUESS
    unsigned char unk06[0x22];
    int skill28;
    short cost2c;         // GUESS
    unsigned char unk2e[0x1e];
};
static_assert(sizeof(TtlFigureMasterRow) == 0x4c, "record stride");
struct TtlFigureGrowthRow {
    unsigned char unk00[0x10];
    int id10;
};

// TtlFigurePoseList.tdb
struct TtlFigurePoseRow {
    int id00;
    int unk04;
    int character08;
    int unk0c;
    int costume10;
    unsigned char unk14[0x24];
};

// TtlMasterLevelTable.tdb
struct TtlMasterLevelRow {
    int level00;
    unsigned char unk04[0x10];
};

const TtlSkillRow* FindTtlSkillSecond(const TtlTable* table, int id, int level);        // 0x1408a6b30
const TtlEnemyGroupRow* FindTtlEnemyGroup(const TtlTable* table, int id);               // 0x1408a6b90
const TtlEnemyRow* FindTtlEnemy(const TtlTable* table, int id);                         // 0x1408a6be0
const TtlFigureMasterRow* GetTtlFigureMaster(const TtlTable* table, short index);       // 0x1408a6c30
const TtlFigureGrowthRow* FindTtlFigureGrowth(const TtlTable* table, int id);           // 0x1408a6c60
const TtlFigurePoseRow* FindTtlFigurePose(const TtlTable* table, short id);             // 0x1408a6cc0
const TtlMasterLevelRow* FindTtlMasterLevel(const TtlTable* table, int level);          // 0x1408a6d80
const TtlSkillRow* FindTtlSkillFirst(const TtlTable* table, int id, int level);         // 0x1408a6dd0
// Rows of the second list with neither a level nor unk98.
int CountTtlSkillSecond(const TtlTable* table);  // 0x1408a6e30

}}  // namespace XG::Game
