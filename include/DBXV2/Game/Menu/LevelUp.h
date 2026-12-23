#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <cstddef>
#include <string>

namespace XG { namespace Game { namespace Menu {
// Level-up banner of the result screens (RESULT_LVUP.iggy, data/msg/
// result_text). RTTI names Menu::OggyBaseSe as the only parent; Result and
// OdekakeResult allocate 0x220 bytes. Own slots: 0 (??_G), 3 (vf03) and
// 17 (vf17) and 9 (vf09), which is folded with other classes. GUESS: method
// and member names.
class LevelUp : public OggyBaseSe {
public:
    LevelUp();                                          // 0x14055cb10
    ~LevelUp() override;                                // inlined in ??_G 0x14055cc00
    void vf03() override;                               // 0x14055cc90, clears the text
    void vf09(float elapsed) override;                  // 0x14055ce00, starts the movie once it is loaded
    void vf17(const OggyEventPrefix* event) override;   // 0x14055cc70

    // Formats RES_STR_10_000 with both levels into UI slot 0 and plays the
    // movie (UI slot 1 = 1). Called by Result::vf09 and OdekakeResult.
    void SetLevels(int from, int to);                   // 0x14055ccc0

    std::wstring m_text1f0;  // +0x1f0
    int m_done210;           // +0x210: set by movie events, cleared by SetLevels
    unsigned char m_unknown214[0x0c];
};
static_assert(offsetof(LevelUp, m_text1f0) == 0x1f0, "text");
static_assert(offsetof(LevelUp, m_done210) == 0x210, "done flag");
static_assert(sizeof(LevelUp) == 0x220, "observed level-up allocation");
}}}  // namespace XG::Game::Menu
