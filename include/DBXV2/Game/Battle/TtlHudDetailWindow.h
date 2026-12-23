#pragma once
#include <vector>  // also std::wstring, without <string>: docs/matching_idioms.md
#include "Game/Battle/HudText.h"
#include "Game/Sprite/Sprite.h"

namespace XG {
namespace Eva {
class EmDrawContext;
}
namespace Game {
namespace Battle {

// The window with the name and the description of what takes effect in a figure
// battle (vtable 0x14111cfb8). GUESS: all names but that of the class.
class TtlHudDetailWindow {
public:
    TtlHudDetailWindow();           // 0x1408771b0
    virtual ~TtlHudDetailWindow();  // 0x1408772d0

    void Close();                                 // 0x1408773d0, at once
    void DrawTexts(Eva::EmDrawContext* context);  // 0x1408774b0
    void Draw();                                  // 0x140877530
    // Show an entry of one of two lists of the menu texts.
    void ShowEntry1(int id, int detail, int icon);  // 0x140877700
    void ShowEntry0(int id, int detail, int icon);  // 0x1408777a0
    void RequestClose();                            // 0x140877840
    void Reset();                                   // 0x140877860
    void Setup(void* provider, void* auxiliary);    // 0x1408778b0
    void Update(float seconds);                     // 0x1408779a0

    int IsBusy() const { return m_state14; }

private:
    enum { PART_WINDOW, PART_NAME, PART_LINE, LINE_COUNT = 4, PART_COUNT = PART_LINE + LINE_COUNT };
    enum State { STATE_CLOSED, STATE_OPEN, STATE_SHOWN, STATE_CLOSE };

    void Release();                                               // 0x140877650
    void Open(const wchar_t* name, const wchar_t* detail);        // 0x140877ac0
    void UpdateTexts();                                           // 0x140877cc0
    void Split(std::vector<std::wstring>* lines, const std::wstring& text,
               const std::wstring& separator);                    // 0x140878010
    void UpdateState();                                           // 0x1408782f0

    int m_setup08;
    int m_is_open0c;
    int m_has_texts10;
    int m_state14;
    Sprite::Sprite* m_sprites18[PART_COUNT];
    int m_nodes48[PART_COUNT];
    float m_icon60;
    std::wstring m_name68;
    std::wstring m_detail88;
    HudText m_name_texta8;
    HudText m_line_texts118[LINE_COUNT];
    int m_close_request2d8;
};
static_assert(sizeof(TtlHudDetailWindow) == 0x2e0, "member size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
