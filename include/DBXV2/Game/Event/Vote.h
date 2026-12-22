#pragma once
#include "Game/Event/IPhase.h"
#include "Game/Menu/VoteControl.h"

namespace XG {
namespace Game {
namespace Event {

// Phase of the vote menu (vtable 0x140fdb868).
class Vote : public IPhase {
public:
    // Event factory (referenced from the creator table at 0x140fd9210).
    static IPhase* Create(int mode);

    Vote() : m_control(nullptr), m_next_phase(-1) {}
    virtual ~Vote() {
        if (m_control != nullptr) {
            delete m_control;
            m_control = nullptr;
        }
    }
    virtual void Start();
    virtual void Update();
    // The last three are folded with the ones of Room.
    virtual int IsFinished() { return m_control == nullptr; }
    virtual void Finish() {
        if (m_control != nullptr) {
            delete m_control;
            m_control = nullptr;
        }
    }
    virtual int GetNextPhase() { return m_next_phase; }

private:
    Menu::VoteControl* m_control;  // +0x08
    int m_next_phase;              // +0x10
};

}  // namespace Event
}  // namespace Game
}  // namespace XG
