#pragma once
#include "Game/Quest/Cast/EventCastMob.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Cast {

// RTTI EventCastCom (vtable dat_14110c278, 154 slots, 0x5d0 bytes): a battle
// mob the game controls. It turns the character code of the quest data into
// the fighter to spawn: a fixed character, one of the quest's characters, a
// copy of the host, or a rival or ally picked from the player's progress.
class EventCastCom : public EventCastMob {
public:
    EventCastCom();            // 0x1407cf4a0
    ~EventCastCom() override;  // 0x1407cf4d0; deleting 0x1407cf4e0

    void vf01() override;                // 0x1407cf530
    void vf02(void* party) override;     // 0x1407cf6f0
    void vf115(const CastData* data, EventMobSpec* spec) override;  // 0x1407cf6d0
    void vf116(CastSetup* setup) override;  // 0x1407cfbf0

private:
    // GUESS: names. Both pick the fighter for the host's progress; only the
    // first can add an attachment.
    void SetupRival();  // 0x1407cfc60
    void SetupAlly();   // 0x1407cfe70
};
static_assert(sizeof(EventCastCom) == 0x5d0, "EventCastCom size");

}  // namespace Cast
}  // namespace Quest
}  // namespace Game
}  // namespace XG
