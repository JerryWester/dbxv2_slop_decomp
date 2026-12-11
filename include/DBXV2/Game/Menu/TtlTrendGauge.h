#pragma once
#include "Game/Menu/OggyBase.h"
#include <cstddef>

namespace XG { namespace Game { namespace Menu {
// Trend ("epidemic") level gauge of the title menus (ttl/GAUGE_RYUKO.iggy,
// data/msg/ttl_menu_epidemic). RTTI names Menu::OggyBase as the only parent;
// the owner (sub_140578f40) allocates 0x200 bytes. Own slots: 0 (??_G),
// 9 (vf09), 13 (vf13) and 17 (vf17). GUESS: method and member names.
class TtlTrendGauge : public OggyBase {
public:
    TtlTrendGauge();                                   // 0x1408bfa00
    ~TtlTrendGauge() override;                         // inlined in ??_G 0x1408bfaf0
    void vf09(float elapsed) override;                 // 0x1408bfcb0
    void vf13(const OggyEventPrefix* event) override;                              // 0x1408bfb60
    void vf17(const OggyEventPrefix* event) override;  // 0x1408bfba0

    // Writes UI slot 7 = message "TTL_EPI_LV_%02d" for level.
    void SetLevelText(int level);                      // 0x1408bff30

private:
    // SetLevelText's body; vf09 contains the same sequence inline.
    void ShowLevel(int level);

public:

    unsigned char m_unknown1d8[8];
    int m_from_progress1e0;   // +0x1e0: (previous level - 1) * 100 + percent
    int m_to_progress1e4;     // +0x1e4: same for the current trend value
    unsigned char m_level1e8; // +0x1e8: previous level
    int m_event_done1ec;      // +0x1ec: set by movie event 0
    void* m_sound1f0;         // +0x1f0: sound handle (group 0x20)
    unsigned char m_unknown1f8[8];
};
static_assert(offsetof(TtlTrendGauge, m_from_progress1e0) == 0x1e0, "progress");
static_assert(offsetof(TtlTrendGauge, m_level1e8) == 0x1e8, "level");
static_assert(offsetof(TtlTrendGauge, m_sound1f0) == 0x1f0, "sound handle");
static_assert(sizeof(TtlTrendGauge) == 0x200, "observed owning allocation");
}}}  // namespace XG::Game::Menu
