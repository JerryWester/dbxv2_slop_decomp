#pragma once
#include "Game/Common/Textfield/InputTextField.h"

namespace XG { namespace Game {
namespace Menu { class TextInputPopup; }
namespace Common { namespace Textfield {

// Text entry in a window of the game (vtable 0x140fcb9e8). GUESS: member names.
class InputTextFieldWindow : public InputTextField {
public:
    InputTextFieldWindow();             // 0x1402f5740
    ~InputTextFieldWindow() override;   // ??_G 0x1402f5790
    void Open(int type) override;       // 0x1402f58e0
    int IsLoaded() override;            // 0x1402f58b0
    void Start() override;              // 0x1402f5940
    int Update(float elapsed) override; // 0x1402f5990
    std::string GetText() override;     // 0x1402f5810

private:
    int m_result08;                  // Result of the last update
    std::string m_text10;
    int m_type30;                    // handed to the window when it starts
    Menu::TextInputPopup* m_popup38;
};
static_assert(sizeof(InputTextFieldWindow) == 0x40, "end of the last member");

}}}}  // namespace XG::Game::Common::Textfield
