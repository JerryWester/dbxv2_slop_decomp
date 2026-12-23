#pragma once
#include "Game/Event/IPhase.h"

namespace XG {
namespace Game {
namespace Common { class CmnDemoPlayer; }

namespace Event {

// Plays one of two cutscenes, chosen at random, before the raid of Freeza's army.
// RTTI: IPhase is the only parent; vtable 0x140fd9bd8. GUESS: the names of the members and
// enumerators.
class FreezaAttackDemo : public IPhase {
public:
    static IPhase* Create(int mode);             // 0x14039b8b0

    explicit FreezaAttackDemo(int mode);         // 0x14039b550
    inline ~FreezaAttackDemo() override;         // expanded in ??_G 0x14039b830
    void Start() override {}
    void Update() override;                      // 0x14039b910
    int IsFinished() override;                   // 0x14039b900
    void Finish() override {}
    int GetNextPhase() override { return m_next_phase0c; }

private:
    enum Mode { kModePlay = 0, kModeSkip = 1 };
    enum State { kStateLoad = 0, kStatePlay = 1, kStateEnd = 2, kStateNone = 3 };

    int m_state8;                        // State
    int m_next_phase0c;                  // -1 while the cutscene runs
    Common::CmnDemoPlayer* m_player10;
};
static_assert(sizeof(FreezaAttackDemo) == 0x18, "allocation of Create");

}  // namespace Event
}  // namespace Game
}  // namespace XG
