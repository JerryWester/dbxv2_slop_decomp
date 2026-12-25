#pragma once
#include "Eva/EmCamera.h"
#include "Game/Lobby/CSingleton.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Lobby {

// XG::Game::Lobby::CameraManager, vtable 0x141083000. Only what the character
// states use is declared here. GUESS: method name.
class CameraManager : public CSingleton<CameraManager> {
public:
    CameraManager();             // 0x1403b92f0
    virtual ~CameraManager();    // 0x1403b94b0
    const Eva::EmVector* sub_140251ed0();  // 0x140251ed0 (folded)
    Eva::EmCamera* GetCamera();  // +0x20 (folded into 0x140022660)
    void sub_1403b96d0(Eva::EmCamera* camera, const void* arg2, int arg3);  // 0x1403b96d0, not reviewed

private:
    unsigned char m_pad08[0x18];
    Eva::EmCamera* m_camera20;
    unsigned char m_pad28[0x98];
};
static_assert(sizeof(CameraManager) == 0xc0, "CameraManager size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
