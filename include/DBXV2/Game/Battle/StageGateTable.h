#pragma once
#include <cstddef>

namespace XG {
class MapObject;
namespace Game {
namespace Battle {

// A gate of a stage: the map object that shows it and the stage behind it.
// GUESS: names.
struct StageGate {
    void Clear() {
        m_name00 = nullptr;
        m_target08 = -1;
        m_unknown0c = 0;
        m_unknown10 = 1;
        m_unknown14 = -1;
        m_team18 = 0;
    }

    const char* m_name00;  // of the map object, "GATE_to_..."
    int m_target08;        // the stage it leads to, -1 for none
    int m_unknown0c;
    int m_unknown10;
    int m_unknown14;
    int m_team18;  // 1 or 2: only for this side, 0 for both
};
static_assert(sizeof(StageGate) == 0x20, "StageGate size");

// The gates of all stages (at +0x6f38 of the MainSystem of a battle) and the
// state of each. A quest starts with the constant table of its mode, where every
// gate has no state; the quest style then sets the gates between the stages it
// uses. GUESS: names; the symbols of the community patches call it StageGt.
class StageGateTable {
public:
    enum { kStageCount = 0x49, kGateCount = 9 };
    enum State {
        kUnused = 0,  // not a gate of this quest
        kClosed = 1,
        kOpen = 2,
    };

    void Clear();                                              // 0x14014abb0
    void SetDefault();                                         // 0x14014ad10
    static const StageGate* GetDefaultGates(int stage);        // 0x14014ae20
    int GetDefaultIndex(int stage, const char* name);          // 0x14014ae80, -1 if there is none
    const StageGate* GetDefaultGate(int stage, unsigned int index);  // 0x14014af40
    StageGate* FindGate(int stage, int target);                // 0x14014af70
    StageGate* FindGateByName(int stage, const char* name);    // 0x14014afc0
    StageGate* FindGateOfObject(int stage, const MapObject* object);  // 0x14014b030
    StageGate* GetGate(int stage, unsigned int index);         // 0x14014b050
    int GetState(int stage, int target);                       // 0x14014b080
    int GetStateByName(int stage, const char* name);           // 0x14014b0d0
    int GetTarget(int stage, int index);                       // 0x14014b150
    void ClearStates();                                        // 0x14014b180
    void SetGate(int stage, int index, const char* name, int target, int open);  // 0x14014b1b0
    int SetState(int stage, int target, int state);            // 0x14014b230
    int SetStateByName(int stage, const char* name, int state);  // 0x14014b290
    int SetUnknown10(int stage, int target, int value);        // 0x14014b330

private:
    StageGate m_gates0000[kStageCount][kGateCount];
    int m_states5220[kStageCount][kGateCount];
};
static_assert(sizeof(StageGateTable) == 0x5c68, "StageGateTable size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
