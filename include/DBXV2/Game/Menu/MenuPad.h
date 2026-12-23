#pragma once

namespace XG {
namespace Game {
namespace Menu {

// Whether the player gives a command of the menus with the pad or the
// keyboard. GUESS: all names; no RTTI.
int IsCancelPressed();                // 0x1406195a0
int IsDecidePressed();                // 0x1406195d0
int IsDownPressed();                  // 0x140619690
int IsDownRepeated();                 // 0x1406196d0
int IsCancelButtonPressed();          // 0x140619750, or escape
int IsDecideButtonPressed();          // 0x140619780, or return
int IsPreviousPressed();              // 0x1406197d0
int IsCancelOrSpacePressed();         // 0x140619800, or backspace
int IsLeftPressed();                  // 0x140619840
int IsLeftRepeated();                 // 0x140619880
int IsNextPressed();                  // 0x140619960
int IsRightPressed();                 // 0x140619990
int IsRightRepeated();                // 0x1406199d0
int IsButton800000Pressed(int key);   // 0x140619a00, or the key of the caller
int IsUpPressed();                    // 0x140619a50
int IsUpRepeated();                   // 0x140619a90
int IsButton40000Pressed();           // 0x140619ac0
int IsButton80000Pressed();           // 0x140619af0

}  // namespace Menu
}  // namespace Game
}  // namespace XG
