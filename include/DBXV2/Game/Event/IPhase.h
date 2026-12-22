#pragma once

namespace XG {
namespace Game {
namespace Event {

// Interface of the game's event phases (vtable 0x140fd8268). GUESS: the method
// names; they follow the bodies of the phases that implement them.
class IPhase {
public:
    virtual ~IPhase() {}
    virtual void Start() = 0;       // [1]
    virtual void Update() = 0;      // [2]
    virtual int IsFinished() = 0;   // [3]
    virtual void Finish() = 0;      // [4]
    virtual int GetNextPhase() = 0;  // [5]: number of the phase to run next, or -1
};

}  // namespace Event
}  // namespace Game
}  // namespace XG
