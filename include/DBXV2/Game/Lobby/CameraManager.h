#pragma once
#include "Eva/EmCamera.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Lobby {

// The base in RTTI; the first user makes the object.
template <class T>
class CSingleton {
public:
    virtual ~CSingleton() {}
    static T* GetInstance() {
        if (s_instance == nullptr) {
            s_instance = XG_NEW T();
        }
        return s_instance;
    }

    static bool HasInstance() { return s_instance != nullptr; }  // GUESS: name

private:
    static T* s_instance;
};

// XG::Game::Lobby::CameraManager, vtable 0x141083000. Only what the character
// states use is declared here. GUESS: method name.
class CameraManager : public CSingleton<CameraManager> {
public:
    CameraManager();             // 0x1403b92f0
    virtual ~CameraManager();    // 0x1403b94b0
    const Eva::EmVector* sub_140251ed0();  // 0x140251ed0 (folded)
    Eva::EmCamera* GetCamera();  // +0x20 (folded into 0x140022660)

private:
    unsigned char m_pad08[0x18];
    Eva::EmCamera* m_camera20;
    unsigned char m_pad28[0x98];
};
static_assert(sizeof(CameraManager) == 0xc0, "CameraManager size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
