#pragma once
#include "Eva/EmRandom.h"
#include "Game/Lobby/CSingleton.h"
#include "XG/Monitor.h"

namespace XG { namespace Game { namespace Lobby {

// The random numbers of the lobby, for more than one thread. Class name from the RTTI;
// GUESS: the other names.
class CRandom : public CSingleton<CRandom> {
public:
    CRandom();              // 0x1403c64d0, seeds with the time
    ~CRandom() override {}  // deleting 0x1403c72c0

    // Both give 0 as long as there is no object; they do not make it.
    static int GetInt();          // 0x1403c9410
    static float GetFloat();      // 0x1403c91e0
    static void FillTable();      // 0x1403c9160, 128 numbers

private:
    Monitor m_monitor08;
    Eva::EmRandom m_random30;
};
static_assert(sizeof(CRandom) == 0x40, "allocated size");

}}}  // namespace XG::Game::Lobby
