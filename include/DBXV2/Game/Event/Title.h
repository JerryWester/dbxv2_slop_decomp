#pragma once
#include "Game/Common/System/ResetManager.h"
#include "Game/Event/IPhase.h"
#include "Game/Menu/TitleMenu.h"

namespace XG {
namespace Game {
namespace Sound {
void StopBankType(int bank_type, int release_ms);  // 0x140364060
}

namespace Event {

// Phase of the title screen (vtable 0x140fdb7e0). GUESS: member names.
class Title : public IPhase {
public:
    // Event factory of the phase table.
    static IPhase* Create(int mode);

    explicit Title(int mode)
        : m_mode(mode), m_menu(nullptr), m_reset_locked(0), m_finished(0), m_next_phase(-1) {}
    virtual ~Title() {
        m_finished = 1;
        if (m_menu != nullptr) {
            delete m_menu;
            m_menu = nullptr;
        }
        Sound::StopBankType(1, 0);
        if (m_reset_locked) {
            Common::System::ResetManager::GetInstance()->SetPermission(1);
            m_reset_locked = 0;
        }
    }
    virtual void Start();       // 0x1403af4b0: uses the save system, not written
    virtual void Update();      // 0x1403af5a0: uses the account object, not written
    virtual int IsFinished() { return m_finished; }
    virtual void Finish();
    virtual int GetNextPhase();

private:
    int m_mode;                // +0x08, argument of the factory
    Menu::TitleMenu* m_menu;   // +0x10
    int m_reset_locked;        // +0x18, the reset is forbidden by this phase
    int m_finished;            // +0x1c
    int m_next_phase;          // +0x20
};
static_assert(sizeof(Title) == 0x28, "phase allocation");

}  // namespace Event
}  // namespace Game
}  // namespace XG
