#pragma once
#include "Game/Event/IPhase.h"

namespace XG {
namespace Game {
namespace Event {

// Battle phase without any content (vtable 0x140fd86c8); it never finishes by
// itself. All its slots are folded bodies, the deleting destructor is IPhase's.
class BattleBlank : public IPhase {
public:
    // Event factory (referenced from the creator table at 0x140fd9190).
    static IPhase* Create(int mode);

    BattleBlank() {}
    virtual void Start() {}
    virtual void Update() {}
    virtual int IsFinished() { return 0; }
    virtual void Finish() {}
    virtual int GetNextPhase() { return 3; }
};

}  // namespace Event
}  // namespace Game
}  // namespace XG
