#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <stdexcept>  // std::string without <string>, see docs/matching_idioms.md

namespace XG { namespace Game { namespace Menu {

// RTTI (vtable 0x1410de2c8): the window in which the player types a text. Only
// the calls of InputTextFieldWindow are declared; the bodies are not read.
// GUESS: method names. Slots 18 and 19 are not declared.
class TextInputPopup : public OggyBaseSe {
public:
    TextInputPopup(int first, int second);  // 0x1406526a0
    ~TextInputPopup() override;
    int IsReady();                          // 0x1405efb40
    void Close();                           // 0x1405efe30
    std::string GetText();                  // 0x140652ab0
    void Start(int type);                   // 0x140652b50
    using Common::OggyBase::ClearJob1;

private:
    unsigned char m_unknown1f8[0xa8];
};
static_assert(sizeof(TextInputPopup) == 0x2a0, "observed allocation");

}}}  // namespace XG::Game::Menu
