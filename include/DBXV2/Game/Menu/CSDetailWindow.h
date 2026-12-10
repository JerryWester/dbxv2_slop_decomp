#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {
struct LoginBonusTextState;
// External allocation/lifetime view; RTTI and constructor establish BaseSe.
// Complete layout/API and original alignment remain unknown.
class CSDetailWindow : public OggyBaseSe {
public:
    CSDetailWindow(LoginBonusTextState* text, int mode);
    ~CSDetailWindow() override;
private:
    unsigned char m_unknown1f0[0xd0];
};
static_assert(sizeof(CSDetailWindow) == 0x2c0, "observed detail allocation");
}}}  // namespace XG::Game::Menu
