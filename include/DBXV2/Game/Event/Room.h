#pragma once
#include "Game/Event/IPhase.h"
#include "Game/Menu/RoomControl.h"

namespace XG {
namespace Game {
namespace Event {

// Phase of the online room menu (vtable 0x140fdad28).
class Room : public IPhase {
public:
    // Event factory (referenced from the creator table at 0x140fd90f0).
    static IPhase* Create(int mode);

    Room() : m_control(nullptr), m_next_phase(-1) {}
    virtual ~Room() {
        if (m_control != nullptr) {
            delete m_control;
            m_control = nullptr;
        }
    }
    virtual void Start();
    virtual void Update();  // 0x1403a6310: uses the invite service, not written
    virtual int IsFinished();
    virtual void Finish();
    virtual int GetNextPhase() { return m_next_phase; }

private:
    Menu::RoomControl* m_control;  // +0x08
    int m_next_phase;              // +0x10
};

}  // namespace Event
}  // namespace Game
}  // namespace XG
