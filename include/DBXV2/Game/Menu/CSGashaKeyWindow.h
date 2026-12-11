#pragma once
#include "Game/Menu/OggyBase.h"

namespace XG { namespace Game { namespace Menu {
// Gasha item/key window of the title menu (ttl/GASHA_ITEM.iggy). RTTI
// 0x141298308 names Menu::OggyBase as the only parent; owners allocate 0x1f0
// bytes. Own slots: 0 (??_G), 9 (vf09) and 12 (vf12); slot 13 (0x14062c400)
// is ICF-shared and stays external. GUESS: method and member names.
class CSGashaKeyWindow : public OggyBase {
public:
    explicit CSGashaKeyWindow(int open_on_create);  // 0x1408bbc90
    ~CSGashaKeyWindow() override {}                 // inlined in ??_G 0x1408bbd40
    void vf09(float elapsed) override;              // 0x1408bbda0
    void vf12() override;                           // 0x1408bbd90, requests closing

    // Refreshes UI slot 1 from the save-data query; always returns 1.
    int Refresh();                                  // 0x1408bbe90

private:
    // Refresh's body; vf09 contains the same sequence inline.
    void RefreshValue();
    void Open();

public:
    unsigned char m_unknown1d8[8];
    int m_state1e0;  // +0x1e0: 0 loading, 1 created, 2 open, 3 closing
    int m_open1e4;   // +0x1e4: open as soon as the movie exists
    int m_close1e8;  // +0x1e8: set by vf12
    unsigned char m_unknown1ec[4];
};
static_assert(sizeof(CSGashaKeyWindow) == 0x1f0, "observed owning allocation");
}}}  // namespace XG::Game::Menu
