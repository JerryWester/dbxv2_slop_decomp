#pragma once

namespace XG {
namespace Game {
namespace Battle {
class CharacterFileTable;
}
namespace Quest {

class ArchiveFlowScript;

// Loads the flow script of the scenario archive
// (data/quest/XEVENT/MenuArchiveFlow.afs) and answers for the menus
// (OnlineScenario, OsqArchiveMenu) and the result of a battle what a scenario
// has for a character. GUESS: all names.
class ArchiveFlow {
public:
    ArchiveFlow();   // 0x1408048b0
    ~ArchiveFlow();  // 0x140804950

    void Finish();     // 0x140804970 hands the loaded file to the script
    void Release();    // 0x1408049c0
    // The two parts of the value of a scenario for a character, -1 for none.
    // The value is 4 * row + column.
    int GetColumn(int chara, int id);  // 0x140804a40, 0 to 3
    int GetRow(int chara, int id);     // 0x140804b40, 0 to 2
    void Reset();      // 0x140804bc0
    int IsLoaded();    // 0x140804c50
    void Request();    // 0x140804cf0

private:
    // 0x140804ad0. chara: one of the partners, or -1 or 0x3f for the value of all others.
    int GetValue(int chara, int id);

    ArchiveFlowScript* m_script00;
    Battle::CharacterFileTable* m_files08;
    int m_isReady10;  // Finish has run
};
static_assert(sizeof(ArchiveFlow) == 0x18, "size of ArchiveFlow");

}  // namespace Quest
}  // namespace Game
}  // namespace XG
