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
    unsigned char m_unknown1f0[0x0c];
public:
    // ItemList::vf09 reads these: kind 5 with state 2 keeps the window busy.
    int m_kind1fc;                   // +0x1fc
    int m_state200;                  // +0x200
private:
    unsigned char m_unknown204[0x98];
public:
    int m_unk29c;                    // +0x29c, 1 for the lists of the partner customization
private:
    unsigned char m_unknown2a0[0x20];
};
static_assert(sizeof(CSDetailWindow) == 0x2c0, "observed detail allocation");
}}}  // namespace XG::Game::Menu
