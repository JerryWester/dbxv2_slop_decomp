#pragma once
#include <string.h>

#include <string>

#include "Game/Quest/QuestStyleInterface.h"

namespace XG {
class MapObject;
namespace Game {
namespace Battle {
class Mob;
}  // namespace Battle
namespace Quest {
namespace Cast {
class EventCast;
}  // namespace Cast

namespace Style {

// The style of the battles that are fought on several stages at once (vtable
// 0x141114240; "risan" is Japanese for scattered). The boss stays on the
// centre stage. Every other stage has a guard, a cast that the quest marks
// with bit 4 of its flags, and the guard has a worm hole on the centre stage:
// a map object "hRISAN_Worm_Hole_<number>" that is there while the guard fights
// and breaks when the guard is beaten. The boss is the stronger the fewer
// fighters are on its stage. GUESS: all names but the class.
class StyleRisanBattle : public QuestStyleInterface {
public:
    enum Layout {
        kLayoutStar = 0,   // style 4: a gate from the centre to each stage and one back
        kLayoutChain = 1,  // style 5: each stage has gates to the next one and to the one before
    };
    // What vf17 does, with one group or (group below 0) all.
    enum Command {
        kEnableGate = 1,
        kDisableGate = 2,
        kShowHole = 3,
        kHideHole = 4,
        kPlayHoleHit = 5,  // one group only
    };
    enum {
        kStageCount = 0x49,  // of the game
        kListCount = 16,     // stages of a quest, the centre first
        kGateCount = 9,
        kGroupCount = 9,
        kGroupLimit = 8,  // how many are used
    };

    // A gate that the style puts into the StageGateTable, which keeps the name.
    struct Gate {
        Gate() { Clear(); }
        void Clear() {
            memset(m_name00, 0, sizeof(m_name00));
            m_stage20 = -1;
            m_target24 = -1;
        }

        char m_name00[32];
        int m_stage20;
        int m_target24;
    };
    // A stage besides the centre, with its guard and its worm hole.
    struct Group {
        Group() { Clear(); }
        void Clear() {
            m_guard00 = nullptr;
            m_index08 = -1;
            m_isNextToCentre0c = 0;
            m_from10 = -1;
            m_out18 = nullptr;
            m_stage20 = -1;
            m_in28 = nullptr;
            m_unknown30 = 0;
            m_effect34 = -1;
        }

        Cast::EventCast* m_guard00;
        int m_index08;  // the number of the worm hole
        int m_isNextToCentre0c;
        int m_from10;  // the stage that leads to this one
        Gate* m_out18;
        int m_stage20;
        Gate* m_in28;
        int m_unknown30;
        int m_effect34;  // the running effect of the worm hole, -1 for none
    };
    struct Unknown18c8 {
        Unknown18c8() : m_value00(-1), m_value04(-1), m_value08(-1) {}
        int m_value00;
        int m_value04;
        int m_value08;
    };

    explicit StyleRisanBattle(int layout);  // 0x14081c7b0
    ~StyleRisanBattle() override {}

    int vf01() override { return 1; }  // ICF 0x14001fa10
    void vf02() override;              // sets the gates and groups up from the stages of the quest
    // Called for every cast that is set up; the first argument is the setup.
    void vf03(StyleCast* setup, StyleCast* cast) override;  // finds the boss
    void vf05() override;                                   // finds the guards
    void vf06() override;                                   // the stage was changed
    void Update(float dt) override;
    void vf12(StyleCast* cast) override;  // a cast is beaten: its worm hole breaks
    int vf15() override;                  // 0 while a fighter is left, else 2
    void vf16() override;                 // forgets the stages
    void vf17(int command, int group) override;
    int GetType() override;

    Cast::EventCast* FindGuardOfHole(int object);  // 0x14081d950
    Cast::EventCast* FindGuard(int stage);         // 0x14081da10
    Group* FindGroup(int stage);                   // 0x14081da60
    int IsRunning() const;                         // 0x14081e530, bit 1
    int IsActive() const;                          // 0x14081e540, bit 0
    void UpdateHoles();                            // 0x14081efb0
    void SetRates(Cast::EventCast* cast, const float* rates);  // 0x14081f100
    const char* GetPortName(int number);           // 0x14081f240
    MapObject* FindHole(int index);                // 0x14081f3b0
    int IsFighting(int cast);                      // 0x14081f930, on the centre stage
    Gate* SetGate(int list, int index, const char* name, int stage, int target, int open);  // 0x14081f9e0
    void DisableGate(int stage);                   // 0x14081fab0
    void DisableGates();                           // 0x14081faf0
    void EnableGate(int stage);                    // 0x14081fb80
    void HideHole(int stage);                      // 0x14081fbc0
    void HideHoles();                              // 0x14081fc70
    void ShowHole(int stage);                      // 0x14081fcd0
    void ResetHoleBodies();                        // 0x14081fda0
    void BringBeatenBack(float dt);                // 0x1408201b0
    void sub_140820a40(float dt);                  // not read
    void WaitForDemo(float dt);                    // 0x140820720, a step
    void UpdateStrength();                         // 0x1408207f0
    void PlayHoleEffect(Group* group, int kind, int effect);  // 0x140820fa0
    void StopHoleEffect(Group* group);             // 0x140821080

private:
    __forceinline void ClearGroups() {
        for (int i = 0; i < kListCount; i++) {
            for (int j = 0; j < kGateCount; j++) {
                m_gates24[i][j].Clear();
                m_groups16a8[j].Clear();
            }
        }
    }
    Group* GetGroup(int index) { return index >= 0 && index < m_count1c ? &m_groups16a8[index] : nullptr; }
    inline Group* FindGroupInline(int stage);
    inline Group* FindGroupOf(Cast::EventCast* guard);
    __forceinline Gate* SetGateInline(int list, int index, const char* name, int stage, int target, int open);
    __forceinline void SwitchGate(int stage, int on);
    __forceinline void StopHoleEffectInline(Group* group);

    int m_layout10;
    int m_boss14;    // the index of its cast
    int m_centre18;  // the stage of the boss
    int m_count1c;
    int m_strength20;  // the row of the rates that the boss has
    Gate m_gates24[kListCount][kGateCount];
    Group m_groups16a8[kGroupCount];
    void (StyleRisanBattle::*m_step18a0)(float dt);
    std::string m_portName18a8;
    Unknown18c8 m_unknown18c8;
};
static_assert(sizeof(StyleRisanBattle::Gate) == 0x28, "Gate size");
static_assert(sizeof(StyleRisanBattle::Group) == 0x38, "Group size");
static_assert(sizeof(StyleRisanBattle) == 0x18d8, "StyleRisanBattle size");

}  // namespace Style
}  // namespace Quest
}  // namespace Game
}  // namespace XG
