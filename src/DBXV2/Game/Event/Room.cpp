#include "Game/Event/Room.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Event {

IPhase* Room::Create(int mode) {
    return XG_NEW Room();
}

// The phase ends when its menu is gone.
int Room::IsFinished() {
    return m_control == nullptr;
}

void Room::Start() {
    if (m_control != nullptr) {
        delete m_control;
        m_control = nullptr;
    }
    m_control = XG_NEW Menu::RoomControl();
}

void Room::Finish() {
    if (m_control != nullptr) {
        delete m_control;
        m_control = nullptr;
    }
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
