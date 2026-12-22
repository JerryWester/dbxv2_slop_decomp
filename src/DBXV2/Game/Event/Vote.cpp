#include "Game/Event/Vote.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Event {

IPhase* Vote::Create(int mode) {
    return XG_NEW Vote();
}

void Vote::Start() {
    if (m_control != nullptr) {
        delete m_control;
        m_control = nullptr;
    }
    m_control = XG_NEW Menu::VoteControl();
}

// Closes the menu once it is done and continues with phase 12.
void Vote::Update() {
    if (m_control != nullptr && m_control->IsFinished()) {
        m_next_phase = 0xc;
        if (m_control != nullptr) {
            delete m_control;
            m_control = nullptr;
        }
    }
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
