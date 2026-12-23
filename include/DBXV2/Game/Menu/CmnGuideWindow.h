#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <cstdint>
#include <stdexcept>  // std::wstring without <string>, see docs/matching_idioms.md

namespace XG { namespace Game { namespace Menu {
// Help text window (GUIDEWINDOW.iggy) shared by the menus. RTTI names
// Menu::OggyBaseSe as the only parent; owners allocate 0x250 bytes. Requests
// made before the movie is loaded are kept and sent by vf09.
// GUESS: method and member names; the movie functions' names are original.
class CmnGuideWindow : public OggyBaseSe {
public:
    CmnGuideWindow(int system_type, const std::wstring& text);  // 0x14065f300
    ~CmnGuideWindow() override;                        // 0x14065f490
    void vf09(float elapsed) override;                 // 0x14065f8a0
    void vf13(const OggyEventPrefix* event) override;  // 0x14065f530

    void End();                                        // 0x14065f550
    void Exit();                                       // 0x14065f5e0
    void Start();                                      // 0x14065f670
    void SetText(const std::wstring& text);            // 0x14065f710

private:
    void SendText();                                   // 0x14065faf0
    void InvokeSetTextGuide();

    int m_system_type;                // +0x1f0
    int m_start_pending;              // +0x1f4
    int m_text_pending;               // +0x1f8
    std::wstring m_text;              // +0x200
    // Handles of the movie functions, looked up once the movie exists.
    std::uintptr_t m_fn_system_type;     // +0x220
    std::uintptr_t m_fn_set_text_guide;  // +0x228
    std::uintptr_t m_fn_start;           // +0x230
    std::uintptr_t m_fn_end;             // +0x238
    std::uintptr_t m_fn_exit;            // +0x240
    unsigned char m_unknown248[8];
};
static_assert(sizeof(CmnGuideWindow) == 0x250, "observed guide allocation");
}}}  // namespace XG::Game::Menu
