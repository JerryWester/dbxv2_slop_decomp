#pragma once
#include "Game/Menu/OggyBase.h"

namespace XG { namespace Game { namespace Menu {
// External allocation/lifetime view. RTTI identifies Menu::OggyBase directly;
// complete layout/API and original alignment are not recovered here.
class ButtonGuide : public OggyBase {
public:
    ButtonGuide();
    ~ButtonGuide() override;
private:
    unsigned char m_unknown1d8[0x38];
};
static_assert(sizeof(ButtonGuide) == 0x210, "observed guide allocation");
}}}  // namespace XG::Game::Menu
