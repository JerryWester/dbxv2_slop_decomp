#pragma once
#include <stdexcept>  // std::string without <string>, see docs/matching_idioms.md

namespace XG { namespace Game { namespace Common { namespace Textfield {

// RTTI: a line of text that the player enters (vtable 0x140fcb870). RTTI names
// two kinds: InputTextFieldWindow opens a window of the game, InputTextfieldPad
// uses the gamepad text entry of the platform (not read).
// GUESS: method names; the empty slots show no arguments.
class InputTextField {
public:
    virtual ~InputTextField() {}
    virtual void Open(int type) {}
    virtual int IsLoaded() = 0;
    virtual int vf03() { return 0; }
    virtual void Start() {}
    virtual void vf05() {}
    // One of Result; the window kind passes the time on to its window.
    virtual int Update(float elapsed) = 0;
    virtual void vf07() {}
    virtual void vf08() {}
    virtual std::string GetText() = 0;

    // GUESS: names.
    enum Result { kEditing, kEntered, kCancelled };
};

}}}}  // namespace XG::Game::Common::Textfield
