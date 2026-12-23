#pragma once
#include <vector>
#include "Eva/EmMath.h"
#include "Game/Battle/BattleAIMemory.h"
#include "Game/Battle/IAiBehavior.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

class Mob;

// RTTI: vtable 0x140f66f38.
class BattleAILayoutFixer {
public:
    virtual ~BattleAILayoutFixer() {}  // deleting 0x14006f840
    static void operator delete(void* p) { XG::HeapFree(p); }
};

struct BattleAIObj2A8 {
    ~BattleAIObj2A8();          // 0x1400816e0
    void Func81F70(BattleAIMemory* memory);  // 0x140081f70
    void Func81FF0();           // 0x140081ff0
};
struct BattleAIObj2B0 {
    ~BattleAIObj2B0();  // 0x14007b590, an empty body that many functions share

    unsigned char m_unk00[0x10];
    void* m_unk10;  // +0x10, cleared with the behavior
};
struct BattleAIObj2A0 {
    void Func7F310(BattleAIObj2A8* other);  // 0x14007f310

    unsigned char m_unk00[0x1c];
    int m_unk1c;
};
struct BattleAIRules;  // its word +0x388 has a bit for each skill slot

// A rule of the AI file: an order and the up to three conditions for it.
struct BattleAIRule {
    unsigned char m_unk00[0x8];
    short m_unk08;
    unsigned char m_unk0a[0x2];
    int m_who[3];         // +0x0c, see BattleAI::GetWatched; 1 is the target
    int m_conditions[3];  // +0x18, BattleAI::Condition, -1 for none
    int m_values[3];      // +0x24
    unsigned char m_unk30[0x8];
    int m_order;          // +0x38, as BattleAIMemory::m_order
};

// Plays a fighter by pressing the buttons of its Command (RTTI, vtable
// 0x140f66f48). Mob.h sees this class as MobStatusHook. GUESS: all member and
// method names.
class BattleAI : public BattleAILayoutFixer {
public:
    friend class AIBehaviorMove;
    friend class AIBehaviorQuest;

    explicit BattleAI(Mob* mob);  // 0x14006f240
    virtual ~BattleAI();          // 0x14006f550
    virtual void vf01();                 // 0x140070050
    virtual void vf02(Fix16 seconds);    // 0x1400701e0
    virtual void vf03(Fix16 seconds);    // 0x14006fa20

    int GetMode() const;                 // 0x14006f880, a body that many getters share
    void* GetFile(int own);              // 0x14006f8a0
    int IsSkillUnusable(int action, const BattleAIRules* rules);  // 0x14006f8e0
    int Func06FA10(int arg);             // 0x14006fa10
    void Func06FFE0();                   // 0x14006ffe0
    void ClearCounter();                 // 0x140070000
    void Restart();                      // 0x140070010
    void Func070060(int arg);            // 0x140070060
    void SetMode(int mode);              // 0x140070070
    void ClearUnk2B0() {
        if (m_obj2b0 != nullptr) m_obj2b0->m_unk10 = nullptr;
    }
    void SetAction(unsigned int action);  // 0x140070090
    void SetUnk328(int value);           // 0x1400700a0
    void SetUnk320(int value);           // 0x1400700b0
    void SetFile(void* file);            // 0x1400700c0
    void Func0700D0(int arg);            // 0x1400700d0
    void SetGoal(int kind, int unk0, int unk1, float x, float y, float z);  // 0x1400700e0
    void SetUnk2A0(int value);           // 0x1400701b0
    void SetUnk324(int value);           // 0x1400701c0
    void Func0701D0(int arg);            // 0x1400701d0

private:
    struct Entry {
        void* m_unk00;
        int m_unk08;
    };
    // The last seen state of a fighter that the AI watches.
    struct Watched {
        Watched() : m_bac_id(-1), m_receiver(-1), m_flags(0), m_unk0c(0), m_state(0) {}

        int m_bac_id;
        int m_receiver;
        unsigned int m_flags;
        int m_unk0c;
        int m_state;
    };

    // What a rule can ask. "Who" is the fighter that it names. GUESS: names.
    enum Condition {
        CONDITION_NONE = -1,
        CONDITION_HEALTH_FROM = 0,  // percent
        CONDITION_HEALTH_BELOW = 1,
        CONDITION_RANGE_0 = 2,  // how far the target is
        CONDITION_RANGE_1 = 3,
        CONDITION_RANGE_2 = 4,
        CONDITION_RANGE_3 = 5,
        CONDITION_RANGE_0_VALUE = 6,  // the same with a value that is not used
        CONDITION_RANGE_1_VALUE = 7,
        CONDITION_RANGE_2_VALUE = 8,
        CONDITION_RANGE_3_VALUE = 9,
        CONDITION_DAMAGED = 10,
        CONDITION_KI_FROM = 11,  // bars
        CONDITION_KI_BELOW = 12,
        CONDITION_CHANCE = 13,  // percent
        CONDITION_ALLY_FIGHTS = 14,  // the fighter with this index
        CONDITION_ENEMY_FIGHTS = 15,
        CONDITION_TARGET_LOOKS_AWAY = 16,
        CONDITION_GUARDS = 17,
        CONDITION_18 = 18,  // keeps the result of the condition before it
        CONDITION_19 = 19,
        CONDITION_STAMINA_FROM = 20,  // bars
        CONDITION_STAMINA_BELOW = 21,
        CONDITION_STAMINA_BREAK = 22,
        CONDITION_TARGET_SIDE = 23,
        CONDITION_HEIGHT = 24,
        CONDITION_GIANT_STATE_4 = 25,
        CONDITION_GIANT_STATE_7 = 26,
        CONDITION_AIMS_GIANT_4 = 27,
        CONDITION_AIMS_GIANT_6 = 28,
        CONDITION_AIMS_GIANT_7 = 29,
        CONDITION_GIANT_GAUGE_FROM = 30,  // percent
        CONDITION_GIANT_GAUGE_BELOW = 31,
        CONDITION_TARGET_ABOVE_OR_BELOW = 32,
        CONDITION_ULTIMATE = 33,
        CONDITION_LEFT_DOWN_RECOVERY = 34,
        CONDITION_TIME_FROM = 35,  // seconds
        CONDITION_TIME_BELOW = 36,
        CONDITION_TIMER_0_FROM = 37,
        CONDITION_TIMER_0_BELOW = 38,
        CONDITION_TIMER_1_FROM = 39,
        CONDITION_TIMER_1_BELOW = 40,
        CONDITION_TIMER_2_FROM = 41,
        CONDITION_TIMER_2_BELOW = 42,
        CONDITION_TIMER_3_FROM = 43,
        CONDITION_TIMER_3_BELOW = 44,
        CONDITION_45 = 45,
        CONDITION_46 = 46,
        CONDITION_STARTED_SKILL = 47,
        CONDITION_VALUE_1F30_SET = 48,
        CONDITION_BLOWN_DOWN = 49,
        CONDITION_HIT = 50,
        CONDITION_LIES = 51,
        CONDITION_SUPER = 52,
        CONDITION_ENDED_BLAST = 53,
        CONDITION_HEIGHT_TO_ME = 54,  // 0 above, 1 level, 2 below
        CONDITION_LEVEL_ABOVE = 55,
        CONDITION_LEVEL_UP_TO = 56,
        CONDITION_ACTION_0 = 57,
        CONDITION_ACTION_1 = 58,
        CONDITION_ACTION_2 = 59,
        CONDITION_ACTION_3 = 60,
        CONDITION_ACTION_4 = 61,
        CONDITION_ACTION_5 = 62,
        CONDITION_ACTION_6 = 63,
        CONDITION_ULTIMATE_ID = 64,
        CONDITION_AIMS_OTHER_GIANT_4 = 65,
        CONDITION_AIMS_OTHER_GIANT_6 = 66,
        CONDITION_ENEMIES_ON_GROUND = 67,
        CONDITION_HEIGHT_68 = 68,
        CONDITION_OTHER_GIANT_GAUGE_FROM = 69,  // percent
        CONDITION_OTHER_GIANT_GAUGE_BELOW = 70,
        CONDITION_SKILL_PHASE = 71,
        CONDITION_LIST_HAS = 72,
        CONDITION_LIST_LACKS = 73,
        CONDITION_NEAR_GROUND = 74,
        CONDITION_TRANSFORMATION = 75,
        CONDITION_LIMIT_BURST = 76,
        CONDITION_BLOCKS = 77,
        CONDITION_SUPER_TYPE = 78,
        CONDITION_PARTNERS_DOWN = 79,
        CONDITION_TARGET_FACING = 80,
        CONDITION_ACTION_7 = 81,
        CONDITION_HOLDS = 82,
        CONDITION_COOLDOWN_OVER = 83,
        CONDITION_COOLDOWN_RUNS = 84,
        CONDITION_PLAYER = 85,
        CONDITION_COMPUTER = 86,
    };

    int CheckRule(const BattleAIRule* rule, int needs08);  // 0x1400719c0
    int IsInAction(Mob* mob, int kind, int part);          // 0x140073330
    int Check190(int set);                                   // 0x140073800
    int CheckOtherGiantGauge(Mob* mob, int percent, int from);  // 0x140073840
    int AimsAtOtherGiant(Mob* mob, int state);             // 0x1400738c0
    int CheckTimer(int index, float seconds, int from);    // 0x140073930
    int IsFighting(int index, int ally);                   // 0x1400739b0
    int IsGiantState(Mob* mob, int state);                 // 0x140073a50
    int CheckGiantGauge(Mob* mob, int percent, int from);  // 0x140073aa0
    int AimsAtGiant(Mob* mob, int state);                  // 0x140073b20
    int CheckLevel(Mob* mob, int level, int who, int above);  // 0x140073b90
    int IsAtHeight(Mob* mob, int height);                  // 0x140073c90
    int IsInRange(unsigned int range, int who, int value); // 0x140073d40
    int CheckTargetFacing(Mob* mob, int facing);           // 0x140073dc0
    int CanJudge(int who);                                 // 0x140074500
    int GetLastBacId(int who) const { return who == 3 ? -1 : m_watched[who].m_bac_id; }
    int GetLastReceiver(int who) const { return who == 3 ? -1 : m_watched[who].m_receiver; }

    static void ReleaseEntries(std::vector<Entry>& entries);  // 0x14006eb90
    void StopBehavior();                 // 0x140070dc0
    Mob* GetWatched(int index);          // 0x140074390
    int IsActive();                      // 0x140074530
    void Reset();                        // 0x140075160
    void Func075720(Fix16 seconds);      // 0x140075720
    void Func070810(Fix16 seconds);      // 0x140070810
    void Func0760C0(Fix16 seconds);      // 0x1400760c0
    int UpdateGoal(Fix16 seconds);
    int UpdateCounter(Fix16 seconds);    // 0x1400702a0

    Mob* m_mob;                          // +0x008
    void* m_file;                        // +0x010
    AiBehaviorControl* m_behaviors;       // +0x018
    BattleAIMemory m_memory;             // +0x020
    int m_unk260;                        // +0x260
    int m_unk264;                        // +0x264
    int m_unk268;                        // +0x268
    float m_unk26c;                      // +0x26c
    float m_unk270;                      // +0x270
    float m_unk274;                      // +0x274
    void* m_unk278;                      // +0x278
    void* m_unk280;                      // +0x280
    float m_unk288;                      // +0x288
    int m_unk28c;                        // +0x28c
    unsigned char m_unk290;              // +0x290
    unsigned char m_unk291;              // +0x291
    int m_unk294;                        // +0x294
    int m_unk298;                        // +0x298
    BattleAIObj2A0* m_obj2a0;            // +0x2a0
    BattleAIObj2A8* m_obj2a8;            // +0x2a8
    BattleAIObj2B0* m_obj2b0;            // +0x2b0
    void* m_obj2b8;                      // +0x2b8
    int m_has_goal;                      // +0x2c0, 1 until the fighter can start, then 2
    int m_goal_kind;                     // +0x2c4
    int m_unk2c8;                        // +0x2c8
    int m_unk2cc;                        // +0x2cc
    int m_unk2d0;                        // +0x2d0
    int m_unk2d4;                        // +0x2d4
    int m_unk2d8;                        // +0x2d8
    int m_unk2dc[2];                     // +0x2dc, not initialized
    Watched m_watched[3];                // +0x2e4
    int m_unk320;                        // +0x320
    int m_unk324;                        // +0x324
    int m_unk328;                        // +0x328
    std::vector<Entry> m_entries330;     // +0x330
    std::vector<Entry> m_entries348;     // +0x348
    float m_struggle360;                 // +0x360, frames until the buttons change (GUESS: name)
    int m_unk364;                        // +0x364
    int m_counting;                      // +0x368
    int m_unk36c;                        // +0x36c
    float m_counter;                     // +0x370
    int m_unk374;                        // +0x374, 1 while vf03 runs and after it took a new order
};
static_assert(sizeof(BattleAI) == 0x380, "element size");

inline BattleAI::~BattleAI() {
    if (m_behaviors) {
        delete m_behaviors;
        m_behaviors = nullptr;
    }
    if (m_obj2a0) {
        delete m_obj2a0;
        m_obj2a0 = nullptr;
    }
    if (m_obj2a8) {
        delete m_obj2a8;
        m_obj2a8 = nullptr;
    }
    if (m_obj2b0) {
        delete m_obj2b0;
        m_obj2b0 = nullptr;
    }
    if (m_obj2b8) {
        operator delete(m_obj2b8);
        m_obj2b8 = nullptr;
    }
    ReleaseEntries(m_entries330);
    ReleaseEntries(m_entries348);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
