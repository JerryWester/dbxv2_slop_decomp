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
