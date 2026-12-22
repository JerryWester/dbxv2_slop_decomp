#pragma once
#include "Game/Event/IPhase.h"
#include "Game/Lobby/LobbyCharaEntry.h"
#include "Game/Menu/LoadNormal.h"
#include "ao/CProcBase.h"

namespace XG {
namespace Game {
namespace Event {

// Phase that prepares a room for one player behind a loading screen
// (vtables 0x140fdb738 and 0x140fdb770). GUESS: member and method names.
class SingleRoom : public IPhase, public ao::CProc<SingleRoom> {
public:
    // Event factory (referenced from the creator table at 0x140fd9100).
    static IPhase* Create(int mode);

    SingleRoom() : m_load(nullptr), m_finished(0), m_time(0.0f) {}
    virtual ~SingleRoom() {
        m_finished = 0;
        m_time = 0.0f;
        if (m_load != nullptr) {
            delete m_load;
            m_load = nullptr;
        }
    }
    virtual void Start();
    virtual void Update();
    virtual int IsFinished();
    virtual void Finish();  // 0x1403ae8d0: takes the shared save reference, not written
    virtual int GetNextPhase();

private:
    void ProcStart(int arg);  // 0x1403aecd0: uses the save system, not written
    void SetCharacter(int id, const Lobby::LobbyCharaEntry* entry);

    Menu::LoadNormal* m_load;  // +0x68
    int m_finished;            // +0x70
    float m_time;              // +0x74, seconds since the start
};
static_assert(sizeof(SingleRoom) == 0x78, "phase allocation");

}  // namespace Event
}  // namespace Game
}  // namespace XG
