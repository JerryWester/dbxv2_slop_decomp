#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <cstdint>

namespace XG { namespace Game { namespace Menu {
struct LoginBonusTextState;
class ItemList;
class CSDetailWindow;
class ButtonGuide;
// Only the lifetime-accessed prefix is recovered. Full allocation/alignment,
// the field at +0x238 and remaining update/event behavior remain unknown.
class CSEditItem : public OggyBaseSe {
public:
    CSEditItem();
    ~CSEditItem() override;
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* context) override;
    void vf17(const OggyEventPrefix* event) override;
private:
    struct Pair { int first; int second; };
    std::uint64_t m_value1f0;
    Pair m_pairs1f8[4];
    LoginBonusTextState* m_text218;
    ItemList* m_list220;
    CSDetailWindow* m_detail228;
    ButtonGuide* m_guide230;
    void* m_unknown238;
};
}}}  // namespace XG::Game::Menu
