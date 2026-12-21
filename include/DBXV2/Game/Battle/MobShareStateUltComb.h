#pragma once
#include <cstdint>
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// ---------------------------------------------------------------------------
// XG::Game::Battle::MobShareStateUltComb
//
// Joining a team ultimate (MOB_STATE_ULT_COMB = 0x37).
// Vtable: 0x140f6faa8 (17 slots). Size: 0x68 bytes.
//
// The fighter plays the call (BAC 0x898) for a second and can then move around
// while the others answer. Moving is a small state machine of its own, with
// cut-down copies of the idle, run, rise, fall and jump states.
// ---------------------------------------------------------------------------
class MobShareStateUltComb : public MobStateShareBase {
public:
    enum SubState {
        SUB_NOT_STARTED = -1,
        SUB_IDLE = 0,
        SUB_RUN = 1,
        SUB_RISE = 2,
        SUB_FALL = 3,
        SUB_JUMP = 4,
        SUB_NONE = 5,
        SUB_COUNT = 6
    };

    explicit MobShareStateUltComb(Mob* mob) : MobStateShareBase(mob, MOB_STATE_ULT_COMB, -1) {
        m_callTime2c = 0;
        m_unk3c = 0;
        Reset();
    }

    virtual void OnEnter();               // [1]  0x140138130
    virtual void OnExit();                // [2]  0x140138110
    virtual int OnUpdate(float dt);       // [3]  0x140138220
    virtual void OnPostUpdate(float dt);  // [4]  0x1401381e0
    virtual void Reset();                 // [16] 0x140138540

private:
    typedef void (MobShareStateUltComb::*EnterFn)();
    typedef void (MobShareStateUltComb::*UpdateFn)(float dt);
    static const EnterFn kEnter[SUB_COUNT];    // 0x140f72150
    static const UpdateFn kUpdate[SUB_COUNT];  // 0x140f72180

    int SelectMoveBac(int entering);    // 0x140138380
    void ChangeByState(int stateId);    // 0x1401384f0
    void EnterFall();                   // 0x140138570
    void EnterIdle();                   // 0x1401385d0
    void EnterJump();                   // 0x140138750
    void EnterRise();                   // 0x140138c90
    void EnterRun();                    // 0x140138ce0
    void UpdateFacing();                // 0x140138dc0
    void UpdateVerticalInput();         // 0x140138e30
    void UpdateVerticalMove();          // 0x140138f30
    void UpdateFall(float dt);          // 0x140138fc0
    void UpdateIdle(float dt);          // 0x1401391c0
    void UpdateJump(float dt);          // 0x140139230
    void UpdateRise(float dt);          // 0x140139620
    void UpdateRun(float dt);           // 0x140139770
    void EnterNone() {}
    void UpdateNone(float) {}

    __forceinline void ChangeSub(int sub);
    __forceinline void ChangeByStateInline(int stateId);
    __forceinline void StartMotionBlend();
    __forceinline void Land(int bacId);

    int m_left28;         // +0x28 has left the team ultimate
    int m_callTime2c;     // +0x2c time left of the call, 16.16 frames
    int m_subEntered30;   // +0x30 the enter function of the sub-state ran
    int m_prevSub34;      // +0x34
    int m_sub38;          // +0x38 SubState
    int m_unk3c;          // +0x3c
    int m_landingBac40;   // +0x40
    int m_rising44;       // +0x44
    int m_falling48;      // +0x48
    int m_held4c;         // +0x4c jump button is held
    int m_fromAir50;      // +0x50 jumped in the air
    int m_direction54;    // +0x54 0 = neutral, 1 = forward, 2 = back
    float m_startY58;     // +0x58
    float m_heldTime5c;   // +0x5c
    int m_unk60;          // +0x60
    int m_pad64;          // +0x64
};
static_assert(sizeof(MobShareStateUltComb) == 0x68, "MobShareStateUltComb size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
