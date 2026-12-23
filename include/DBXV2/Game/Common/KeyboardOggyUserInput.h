#pragma once
#include "XG/OggyUserInput.h"

namespace XG {
namespace Game {
namespace Common {
namespace Keyboard {

// Hands the keys to the movies (vtable 0x140fca858). Class name from the
// RTTI, all other names are guesses.
class COggyUserInput : public OggyUserInput {
public:
    COggyUserInput(int index) : m_index(index) {}
    virtual void OnTick(OggyPlayer* player, int* force_tick);  // [0] 0x1402ed6a0

private:
    // Whether a key of the table is pressed. A key the player has chosen for
    // an action counts, too, unless it is in the table itself or the movie
    // asks for text.
    bool IsPressed(int index, bool is_text_input);  // 0x1402ed5e0

    int m_index;  // +0x08 only set
};
static_assert(sizeof(COggyUserInput) == 0x10, "observed allocation");

void CreateOggyUserInputs();        // 0x1402ed4b0
void DeleteOggyUserInputs();        // 0x1402ed580
COggyUserInput* GetOggyUserInput();  // 0x1402ed5d0, the first one

}  // namespace Keyboard
}  // namespace Common
}  // namespace Game
}  // namespace XG
