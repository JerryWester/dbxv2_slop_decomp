#pragma once

namespace XG {
namespace Game {
namespace Lobby {

class CommandLayoutFixer {
public:
    virtual ~CommandLayoutFixer() {}
};

// XG::Game::Lobby::Command, vtable 0x141083ff8 (24 slots). What the player or
// the AI of a lobby character wants to do; the states ask it before they
// change. Names are inferred from the states that use each slot. The members
// are not recovered.
class Command : public CommandLayoutFixer {
public:
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual int IsJumpPressed();             // slot 5
    virtual int IsRiseHeld();                // slot 6
    virtual int IsFallPressed();             // slot 7
    virtual int IsFallHeld();                // slot 8
    virtual int IsSuiteHeight();             // slot 9
    virtual int IsRideBoostPressed();        // slot 10
    virtual int IsBoostDash();               // slot 11
    virtual int IsRide();                    // slot 12
    virtual void vf13();
    virtual int IsTeleport();                // slot 14
    virtual int IsFollowRise();              // slot 15
    virtual int IsFollowFall();              // slot 16
    virtual int IsStickTilted(float threshold);     // slot 17
    virtual int IsStickReleased(float threshold);   // slot 18
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
