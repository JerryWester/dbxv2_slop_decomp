#pragma once
#include "Game/Lobby/ICharaState.h"
#include "Game/Lobby/ILobbyChara.h"

namespace XG {
namespace Game {
namespace Lobby {

// States of a lobby character, from the factory CharaStateShareBase::Create.
enum LobbyCharaStateId {
    LOBBY_STATE_NONE         = 0x00,
    LOBBY_STATE_FW           = 0x01,
    LOBBY_STATE_WALK         = 0x02,
    LOBBY_STATE_RUN          = 0x03,
    LOBBY_STATE_JUMP         = 0x04,
    LOBBY_STATE_RISE         = 0x05,
    LOBBY_STATE_FALL         = 0x06,
    LOBBY_STATE_BOOST_DASH   = 0x07,
    LOBBY_STATE_FREE_FALL    = 0x08,
    LOBBY_STATE_SUITE_HEIGHT = 0x09,
    LOBBY_STATE_RIDE_START   = 0x0a,
    LOBBY_STATE_RIDE_FW      = 0x0b,
    LOBBY_STATE_RIDE_RUN     = 0x0c,
    LOBBY_STATE_RIDE_BOOST   = 0x0d,
    LOBBY_STATE_RIDE_REBOOST = 0x0e,
    LOBBY_STATE_RIDE_BRAKE   = 0x0f,
    LOBBY_STATE_RIDE_CRASH   = 0x10,
    LOBBY_STATE_RIDE_END     = 0x11,
    LOBBY_STATE_TELEPORT     = 0x12,
    LOBBY_STATE_TALK         = 0x13,
    LOBBY_STATE_EMOTION      = 0x14,
    LOBBY_STATE_SCRIPT       = 0x15
};

// XG::Game::Lobby::CharaStateShareBase, vtable 0x14109f558 (11 slots), 0x38
// bytes. Shared base of every CharaShareState*, the lobby counterpart of
// Battle::MobStateShareBase. Method names are GUESSES; "Can..." methods ask the
// Command of the character and check the state flags.
class CharaStateShareBase : public ICharaState {
public:
    CharaStateShareBase(ILobbyChara* chara, int stateId, int action);  // 0x1404a2190

    // Makes the state object of a LobbyCharaStateId; other ids give CharaStateNull.
    static ICharaState* Create(int stateId, ILobbyChara* chara);  // 0x1404a2aa0

    virtual void vf01() override;  // 0x1404a3fa0
    virtual int IsAirborne();      // slot 7, 0x1404a36c0
    virtual int GetActionVf08();   // slot 8, 0x1404a3730: 2 ground, 4 air, 0x17 walk only
    virtual int GetActionVf09();   // slot 9, 0x1404a36f0: 6 ground, 8 air, 0x18 walk only
    virtual int CanTurnVf10();     // slot 10, 0x1404a26c0: 0 while actions 3..5 and 7..9 play

    int CanRise();                         // 0x1404a26f0
    int CanFall();                         // 0x1404a2750
    int CanJumpHeld();                     // 0x1404a27e0
    int CanJumpPressed();                  // 0x1404a2840
    int IsStickTilted(float threshold);    // 0x1404a28a0
    int IsBoostDashInput();                // 0x1404a28c0
    int IsRiseInput();                     // 0x1404a28f0
    int CanLeaveRide();                    // 0x1404a2920
    int IsRideCrashed();                   // 0x1404a2970
    int IsRideStopped();                   // 0x1404a29a0
    int IsStickTiltedRun();                // 0x1404a29d0 (0.6)
    int IsFollowRiseInput();               // 0x1404a2a00
    int IsStickTiltedWalk();               // 0x1404a2a30 (0.1 to 0.6)
    LobbyCharaAction* GetAction();         // 0x1404a36b0

    // The next state for the input, or 0. checkCurrent also allows the state the
    // character is already in.
    int CheckMovementTransition(int checkCurrent, int allowHeld);  // 0x1404a3770
    int CheckMovementOrIdle(int checkCurrent, int allowHeld);      // 0x1404a3d30
    int CheckRideTransition(int checkCurrent, int allowHeld);      // 0x1404a3d50
    int CheckRideOrIdle(int checkCurrent, int allowHeld);          // 0x1404a3f80

    void AlignToGround();                                          // 0x1404a3fe0
    void SetRideVelocity();                                        // 0x1404a4050
    int CheckJumpLanding(int fromAir, float startY);               // 0x1404a40e0
    int IsJumpMoving();                                            // 0x1404a4140
    void MoveJump(float dt, float time, int fromAir, float startY);  // 0x1404a4170
    void MoveRide(float dt);                                       // 0x1404a43c0

protected:
    // GUESS: name and owner. Returns 0; identical-code folding merged its
    // body with CharaStateNull::vf03, which is where BoostDash's call lands.
    // The call passes no float, so it takes only `this`.
    int checkInterrupt();

    // GUESS: names, from Battle::MobStateShareBase. Both are folded with other
    // functions: 0x14001f590 returns 0, 0x1400be0d0 returns its argument.
    int GetActionGroupOffset();
    int FilterAction(int action);

    int CanEnterTeleport();
    int CanEnterSuiteHeight();
    int IsFollowFallInput();
    int IsOnRide();
    int CanEnterRideEnd();
    int CanWalk();
    int CanEnterRise();
    int CanEnterBoostDash();
    int CanEnterRide();

    int m_action;             // 0x20 action vf01 plays, -1 for none
    int m_unknown24;          // 0x24
    Common::IChara* m_unknown28;  // 0x28 the model, copy of ILobbyChara +0x5a8
    int m_unknown30;          // 0x30, 0
};
static_assert(sizeof(CharaStateShareBase) == 0x38, "CharaStateShareBase size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
