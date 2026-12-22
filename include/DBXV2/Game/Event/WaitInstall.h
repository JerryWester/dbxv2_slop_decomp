#pragma once
#include "Game/Event/IPhase.h"
#include "Game/Menu/WaitInstall.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Event {

// Phase that waits for the installation of the game (vtable 0x140fdb8f8).
class WaitInstall : public IPhase {
public:
    // Event factory (referenced from the creator table at 0x140fd9030).
    static IPhase* Create(int mode);

    WaitInstall() : m_menu(XG_NEW Menu::WaitInstall()) {}
    virtual ~WaitInstall() {
        if (m_menu != nullptr) {
            delete m_menu;
            m_menu = nullptr;
        }
    }
    virtual void Start();
    virtual void Update() {}
    virtual int IsFinished();
    virtual void Finish();
    virtual int GetNextPhase();

private:
    Menu::WaitInstall* m_menu;  // +0x08
};

}  // namespace Event
}  // namespace Game
}  // namespace XG
