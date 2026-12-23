#pragma once
#include "Game/Common/KeyboardUI.h"
#include "ao/CProcBase.h"

namespace XG { namespace Game { namespace Common {
namespace Textfield { class InputTextField; }

// RTTI: KeyboardUI at 0 (vtable 0x140fca698), CProc<CKeyboardUI> at 8
// (vtable 0x140fca6f8). GUESS: member names.
class CKeyboardUI : public KeyboardUI, public ao::CProc<CKeyboardUI> {
public:
    CKeyboardUI() : m_field98(nullptr) {
        m_title68 = nullptr;
        m_text70 = nullptr;
        m_max_length78 = 0;
        m_unknown7c = 0;
        m_input80 = nullptr;
        m_wide_input88 = nullptr;
        m_result90 = 0;
        m_is_open94 = 0;
    }
    ~CKeyboardUI() override { Clear(); }   // ??_G 0x1402ec760
    void Open(const wchar_t* title, const wchar_t* text, unsigned int max_length) override;  // 0x1402ed270
    void Open(const wchar_t* title, const char* text, unsigned int max_length) override;     // 0x1402ed1a0
    int IsClosed() override;               // 0x1402ecdd0
    int HasNoText() override;              // 0x1402ecdb0
    int GetResult() override;              // folded: 0x1402ecdc0
    std::string GetText() override;        // 0x1402ecbe0
    std::wstring GetWideText() override;   // 0x1402ecc30
    void Close() override;                 // 0x1402ec8b0
    void Clear() override;                 // 0x1402ec8c0
    void Update() override;                // folded: 0x140045a50

private:
    // The procedure that asks for the text. Not read: it uses the platform.
    void sub_1402ecfc0(int arg);

    wchar_t* m_title68;
    wchar_t* m_text70;           // what the player starts with
    unsigned int m_max_length78;
    int m_unknown7c;
    char* m_input80;             // what the player typed, 1 byte per character of the limit
    wchar_t* m_wide_input88;
    int m_result90;
    int m_is_open94;
    Textfield::InputTextField* m_field98;
};
static_assert(sizeof(CKeyboardUI) == 0xa0, "observed allocation");

}}}  // namespace XG::Game::Common
