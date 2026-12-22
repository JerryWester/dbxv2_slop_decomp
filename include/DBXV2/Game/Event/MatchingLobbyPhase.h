#pragma once
#include "Game/Event/IPhase.h"
#include "Game/MatchingLobby/CMain.h"

namespace XG {
namespace Game {
namespace Event {

// Phase of the matching lobby (vtable 0x140fda670). It holds no data; the
// lobby object lives behind IMatchingLobby.
class MatchingLobbyPhase : public IPhase {
public:
    // Event factory (referenced from the creator table at 0x140fd9150).
    static IPhase* Create(int mode);

    MatchingLobbyPhase() { IMatchingLobby::Create(); }
    virtual ~MatchingLobbyPhase() { IMatchingLobby::Destroy(); }
    virtual void Start();
    virtual void Update();
    virtual int IsFinished();
    virtual void Finish();
    virtual int GetNextPhase();  // 0x1403a3130: uses the invite service, not written
};

}  // namespace Event
}  // namespace Game
}  // namespace XG
