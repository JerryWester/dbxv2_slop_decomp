#pragma once
#include "Game/Event/IPhase.h"
#include "Game/Menu/Logo.h"

namespace XG {
namespace Game {
namespace Event {

// Phase of the logos at the start of the game (vtable 0x140fda6f8).
class Logo : public IPhase {
public:
    // Event factory (referenced from the creator table at 0x140fd9020).
    static IPhase* Create(int mode);

    Logo() {}
    virtual ~Logo() {}
    virtual void Start();
    virtual void Update();
    virtual int IsFinished();
    virtual void Finish() {}
    virtual int GetNextPhase();  // 0x1403a34a0: uses the invite service, not written

private:
    Menu::Logo m_logo;  // +0x08
};

}  // namespace Event
}  // namespace Game
}  // namespace XG
