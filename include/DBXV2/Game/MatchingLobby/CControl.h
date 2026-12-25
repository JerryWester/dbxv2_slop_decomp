#pragma once
#include <string>

#include "Game/Lobby/CSingleton.h"

namespace XG {
namespace Game {
namespace MatchingLobby {

// XG::Game::MatchingLobby::CControl, the flow of the matching lobby. Only what the adaptors use is
// declared here.
class CControl : public Lobby::CSingleton<CControl> {
public:
    CControl();  // 0x1404481f0

    // The same questions as Lobby::CControl answers. GUESS: the names and types of all methods.
    int sub_140449010();              // 0x140449010
    int sub_140449350();              // 0x140449350
    int sub_14001f590();              // 0x14001f590 (folded) 0
    void sub_14044ae70(int arg);      // 0x14044ae70
    int sub_140451d20(int arg);       // 0x140451d20
    void sub_140451dc0(const std::string& name);  // 0x140451dc0
    int sub_1403e2d90(int arg);       // 0x1403e2d90 (folded with Lobby::CControl)
    void sub_140452060(int arg);      // 0x140452060

private:
    unsigned char m_pad008[0x470];
};
static_assert(sizeof(CControl) == 0x478, "allocation size");

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
