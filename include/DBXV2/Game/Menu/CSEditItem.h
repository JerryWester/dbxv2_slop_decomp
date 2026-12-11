#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <cstdint>

namespace XG { namespace Game { namespace Menu {
struct LoginBonusTextState;
class ItemList;
class CSDetailWindow;
class ButtonGuide;
// Item-edit screen: an item list, a detail window and a button guide over
// four equipped item slots. Full allocation/alignment remains unknown.
class CSEditItem : public OggyBaseSe {
public:
    CSEditItem();
    ~CSEditItem() override;
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* context) override;
    void vf17(const OggyEventPrefix* event) override;
private:
    struct Pair { int first; int second; };
    int m_mode1f0;           // 0 setup, 1 labels, 2 open list, 3 refresh, 6 closing
    int m_selected1f4;       // selected slot
    Pair m_pairs1f8[4];      // slot contents captured on open
    LoginBonusTextState* m_text218;
    ItemList* m_list220;
    CSDetailWindow* m_detail228;
    ButtonGuide* m_guide230;
    std::uintptr_t m_member238;  // UI member "UpdateIcons"
};
}}}  // namespace XG::Game::Menu
