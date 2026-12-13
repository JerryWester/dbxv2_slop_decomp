#include "Game/Quest/Cate/QuestGambitCategory.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {

// GUESS views of what the gambit category touches. Only the fields it uses.
#define XG_GAMBIT_SLOT(n) virtual void vf##n() = 0;
struct QuestCast {
    XG_GAMBIT_SLOT(00) XG_GAMBIT_SLOT(01) XG_GAMBIT_SLOT(02) XG_GAMBIT_SLOT(03) XG_GAMBIT_SLOT(04)
    XG_GAMBIT_SLOT(05) XG_GAMBIT_SLOT(06) XG_GAMBIT_SLOT(07) XG_GAMBIT_SLOT(08) XG_GAMBIT_SLOT(09)
    XG_GAMBIT_SLOT(10) XG_GAMBIT_SLOT(11) XG_GAMBIT_SLOT(12) XG_GAMBIT_SLOT(13) XG_GAMBIT_SLOT(14)
    XG_GAMBIT_SLOT(15) XG_GAMBIT_SLOT(16) XG_GAMBIT_SLOT(17) XG_GAMBIT_SLOT(18) XG_GAMBIT_SLOT(19)
    XG_GAMBIT_SLOT(20) XG_GAMBIT_SLOT(21) XG_GAMBIT_SLOT(22) XG_GAMBIT_SLOT(23) XG_GAMBIT_SLOT(24)
    XG_GAMBIT_SLOT(25) XG_GAMBIT_SLOT(26) XG_GAMBIT_SLOT(27) XG_GAMBIT_SLOT(28) XG_GAMBIT_SLOT(29)
    XG_GAMBIT_SLOT(30) XG_GAMBIT_SLOT(31) XG_GAMBIT_SLOT(32) XG_GAMBIT_SLOT(33) XG_GAMBIT_SLOT(34)
    XG_GAMBIT_SLOT(35) XG_GAMBIT_SLOT(36) XG_GAMBIT_SLOT(37) XG_GAMBIT_SLOT(38) XG_GAMBIT_SLOT(39)
    XG_GAMBIT_SLOT(40) XG_GAMBIT_SLOT(41) XG_GAMBIT_SLOT(42) XG_GAMBIT_SLOT(43) XG_GAMBIT_SLOT(44)
    XG_GAMBIT_SLOT(45) XG_GAMBIT_SLOT(46) XG_GAMBIT_SLOT(47) XG_GAMBIT_SLOT(48) XG_GAMBIT_SLOT(49)
    XG_GAMBIT_SLOT(50) XG_GAMBIT_SLOT(51) XG_GAMBIT_SLOT(52) XG_GAMBIT_SLOT(53) XG_GAMBIT_SLOT(54)
    XG_GAMBIT_SLOT(55) XG_GAMBIT_SLOT(56) XG_GAMBIT_SLOT(57) XG_GAMBIT_SLOT(58) XG_GAMBIT_SLOT(59)
    XG_GAMBIT_SLOT(60) XG_GAMBIT_SLOT(61) XG_GAMBIT_SLOT(62) XG_GAMBIT_SLOT(63) XG_GAMBIT_SLOT(64)
    XG_GAMBIT_SLOT(65) XG_GAMBIT_SLOT(66) XG_GAMBIT_SLOT(67) XG_GAMBIT_SLOT(68) XG_GAMBIT_SLOT(69)
    XG_GAMBIT_SLOT(70) XG_GAMBIT_SLOT(71) XG_GAMBIT_SLOT(72) XG_GAMBIT_SLOT(73) XG_GAMBIT_SLOT(74)
    virtual int IsActive() = 0;  // [75]
    XG_GAMBIT_SLOT(76) XG_GAMBIT_SLOT(77) XG_GAMBIT_SLOT(78) XG_GAMBIT_SLOT(79)
    XG_GAMBIT_SLOT(80) XG_GAMBIT_SLOT(81) XG_GAMBIT_SLOT(82) XG_GAMBIT_SLOT(83) XG_GAMBIT_SLOT(84)
    virtual int GetTeam() = 0;  // [85]
    XG_GAMBIT_SLOT(86)
    virtual int GetCharacter() = 0;  // [87]

    int GetIndex();  // sub_1407de420

    unsigned char m_unknown008[0x2dc - 8];
    int m_team2dc;
    unsigned char m_unknown2e0[0x304 - 0x2e0];
    unsigned int m_flags304;
};
#undef XG_GAMBIT_SLOT

struct GambitQuestMap {
    QuestCast* GetCast(int index);  // sub_1407e2e30
    int GetCastCount();             // sub_1407e2eb0
};

struct GambitQuestFlags {
    void Add(int flag);          // sub_14081a630
    void Set(int flag, int on);  // sub_14081a8d0
};

struct GambitQuestSystem {
    QuestCast* GetCastOfPlayer(int player);  // sub_140233560
    int GetPartyCharacter(int index);        // sub_14080e810

    unsigned char m_unknown000[0x950];
    GambitQuestFlags* m_flags950;
    unsigned char m_unknown958[0x960 - 0x958];
    GambitQuestMap* m_map960;
};
extern GambitQuestSystem* g_1415681b8;

// The bonus goal thresholds (table 0x182, record 0).
struct GambitGoals {
    int m_time00;
    int m_score04;
    int m_score08;
    int m_time0c;
    int m_time10;
};
struct GambitGoalTable {
    GambitGoals* GetRecord(int index);  // sub_1401961d0
};
struct GambitTables {
    GambitGoalTable* GetTable(int id);  // sub_14019e910
};
struct GambitRanking {
    int GetScore();             // sub_1401a1db0
    int GetPenalty(int team);   // sub_1401a1e80

    GambitTables* GetTables() { return &m_tables1368; }

    unsigned char m_unknown0000[0x1368];
    GambitTables m_tables1368;
};
struct GambitTimer {
    float GetLimit();    // sub_14017aa90
    float GetElapsed();  // sub_14017aaa0
};
struct GambitSelect {
    int GetIndex();  // nt_training_qol_140092050: the local player's slot
};
struct GambitBattleSystem {
    GambitTimer* GetTimer() { return &m_timer58; }
    GambitRanking* GetRanking() { return &m_rankingd5e0; }

    unsigned char m_unknown0000[0x58];
    GambitTimer m_timer58;
    unsigned char m_unknown0059[0x7c - 0x59];
    GambitSelect m_select7c;
    unsigned char m_unknown007d[0xd5e0 - 0x7d];
    GambitRanking m_rankingd5e0;
};
extern GambitBattleSystem* g_1415681c0;

void UnlockQuestGoal(int goal, int a, int b);  // sub_1408198e0

namespace Cate {

QuestGambitCategory::QuestGambitCategory(int type) : QuestCateInterface(type), m_unlocked24(0) {
    m_bosses18[0] = -1;
    m_bosses18[1] = -1;
    m_bosses18[2] = -1;
}

int QuestGambitCategory::GetBoss(int team) {
    if (team >= 3) {
        return -1;
    }
    return m_bosses18[team];
}

int QuestGambitCategory::IsBossOfTeam(int team) {
    GambitQuestSystem* quest = g_1415681b8;
    for (int boss : m_bosses18) {
        QuestCast* cast;
        if (quest->m_map960 != nullptr && boss >= 0 && boss < quest->m_map960->GetCastCount() &&
            (cast = quest->m_map960->GetCast(boss)) != nullptr && cast->IsActive() && team == cast->GetTeam()) {
            return 1;
        }
    }
    return 0;
}

void QuestGambitCategory::Unlock(int goal) {
    unsigned int bit = 1 << goal;
    if (!(m_unlocked24 & bit)) {
        UnlockQuestGoal(goal, -1, 0);
        m_unlocked24 |= bit;
    }
}

void QuestGambitCategory::vf03(void* owner, QuestCast* cast) {
    if (owner != nullptr && cast != nullptr && (cast->m_flags304 & 8)) {
        int& boss = m_bosses18[cast->m_team2dc];
        boss = cast->GetIndex();
    }
}

void QuestGambitCategory::vf14() {
    GambitQuestSystem* quest = g_1415681b8;
    if (quest != nullptr && quest->m_flags950 != nullptr) {
        quest->m_flags950->Add(8);
    }
}

void QuestGambitCategory::vf06(float delta) {
    GambitQuestSystem* quest = g_1415681b8;
    GambitBattleSystem* battle;
    GambitRanking* ranking;
    GambitTables* tables;
    QuestCast* player;
    if (quest != nullptr && (battle = g_1415681c0) != nullptr && (ranking = battle->GetRanking()) != nullptr &&
        (tables = ranking->GetTables()) != nullptr &&
        (player = quest->GetCastOfPlayer(battle->m_select7c.GetIndex())) != nullptr) {
        int team = player->m_team2dc;
        int score = ranking->GetScore();
        GambitGoals* goals = tables->GetTable(0x182)->GetRecord(0);
        if (goals != nullptr) {
            score -= ranking->GetPenalty(team);
            if (score <= goals->m_score04) {
                Unlock(1);
            }
            if (score <= goals->m_score08) {
                Unlock(2);
            }
            GambitTimer* timer = battle->GetTimer();
            if (timer != nullptr) {
                float elapsed = timer->GetLimit() - timer->GetElapsed();
                if (elapsed <= static_cast<float>(goals->m_time10)) {
                    Unlock(5);
                }
                if (elapsed <= static_cast<float>(goals->m_time0c)) {
                    Unlock(4);
                }
            }
        }
    }

    quest = g_1415681b8;
    GambitQuestFlags* flags;
    if (quest != nullptr && (battle = g_1415681c0) != nullptr && (ranking = battle->GetRanking()) != nullptr &&
        (tables = ranking->GetTables()) != nullptr &&
        (player = quest->GetCastOfPlayer(battle->m_select7c.GetIndex())) != nullptr &&
        (flags = quest->m_flags950) != nullptr) {
        int inTime = 0;
        GambitTimer* timer = battle->GetTimer();
        if (timer != nullptr) {
            GambitGoals* goals = tables->GetTable(0x182)->GetRecord(0);
            if (goals != nullptr) {
                float elapsed = timer->GetLimit() - timer->GetElapsed();
                if (static_cast<float>(goals->m_time00) >= elapsed) {
                    inTime = 1;
                }
            }
        }
        flags->Set(4, inTime);
        int inParty = 0;
        for (int i = 0; i < 3; ++i) {
            if (quest->GetPartyCharacter(i) == player->GetCharacter()) {
                inParty = 1;
                break;
            }
        }
        flags->Set(2, inParty);
    }
}

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
