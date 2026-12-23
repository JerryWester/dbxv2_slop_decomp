#pragma once
#include "Game/Menu/FesReceptionState.h"
#include "Game/Menu/OggyBaseSe.h"
// No <string> here, for the reason given in Game/Menu/OggyBase.h.

namespace XG {
namespace Game {
namespace Menu {
// The common message box (movie CMNWIN): a text with no, one or two buttons.
// The owner calls Open, then vf09 and vf11 every frame. IsSuspended() tells
// that the box is closed and GetMenuFlag2() that it was confirmed.
// Class and bases from RTTI; owners allocate 0x3a0 bytes. GUESS: other names.
class CmnDialog : public OggyBaseSe {
public:
    CmnDialog();                   // 0x1404e9010
    ~CmnDialog() override;         // 0x1404e92c0
    void vf09(float elapsed) override;  // 0x1404e97e0

    void CallQuitMenu();              // 0x1404e9480, closes the movie at once
    void Close();                     // 0x1404e94c0, asks the movie to close
    float GetTime() const;            // 0x1404e94d0, seconds since the movie started
    std::wstring GetImageName() const;         // 0x1404e94e0
    void SetImageName(const wchar_t* name);    // 0x1404e95a0, shown in modes 4 and 5
    void UseNoPad();                  // 0x1404e95e0
    void SetPad(int pad);             // 0x1404e9600, 8 is the same as UseNoPad

    // Mode 0 has no button, 1, 6 and 7 have one, 2 and 4 have two. Without a
    // text of their own the buttons get the common ones.
    void Open(int mode, const wchar_t* text, int value4, const wchar_t* first_button, const wchar_t* second_button,
              int value5, int value370, int value374);  // 0x1404e9640

    using Common::OggyBase::ClearJob1;  // SysMsg takes back the draw job
    // SysMsg clears this word; its meaning is unknown.
    int& Unk178() { return m_unk178; }

private:
    const wchar_t* GetText(const wchar_t* key);  // 0x1404e9b30

    int m_mode1f0;                        // +0x1f0
    std::wstring m_text1f8;               // +0x1f8
    std::wstring m_first_button218;       // +0x218
    std::wstring m_second_button238;      // +0x238
    std::wstring m_image_name258;         // +0x258
    float m_time278;                      // +0x278
    Battle::CharacterFileTable m_messages280;  // +0x280, data/msg/dialog_*.msg
    FesReceptionState m_images2a0;        // +0x2a0
    std::wstring m_image_path340;         // +0x340
    int m_image_state360;                 // +0x360, 0 new, 1 requested, 2 shown
    std::uintptr_t m_update_text368;      // +0x368, the movie's function UpdateText
    int m_unk370;                         // +0x370, passed on with the text, -1 for none
    int m_unk374;                         // +0x374
    std::wstring m_shown_text378;         // +0x378, with the button marks replaced
};
static_assert(sizeof(CmnDialog) == 0x3a0, "observed dialog allocation");
}  // namespace Menu
}  // namespace Game
}  // namespace XG
