#pragma once
#include "Game/Event/IPhase.h"

namespace XG {
namespace Game {
namespace Event {

// First phase after the start and after every reset (vtable 0x140fd8eb8). Its
// deleting destructor is the one of IPhase.
class Boot : public IPhase {
public:
    // Event factory (referenced from the creator table at 0x140fd9010).
    static IPhase* Create(int mode);

    Boot() : m_next_phase(1) {}
    virtual void Start();
    virtual void Update();
    virtual int IsFinished();
    virtual void Finish();
    virtual int GetNextPhase() { return m_next_phase; }

private:
    int m_next_phase;  // +0x08
};

}  // namespace Event
}  // namespace Game
}  // namespace XG
