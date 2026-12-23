#pragma once
#include <stdexcept>  // std::string without <string>, see docs/matching_idioms.md

namespace XG { namespace Game { namespace Common {

// RTTI (vtable 0x140fca620): the service through which the game asks the
// player for a text. GUESS: all method names.
class KeyboardUI {
public:
    // title and text may be null; text is what the player starts with.
    virtual void Open(const wchar_t* title, const wchar_t* text, unsigned int max_length) = 0;
    virtual void Open(const wchar_t* title, const char* text, unsigned int max_length) = 0;
    virtual int IsClosed() = 0;
    virtual int HasNoText() = 0;
    virtual int GetResult() = 0;
    virtual std::string GetText() = 0;
    virtual std::wstring GetWideText() = 0;
    virtual void Close() = 0;
    virtual void Clear() = 0;
    virtual void Update() = 0;
    virtual ~KeyboardUI() {}

    static void Create();              // 0x1402ec960, replaces the one there is
    static void Destroy();             // 0x1402eca90
    static KeyboardUI* GetInstance();  // 0x1402ecac0, creates it when needed

private:
    static KeyboardUI* s_instance;  // 0x141584f70
};

}}}  // namespace XG::Game::Common
