#pragma once
#include "Game/Menu/OggyBase.h"
#include <string>
#include <cstddef>

namespace XG { namespace Game { namespace Menu {
// Gasha HUD of the title shop menu (ttl/GASHA_HUD.iggy). RTTI names
// Menu::OggyBase as the only parent; the shop owner (sub_1408d07b0 and five
// sibling setup functions) allocates 0x200 bytes. Own slots: 0 (??_G) and
// 9 (vf09). GUESS: method and member names.
class TtlMenuGashaHud : public OggyBase {
public:
    // count: the owner's byte counter (sub_140852260, 0..30).
    explicit TtlMenuGashaHud(unsigned char count);  // 0x1408bba10
    ~TtlMenuGashaHud() override;                    // inlined in ??_G 0x1408bbba0
    void vf09(float elapsed) override;               // 0x1408bbc00

    unsigned char m_unknown1d8[8];
    std::wstring m_text1e0;  // +0x1e0: UI slot 1 text
};
static_assert(offsetof(TtlMenuGashaHud, m_text1e0) == 0x1e0, "text");
static_assert(sizeof(TtlMenuGashaHud) == 0x200, "observed owning allocation");
}}}  // namespace XG::Game::Menu
