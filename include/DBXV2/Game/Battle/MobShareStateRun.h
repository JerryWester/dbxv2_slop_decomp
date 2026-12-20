#pragma once
#include <cstdint>
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// ---------------------------------------------------------------------------
// XG::Game::Battle::MobShareStateRun
//
// Normal ground and air movement (MOB_STATE_RUN = 0x02).
// Vtable: 0x140f71de0 (16 slots, as in MobStateShareBase). Size: 0x58 bytes.
//
// Manages:
//   - Free running (facing the way the fighter moves, BAC 0x02/0x03) against
//     strafing around the lock-on target (BAC 0x03..0x06: forward, back, sides),
//     with at least half a second between two changes while a target is locked.
//   - Rising and falling while moving, until the button is released.
//   - Single strafe steps (BAC 0xfa..0x101), queued at Mob+0x1878.
//   - The looping strafe sound (cue 0x59).
// MobShareStateGuardRun has the same members at +0x28..+0x34; the linker folded
// UpdateFacing and UpdateVerticalInput of the two classes.
//
// GUESS: method and member names.
// ---------------------------------------------------------------------------
class MobShareStateRun : public MobStateShareBase {
public:
    MobShareStateRun(Mob* mob);      // 0x140131f80
    virtual ~MobShareStateRun() {}   // deleting 0x140131fd0

    virtual void OnEnter();          // 0x140132180 (vtable slot 1)
    virtual void OnExit();           // 0x140132050 (vtable slot 2)
    virtual int OnUpdate(float dt);  // 0x1401322f0 (vtable slot 3)
    virtual float GetElapsedTime();  // 0x1401320a0 (vtable slot 5)
    virtual float vf06();            // 0x140132130 (vtable slot 6)

private:
    // Turns the fighter to the target or the move direction.
    void UpdateFacing();             // 0x14012e720
    // Ends the rise or fall once its button is released.
    void UpdateVerticalInput();      // 0x14012e7c0
    // Picks the movement animation; returns 1 if a new one starts.
    int SelectMoveBac(int entering);  // 0x1401325f0
    // Runs the queued single strafe steps.
    void UpdateSteps();              // 0x140132b20
    // Tilts the fighter up or down with the held buttons.
    void UpdatePitchInput();         // 0x140133070
    // Adds the rise or fall speed.
    void UpdateVerticalMove();       // 0x140133230
    // Starts, moves and stops the strafe sound.
    void UpdateStrafeSound();        // 0x1401332e0

    void ResetMembers();
    void EndSteps();
    __forceinline void StartMotionBlend();

    int m_chargedMove28;     // +0x28 set in move mode 0x0b, which allows GuardRun
    int m_freeRun2c;         // +0x2c 1 = runs the way it moves, 0 = strafes around the target
    int m_rising30;          // +0x30
    int m_falling34;         // +0x34
    int m_stepFoot38;        // +0x38 0 or 1, added to the step's BAC id (-1 = no step yet)
    int m_stepPlaying3c;     // +0x3c
    int m_stepSerial40;      // +0x40 last seen Mob+0x187c
    int m_stepBac44;         // +0x44 0xfa forward, 0xfc back, 0xfe and 0x100 sides
    float m_sinceTurn48;     // +0x48 seconds since the last change of m_freeRun2c
    int m_prevBac4c;         // +0x4c
    void* m_strafeSound50;   // +0x50 Sound::Handle
};
static_assert(sizeof(MobShareStateRun) == 0x58, "MobShareStateRun size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
