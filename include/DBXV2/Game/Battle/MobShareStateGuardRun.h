#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// RTTI: MobShareStateGuardRun : MobStateShareBase, state 0x0c.
// Moving while guarding. Shares its layout and two helpers with MobShareStateRun.
class MobShareStateGuardRun : public MobStateShareBase {
public:
    explicit MobShareStateGuardRun(Mob* mob);  // 0x14012ddf0
    ~MobShareStateGuardRun() override;
    void OnEnter() override;                  // [1] 0x14012dfa0
    void OnExit() override;                   // [2] 0x14012dec0
    int OnUpdate(float dt) override;          // [3] 0x14012e110
    float GetElapsedTime() override;          // [5] 0x14012df10
    float vf06() override;                    // [6] 0x14012df80

private:
    void UpdateFacing();                 // 0x14012e720 (folded with MobShareStateRun)
    void UpdateVerticalInput();          // 0x14012e7c0 (folded with MobShareStateRun)
    void SelectMoveBac(int entering);    // 0x14012e490
    void UpdatePitchInput();             // 0x14012e8a0
    void UpdateVerticalMove();           // 0x14012ea60
    void ResetMembers();
    void StopMoveSound();
    void UpdateMoveSound();

    int m_chargedMove28;   // +0x28 set in move mode 0x0b, which allows GuardDash
    int m_freeRun2c;       // +0x2c 1 = moves the way it faces, 0 = circles the target
    int m_rising30;        // +0x30
    int m_falling34;       // +0x34
    float m_sinceTurn38;   // +0x38 seconds since the last change of m_freeRun2c
    int m_prevBac3c;       // +0x3c
    void* m_moveSound40;   // +0x40 Sound::Handle
};
static_assert(sizeof(MobShareStateGuardRun) == 0x48, "MobShareStateGuardRun size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
