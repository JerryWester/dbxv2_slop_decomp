#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

extern "C" float g_timeStopPulseInterval141487e70;  // seconds between time-stop pulses

// Shared base of the two time stop states (0x140f720b0).
class MobShareStateTimeStopDamageBase : public MobStateShareBase {
public:
    MobShareStateTimeStopDamageBase(Mob* mob, int stateId, int flags, const char* name);  // 0x140137b40
    void OnEnter() override;                  // [1] 0x140130100
    virtual void Reset();                     // [16] 0x14001f580

protected:
    // Counts down the 16.16 frames to the next time-stop pulse; a pulse
    // sets Mob+0x70 bit 0x1000000 and restarts the count.
    void UpdatePulse(int step) {
        m_pulseTime28 -= step;
        if (m_pulseTime28 <= 0 || m_pulseNow2c == 1) {
            m_pulseTime28 = static_cast<int>(g_timeStopPulseInterval141487e70 * 65536.0f);
            m_pulseNow2c = 0;
            MobFlags70() |= 0x1000000;
        }
    }
    // Lets the mob move in stopped time again.
    void ReleaseTimeStop() {
        *reinterpret_cast<int*>(reinterpret_cast<unsigned char*>(m_mob08) + 0x6690) = -1;
        MobFlags70() |= 0x1000000;
    }
    unsigned int& MobFlags70() { return *reinterpret_cast<unsigned int*>(reinterpret_cast<unsigned char*>(m_mob08) + 0x70); }

    int m_pulseTime28;  // +0x28 16.16 frames to the next pulse
    int m_pulseNow2c;   // +0x2c pulse on the next update
};
static_assert(sizeof(MobShareStateTimeStopDamageBase) == 0x30, "MobShareStateTimeStopDamageBase size");

class MobShareStateTimeStopDamage : public MobShareStateTimeStopDamageBase {
public:
    explicit MobShareStateTimeStopDamage(Mob* mob)
        : MobShareStateTimeStopDamageBase(mob, MOB_STATE_TIME_STOP_DAMAGE, -1, "kMobStateType_TimeStopDamage"), m_stopTime30(0) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x140137df0
    void OnExit() override;                   // [2] 0x140137d20
    int OnUpdate(float dt) override;          // [3] 0x140137f60
    void Reset() override;                     // [16] 0x140138100

private:
    void SetTimeStopEffect(int on);           // 0x140137b80

    int m_stopTime30;          // +0x30 16.16 frames left (Mob+0x1df0 seconds)
    float m_savedAnimSpeed34;  // +0x34 animation speed restored on exit
    int m_keepStopped38;       // +0x38 nonzero: leave stopped time on exit
    int m_pad3c;
};
static_assert(sizeof(MobShareStateTimeStopDamage) == 0x40, "MobShareStateTimeStopDamage size");

class MobShareStateTimeStopDamageRelease : public MobShareStateTimeStopDamageBase {
public:
    explicit MobShareStateTimeStopDamageRelease(Mob* mob)
        : MobShareStateTimeStopDamageBase(mob, MOB_STATE_TIME_STOP_DAMAGE_RELEASE, -1, "kMobStateType_TimeStopDamageRelease") {}
    void OnEnter() override;                  // [1] 0x140137f30
    void OnExit() override;                   // [2] 0x140137dd0
    int OnUpdate(float dt) override;          // [3] 0x140138040
};
static_assert(sizeof(MobShareStateTimeStopDamageRelease) == 0x30, "MobShareStateTimeStopDamageRelease size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
