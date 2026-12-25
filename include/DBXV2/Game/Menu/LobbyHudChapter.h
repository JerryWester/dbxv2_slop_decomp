#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <string>

namespace XG { namespace Game { namespace Menu {
// Lobby HUD chapter caption (LOBYHUD_CHAPTER.iggy). RTTI names
// Menu::OggyBaseSe as the only parent; sub_1403f0f70 allocates 0x220 bytes,
// constructs it and calls SetChapter. Own virtuals: ??_G and vf09. Slots 11,
// 14, 15 and 17 are ICF-shared bodies (OggyBase::vf11/vf14/vf15 forwards and
// an empty function). GUESS: method and member names.
class LobbyHudChapter : public OggyBaseSe {
public:
    LobbyHudChapter();                    // 0x14057aba0
    ~LobbyHudChapter() override {}        // inlined in ??_G 0x14057ac80
    void vf09(float elapsed) override;    // 0x14057ad60
    void vf11(Eva::EmDrawContext* ctx) override { OggyBase::vf11(ctx); }
    void vf14(const OggyEventPrefix* event) override { OggyBase::vf14(event); }
    void vf15(const OggyEventPrefix* event) override { OggyBase::vf15(event); }
    void vf17(const OggyEventPrefix* event) override {}

    // Kinds 0..4 select chapter frames 1..5; other kinds fall back to 1.
    void SetChapter(int kind, const wchar_t* text);  // 0x14057ad00

    int m_frame1f0;             // +0x1f0, UI slot 0
    std::wstring m_text1f8;     // +0x1f8, UI slot 1
    unsigned char m_unknown218[8];
};
static_assert(sizeof(LobbyHudChapter) == 0x220, "observed owning allocation");
}}}  // namespace XG::Game::Menu
