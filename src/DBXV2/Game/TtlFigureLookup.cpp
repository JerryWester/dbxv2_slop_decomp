#include "Game/TtlFigureLookup.h"

namespace XG { namespace Game {

const TtlSkillRow* FindTtlSkillSecond(const TtlTable* table, int id, int level) {
    if (table == nullptr) return nullptr;
    const TtlSkillRow* rows = table->GetSecond<TtlSkillRow>();
    if (rows == nullptr) return nullptr;
    for (int i = 0; i < table->numSecond10; ++i) {
        if (rows[i].id00 == id && rows[i].level04 == level) return &rows[i];
    }
    return nullptr;
}

const TtlEnemyGroupRow* FindTtlEnemyGroup(const TtlTable* table, int id) {
    if (table == nullptr) return nullptr;
    const TtlEnemyGroupRow* rows = table->GetSecond<TtlEnemyGroupRow>();
    if (rows == nullptr) return nullptr;
    for (int i = 0; i < table->numSecond10; ++i) {
        if (rows[i].id00 == id) return &rows[i];
    }
    return nullptr;
}

const TtlEnemyRow* FindTtlEnemy(const TtlTable* table, int id) {
    if (table == nullptr) return nullptr;
    const TtlEnemyRow* rows = table->GetFirst<TtlEnemyRow>();
    if (rows == nullptr) return nullptr;
    for (int i = 0; i < table->numFirst08; ++i) {
        if (rows[i].id00 == id) return &rows[i];
    }
    return nullptr;
}

const Event::TtlFigureMaster* GetTtlFigureMaster(const TtlTable* table, short index) {
    if (table == nullptr) return nullptr;
    const TtlFigureMasterRow* rows = table->GetFirst<TtlFigureMasterRow>();
    if (rows == nullptr || index < 0) return nullptr;
    return &rows[index].master00;
}

const TtlFigureGrowthRow* FindTtlFigureGrowth(const TtlTable* table, int id) {
    if (table == nullptr) return nullptr;
    const TtlFigureGrowthRow* rows = table->GetSecond<TtlFigureGrowthRow>();
    if (rows == nullptr) return nullptr;
    for (int i = 0; i < table->numSecond10; ++i) {
        if (rows[i].id10 == id) return &rows[i];
    }
    return nullptr;
}

const TtlFigurePoseRow* FindTtlFigurePose(const TtlTable* table, short id) {
    if (table == nullptr) return nullptr;
    const TtlFigurePoseRow* rows = table->GetFirst<TtlFigurePoseRow>();
    if (rows == nullptr) return nullptr;
    for (int i = 0; i < table->numFirst08; ++i) {
        if (rows[i].id00 == id) return &rows[i];
    }
    return nullptr;
}

const TtlMasterLevelRow* FindTtlMasterLevel(const TtlTable* table, int level) {
    if (table == nullptr) return nullptr;
    const TtlMasterLevelRow* rows = table->GetFirst<TtlMasterLevelRow>();
    if (rows == nullptr) return nullptr;
    for (int i = 0; i < table->numFirst08; ++i) {
        if (rows[i].level00 == level) return &rows[i];
    }
    return nullptr;
}

const TtlSkillRow* FindTtlSkillFirst(const TtlTable* table, int id, int level) {
    if (table == nullptr) return nullptr;
    const TtlSkillRow* rows = table->GetFirst<TtlSkillRow>();
    if (rows == nullptr) return nullptr;
    for (int i = 0; i < table->numFirst08; ++i) {
        if (rows[i].id00 == id && rows[i].level04 == level) return &rows[i];
    }
    return nullptr;
}

int CountTtlSkillSecond(const TtlTable* table) {
    if (table == nullptr) return 0;
    const TtlSkillRow* rows = table->GetSecond<TtlSkillRow>();
    if (rows == nullptr) return 0;
    int count = 0;
    for (int i = 0; i < table->numSecond10; ++i) {
        if (rows[i].unk98 == 0 && rows[i].level04 == 0) ++count;
    }
    return count;
}

}}  // namespace XG::Game
