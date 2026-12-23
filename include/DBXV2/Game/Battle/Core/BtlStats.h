#pragma once
// XG::Game::Battle::Core::BtlStats: what the fighters did in a battle. Mob and its
// states report every hit, skill, defeat and item; the results screen, the quests
// and the online statistics read it back. The class name is from RTTI, the other
// names are GUESSes.
#include <list>
#include <unordered_map>

#include "XG/Monitor.h"
#include "XG/Singleton.h"

namespace XG { namespace Game { namespace Battle {

class Mob;

namespace Core {

// Kinds of attacks.
enum BtlStatsKind {
    BTL_STATS_NONE = 0,
    BTL_STATS_LIGHT = 1,
    BTL_STATS_HEAVY = 2,
    BTL_STATS_SKILL3 = 3,
    BTL_STATS_SKILL4 = 4,
    BTL_STATS_SKILL5 = 5,
    BTL_STATS_KINDS = 8,
    BTL_STATS_ALL = 9
};

// Statistics of one fighter (0xbd8 bytes).
struct BtlStatsRecord {
    enum { kMobs = 14, kSlots = 9, kSkillTypes = 6 };

    // Uses of one attack and whom it hit.
    struct Attack {
        int m_uses00;
        int m_hits04[kMobs];
        int m_lastId3c[kMobs];  // attack that hit last, so that it counts once
    };
    struct Partner {
        int m_isLocal00;
        int m_chara04;
        int m_costume08;
    };
    // A combination attack.
    struct Combination {
        Combination() {}
        Combination(int isLocal1, int chara1, int costume1, int isLocal2, int chara2, int costume2, int chara) {
            m_owner00.m_isLocal00 = isLocal1;
            m_owner00.m_chara04 = chara1;
            m_owner00.m_costume08 = costume1;
            m_partner0c.m_isLocal00 = isLocal2;
            m_partner0c.m_chara04 = chara2;
            m_partner0c.m_costume08 = costume2;
            m_chara18 = chara;
        }
        Partner m_owner00;
        Partner m_partner0c;
        int m_chara18;
    };
    struct SkillCounts {
        void Clear();
        int m_super00;
        int m_ultimate04;
        int m_evasive08;
        int m_kinds0c[5];
    };
    // Numbers of the raids.
    struct RaidCounts {
        void Clear();  // inlined
        std::unordered_map<int, int> m_keys00;
        int m_values40[13];
    };

    BtlStatsRecord() : m_lastKindb58(0), m_lastSkillb5c(0) {}  // 0x140175db0
    int GetDefeats(int kind);                                 // 0x140176fb0
    void GetCombination(int index, Combination* out);         // 0x140176fd0
    int GetCombinationCount();                                // 0x140177040
    // How often attacks of a kind hit a fighter; -1 for all of them.
    int GetHits(int kind, int index);                         // 0x1401770b0
    int GetSkillOf(int kind);                                 // 0x140177190, -1 when the last one was of another kind
    void GetSkills(int type, std::unordered_map<int, int>* out);  // 0x1401771b0
    int GetItemCount(int id);                                 // 0x140177250
    int GetSkillUses(int index, int kind, int id);            // 0x140177280
    void Reset();                                             // 0x14017a050
    void ResetInline();                                       // inlined

    Attack m_slots000[kSlots];             // by slot of the skill
    Attack m_kinds414[BTL_STATS_KINDS];    // by BtlStatsKind
    int m_totalUses7b4;
    int m_totalHits7b8;
    SkillCounts m_skills7bc;               // the skills it brought
    int m_defeated7dc[kMobs];              // how often it beat each fighter
    int m_defeated814[kMobs];              // the same by the state of the beaten one
    int m_defeated84c[kMobs];
    int m_defeats884[3];
    int m_defeatCount890;                  // how often it was beaten
    int m_justGuards894;
    int m_count898;
    int m_count89c;
    int m_items8a0;
    int m_guardBreaks8a4;
    int m_guardsBroken8a8;
    float m_damage8ac;
    float m_maxDamage8b0;
    int m_shots8b4;
    int m_count8b8;
    int m_count8bc;
    int m_count8c0;
    int m_count8c4;
    int m_count8c8;
    int m_count8cc;
    int m_count8d0;
    int m_count8d4;
    int m_count8d8;
    int m_count8dc;
    int m_count8e0;
    int m_form8e4;
    int m_count8e8;
    int m_flag8ec;
    int m_count8f0;
    int m_count8f4;
    int m_count8f8;
    int m_count8fc;
    int m_count900;
    int m_count904;
    int m_super908[4];                     // uses of the skill in each slot
    int m_ultimate918[2];
    int m_evasive920;
    int m_awoken924;
    int m_types928[5];
    int m_guards93c;
    int m_guards940;
    int m_wakeups944;
    int m_wakeups948;
    float m_stamina94c;
    float m_seconds950;
    int m_specials954;
    int m_count958;
    int m_maxCombo95c;
    int m_charged960[7];                   // by slot
    int m_defeated97c[kMobs];              // beaten in form 28
    std::list<Combination> m_combinations9b8;
    std::list<std::pair<int, int> > m_items9c8;             // id and how many
    std::unordered_map<int, int> m_usedSkills9d8[kSkillTypes];  // id and how often
    int m_lastKindb58;                     // the skill that ended a fight, -1 for none
    int m_lastSkillb5c;
    RaidCounts m_raidb60;
};

class BtlStats : public Singleton<BtlStats> {
public:
    enum { kMobs = BtlStatsRecord::kMobs };

    BtlStats();                                               // 0x140175d10
    virtual ~BtlStats() {}
    BtlStatsRecord* GetRecord(int index);                     // 0x140177050
    static int GetKind(const void* entry);                    // 0x1401771d0, kind of a command entry
    void AddCharged(int index, int slot);                     // 0x1401773a0
    void Add8DC(int index);                                   // 0x140177530
    void Add900(int index);                                   // 0x1401775f0
    void Add8E8(int index);                                   // 0x1401776b0
    void AddRaidBAC(int index);                               // 0x140177770
    void Swap(int index1, int index2);                        // 0x1401777d0
    void AddRaidBA0(int index);                               // 0x1401778d0
    void AddCombination(int index, int owner, int partner, int chara);  // 0x140177930
    void SetCombo(int index, int combo);                      // 0x140177a90
    void AddSkillType(int index, int type);                   // 0x140177b00
    void SetLastSkill(int index, int kind, int skill);        // 0x140177c30
    void AddUsedSkill(int index, int type, int skill);        // 0x140177cb0
    void AddSkillUse(int index, int slot);                    // 0x140177d90
    void Clear8EC(int index);                                 // 0x140177f10
    void AddDefeat(int index, int kind, int by);              // 0x140177fd0
    void Set8C0(int index);                                   // 0x140178130
    void Set8CC(int index);                                   // 0x1401781f0
    void SetForm(int index, int form);                        // 0x1401782b0
    void Set8C4(int index);                                   // 0x140178370
    void Set8C8(int index);                                   // 0x140178430
    void Set8D0(int index);                                   // 0x1401784f0
    void CountSkills(int index, Mob* mob);                    // 0x1401785b0
    void AddGuardBreak(int index);                            // 0x1401786f0
    void AddGuardBroken(int index);                           // 0x1401787b0
    void AddGuard940(int index);                              // 0x140178810
    void AddGuard(int index);                                 // 0x140178880
    void AddDamage(int index, float damage);                  // 0x140178940
    void AddItem(int index, int id);                          // 0x140178a10
    void AddItemUse(int index);                               // 0x140178b10
    void Add8D4(int index);                                   // 0x140178bc0
    void AddJustGuard(int index);                             // 0x140178c80
    void AddRaidBA8(int index);                               // 0x140178d90
    void SetMaxDamage(int index, float damage);               // 0x140178df0
    void AddRaidBB0(int index);                               // 0x140178e70
    void AddRaidKey(int index, int key);                      // 0x140178ed0
    void AddRaidBA4(int index);                               // 0x140179000
    void AddRaidBBC(int index, int value);                    // 0x140179060
    void AddRaidBC0(int index, int value);                    // 0x1401790d0
    void AddRaidBB4(int index, int value);                    // 0x140179140
    void AddRaidBB8(int index, int value);                    // 0x1401791b0
    void AddRaidBCC(int index, int value);                    // 0x140179220
    void AddRaidBD0(int index, int value);                    // 0x140179290
    void AddRaidBC8(int index, int value);                    // 0x140179300
    void AddRaidBC4(int index, int value);                    // 0x140179370
    void AddWakeup944(int index);                             // 0x1401793e0
    void AddWakeup948(int index);                             // 0x1401794a0
    void AddStamina(int index, float stamina);                // 0x140179560
    void Add8B8(int index);                                   // 0x1401795d0
    void Add8BC(int index);                                   // 0x140179690
    void AddShot(int index);                                  // 0x140179750
    // Count an attack; slot is -1 without a skill. Return whether it counted.
    int AddHit(int index, int target, int kind, int slot, unsigned short id);  // 0x140179810
    int AddAttack(int index, int kind, int slot);             // 0x1401799d0
    void AddSeconds(int index, float seconds);                // 0x140179b50
    void Add904(int index);                                   // 0x140179c30
    void Add8E0(int index);                                   // 0x140179cf0
    int Add89C(int index);                                    // 0x140179db0
    int Add898(int index);                                    // 0x140179e90
    void UpdateTotals();                                      // 0x140179f70
    void Reset();                                             // 0x14017a2d0

private:
    static void Log(int index, int action, __int64 value);    // inlined

    XG::Monitor m_monitor08;
    BtlStatsRecord m_records30[kMobs];
    BtlStatsRecord m_recordsa600[kMobs];
};

static_assert(sizeof(BtlStatsRecord) == 0xbd8, "record size");
static_assert(sizeof(BtlStats) == 0x14bd0, "statistics size");

} } } }  // namespace XG::Game::Battle::Core
