#pragma once
#include "Game/Common/FrameTiming.h"
#include "Game/Event/IPhase.h"
#include "Game/Lobby/CMain.h"

namespace XG {
namespace Game {
namespace Event {

// Phase of the main lobby (vtable 0x140fda5b0). The lobby object lives behind
// ILobby. The framework's own frame timing is off for as long as the phase
// exists.
class LobbyPhase : public IPhase {
public:
    // Event factory (referenced from the creator table).
    static IPhase* Create(int mode);

    LobbyPhase() : m_timing_enabled(Common::IsFrameworkTimingEnabled()) {
        Common::SetFrameworkTimingEnabled(false);
        m_unk08 = 60.0f;
        m_unk0c = 0;
        ILobby::Create();
    }
    virtual ~LobbyPhase() {
        ILobby::Destroy();
        Common::SetFrameworkTimingEnabled(m_timing_enabled != 0);
    }
    virtual void Start();  // 0x1403a2be0: uses the save system, not written
    virtual void Update();
    virtual int IsFinished();
    virtual void Finish();  // 0x1403a2730: uses the save system, not written
    virtual int GetNextPhase();

private:
    float m_unk08;         // +0x08, 60 at first
    int m_unk0c;           // +0x0c
    int m_timing_enabled;  // +0x10, state of the frame timing before the phase
};
static_assert(sizeof(LobbyPhase) == 0x18, "phase allocation");

}  // namespace Event
}  // namespace Game
}  // namespace XG
