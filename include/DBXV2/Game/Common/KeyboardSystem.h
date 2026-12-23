#pragma once
#include "XG/Singleton.h"

namespace XG {
namespace Game {
namespace Common {
namespace Keyboard {

// The keys that always confirm and cancel in the menus (vtable 0x140fca8a8).
// Class name from the RTTI, all other names are guesses.
class CSystem : public Singleton<CSystem> {
public:
    CSystem();               // 0x1402ed8a0
    virtual ~CSystem() {}    // deleting: 0x1402ed8d0, folded with that of Singleton

    int GetDecideKey() const;  // 0x140043140, folded
    int GetCancelKey() const;  // 0x1400431a0, folded
    int GetUnk10() const { return m_unk10; }
    void SetUnk10(int value) { m_unk10 = value; }

private:
    int m_decide_key;  // +0x08 scan code
    int m_cancel_key;  // +0x0c
    int m_unk10;       // +0x10 0: the movies get only the Escape key; the options change it
};
static_assert(sizeof(CSystem) == 0x18, "last member at +0x10");

// The state of the keyboard. Keys are scan codes, with 0x80 added to the
// extended ones. The functions for a direction ask for the arrow key and for
// the key the player has chosen. GUESS: names.
void SelectWhenUsed();                  // 0x1402ed910, makes the keyboard the current pad on any input
int GetPressedKey();                    // 0x1402ed960, WM_MOUSEWHEEL for the wheel, -1 for none
int IsHeld(int key);                    // 0x1402ed9c0
int IsPressed(int key);                 // 0x1402ed9e0
int IsPressed(int player, int key);     // 0x1402ed9f0
int GetPadOfPressed(int key);           // 0x1402eda00, the number of the keyboard among the pads or -1
int IsRepeated(int key);                // 0x1402eda20
int IsCancelPressed(int player);        // 0x1402eda30
int IsDecidePressed(int player);        // 0x1402eda50
int IsDownPressed(int player);          // 0x1402eda70
int IsDownPressed();                    // 0x1402edaf0
int IsDownRepeated();                   // 0x1402edb00
int GetSystemUnk10();                   // 0x1402edb50
int IsLeftPressed(int player);          // 0x1402edb60
int IsLeftRepeated();                   // 0x1402edbe0
int IsRightPressed(int player);         // 0x1402edc30
int IsRightRepeated();                  // 0x1402edcb0
int IsUpPressed(int player);            // 0x1402edd00
int IsUpPressed();                      // 0x1402edd80
int IsUpRepeated();                     // 0x1402edd90

}  // namespace Keyboard
}  // namespace Common
}  // namespace Game
}  // namespace XG
