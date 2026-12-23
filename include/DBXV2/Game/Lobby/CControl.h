#pragma once
#include "Game/Lobby/CSingleton.h"

namespace XG {
namespace Game {
namespace Lobby {

// XG::Game::Lobby::CControl, the flow of the lobby. Only what the adaptors use is declared here.
class CControl : public CSingleton<CControl> {
public:
    CControl();  // 0x1403d1a40

    // GUESS: the names and types of all methods.
    int sub_1403d55a0();              // 0x1403d55a0
    int sub_1403d5750();              // 0x1403d5750
    void sub_1403d75d0(int arg);      // 0x1403d75d0 uses CLobbySound
    int sub_1403e27d0(int arg);       // 0x1403e27d0 asks CMap whether it is ready
    int sub_1403e2ba0(const void* arg);  // 0x1403e2ba0 looks for an object of CLobbyBgObjManager
    int sub_1403e2d90(int arg);       // 0x1403e2d90 looks for an object of CLobbyBgObjManager
    void sub_1403e3990(int arg);      // 0x1403e3990 sets a value of CMap

    unsigned char m_pad008[0x40];
    int m_unk48;                      // +0x048
    unsigned char m_pad04c[0x610];
    int m_unk65c;                     // +0x65c
    int m_unk660;                     // +0x660
    unsigned char m_pad664[0xac];
};
static_assert(sizeof(CControl) == 0x710, "allocation size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
