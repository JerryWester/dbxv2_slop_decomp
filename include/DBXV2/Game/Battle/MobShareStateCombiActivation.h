#pragma once
#include <cstdint>
#include "Eva/EmMath.h"
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// Mob indices of a combination attack, -1 when unset.
struct MobCombiActivationIds {
    MobCombiActivationIds() : m_owner00(-1), m_partner04(-1), m_target08(-1) {}
    int m_owner00;
    int m_partner04;
    int m_target08;
};
struct __declspec(align(16)) MobCombiMove {
    uint64_t m_data00[4];
    Eva::EmVector& Move() { return reinterpret_cast<Eva::EmVector&>(m_data00[0]); }        // acceleration while moving
    Eva::EmVector& SavedAccel() { return reinterpret_cast<Eva::EmVector&>(m_data00[2]); }  // acceleration to restore
};

// Base of the states of a combination attack that is running.
class MobShareStateCombiActivationBase : public MobStateShareBase {
public:
    MobShareStateCombiActivationBase(Mob* mob, int stateId, int flags)
        : MobStateShareBase(mob, stateId, flags), m_started28(0) {}

protected:
    __forceinline void KeepPlayers();
    __forceinline void StartWhenReady(int flag);
    int ShouldLeave();                // 0x140125c20
    void ResetSpeed();                // 0x140125d20
    int UpdateRequests(float dt);     // 0x140125d80
    int CheckWall(Mob* mob, float distance, const Eva::EmVector* dir, Eva::EmVector* outNormal);  // 0x140124ef0

    int m_started28;                  // +0x28 the combination's action was started
    MobCombiActivationIds m_ids2c;    // +0x2c
};

class MobShareStateCombiActivationOwnerWaiting : public MobShareStateCombiActivationBase {
public:
    explicit MobShareStateCombiActivationOwnerWaiting(Mob* mob)
        : MobShareStateCombiActivationBase(mob, MOB_STATE_COMBI_ACTIVATION_OWNER_WAITING, -1), m_entered38(0) {}
    void OnEnter() override;                  // [1] 0x140125790
    void OnExit() override;                   // [2] 0x140125310
    int OnUpdate(float dt) override;          // [3] 0x140125fd0

private:
    int m_entered38;
};
static_assert(sizeof(MobShareStateCombiActivationOwnerWaiting) == 0x40, "MobShareStateCombiActivationOwnerWaiting size");

class MobShareStateCombiActivationOwner : public MobShareStateCombiActivationBase {
public:
    explicit MobShareStateCombiActivationOwner(Mob* mob)
        : MobShareStateCombiActivationBase(mob, MOB_STATE_COMBI_ACTIVATION_OWNER, -1) {}
    void OnEnter() override;                  // [1] 0x140125580
    void OnExit() override;                   // [2] 0x1401251d0
    int OnUpdate(float dt) override;          // [3] 0x140125ef0
};
static_assert(sizeof(MobShareStateCombiActivationOwner) == 0x38, "MobShareStateCombiActivationOwner size");

class MobShareStateCombiActivationPartnerWaiting : public MobShareStateCombiActivationBase {
public:
    explicit MobShareStateCombiActivationPartnerWaiting(Mob* mob)
        : MobShareStateCombiActivationBase(mob, MOB_STATE_COMBI_ACTIVATION_PARTNER_WAITING, -1), m_entered38(0) {}
    void OnEnter() override;                  // [1] 0x1401259c0
    void OnExit() override;                   // [2] 0x140125310
    int OnUpdate(float dt) override;          // [3] 0x140125fd0

private:
    int m_entered38;
};
static_assert(sizeof(MobShareStateCombiActivationPartnerWaiting) == 0x40, "MobShareStateCombiActivationPartnerWaiting size");

class MobShareStateCombiActivationPartner : public MobShareStateCombiActivationBase {
public:
    explicit MobShareStateCombiActivationPartner(Mob* mob)
        : MobShareStateCombiActivationBase(mob, MOB_STATE_COMBI_ACTIVATION_PARTNER, -1) {}
    void OnEnter() override;                  // [1] 0x140125830
    void OnExit() override;                   // [2] 0x140125340
    int OnUpdate(float dt) override;          // [3] 0x140126020
};
static_assert(sizeof(MobShareStateCombiActivationPartner) == 0x38, "MobShareStateCombiActivationPartner size");

class MobShareStateCombiActivationTargetMoveTo : public MobShareStateCombiActivationBase {
public:
    explicit MobShareStateCombiActivationTargetMoveTo(Mob* mob)
        : MobShareStateCombiActivationBase(mob, MOB_STATE_COMBI_ACTIVATION_TARGET_MOVE_TO, -1), m_move40(), m_arrived60(0), m_cancelOnExit64(1), m_hitWall68(0) {}
    void OnEnter() override;                  // [1] 0x140125b70
    void OnExit() override;                   // [2] 0x140125400
    int OnUpdate(float dt) override;          // [3] 0x140126330

private:
    void Finish();                            // 0x140125460
    __forceinline void FinishInline();

    MobCombiMove m_move40;
    int m_arrived60;
    int m_cancelOnExit64;
    int m_hitWall68;
};
static_assert(sizeof(MobShareStateCombiActivationTargetMoveTo) == 0x70, "MobShareStateCombiActivationTargetMoveTo size");

class MobShareStateCombiActivationTarget : public MobShareStateCombiActivationBase {
public:
    explicit MobShareStateCombiActivationTarget(Mob* mob)
        : MobShareStateCombiActivationBase(mob, MOB_STATE_COMBI_ACTIVATION_TARGET, -1), m_entered38(0) {}
    void OnEnter() override;                  // [1] 0x140125a30
    void OnExit() override;                   // [2] 0x1401253b0
    int OnUpdate(float dt) override;          // [3] 0x140126100

private:
    int m_entered38;
};
static_assert(sizeof(MobShareStateCombiActivationTarget) == 0x40, "MobShareStateCombiActivationTarget size");

class MobShareStateCombiActivationBystander : public MobShareStateCombiActivationBase {
public:
    explicit MobShareStateCombiActivationBystander(Mob* mob)
        : MobShareStateCombiActivationBase(mob, MOB_STATE_COMBI_ACTIVATION_BYSTANDER, -1) {}
    void OnEnter() override;                  // [1] 0x1401254c0
    void OnExit() override;                   // [2] 0x1401251b0
    int OnUpdate(float dt) override;          // [3] 0x14001f590
};
static_assert(sizeof(MobShareStateCombiActivationBystander) == 0x38, "MobShareStateCombiActivationBystander size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
