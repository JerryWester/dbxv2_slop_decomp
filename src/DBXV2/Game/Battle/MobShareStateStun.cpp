#include "Game/Battle/MobShareStateStun.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

// GUESS: name. A duration in 16.16 fixed-point frames at 60 frames per second.
struct FixedFrameVal {
    FixedFrameVal() : m_raw(0) {}
    FixedFrameVal(const FixedFrameVal& other) : m_raw(other.m_raw) {}
    int m_raw;
};

// GUESS: name. The object that maps a fighter to its action data; only the
// slot this unit calls is typed.
struct StunActionMapper {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual FixedFrameVal GetStunDuration(Mob* mob);  // +0x50
};

// The fighter's bad-status block at Mob +0xfb0.
struct StunBadStatus {
    FixedFrameVal GetStunDuration();  // 0x140104760
};

int IsMobRemote(Mob* mob);                  // 0x1400d02d0
StunActionMapper* MobGetActionMapper(Mob* mob);  // 0x1400c8a70
uint64_t MobGetStatusFlags(Mob* mob);       // 0x1400c8b00
void MobPlayAction(Mob* mob, int bacId);    // 0x1400c3be0

namespace {

// The fighter's flag words from +0x54.
struct StunMobFlags {
    uint32_t : 4;
    uint32_t m_air54 : 2;  // bits 4 and 5
    uint32_t : 26;
    uint32_t m_unknown58[4];
    uint32_t : 1;
    uint32_t m_stun68 : 1;  // the stun came from the bad-status block
    uint32_t : 30;
    uint32_t : 1;
    uint32_t m_stun6c : 1;
    uint32_t : 30;
};
inline StunMobFlags* MobFlags(Mob* mob) {
    return reinterpret_cast<StunMobFlags*>(reinterpret_cast<uint8_t*>(mob) + 0x54);
}
inline StunBadStatus* MobStunStatus(Mob* mob) {
    return reinterpret_cast<StunBadStatus*>(reinterpret_cast<uint8_t*>(mob) + 0xfb0);
}

}  // namespace

// 0x140136e20
void MobShareStateStun::OnEnter() {
    MobStateShareBase::OnEnter();
    m_stunDurationFixed28 = 0;

    if (IsMobRemote(m_mob08) != 0) {
        return;
    }
    if (MobFlags(m_mob08)->m_stun6c) {
        MobFlags(m_mob08)->m_stun68 = 0;
        return;
    }

    if (*(reinterpret_cast<uint8_t*>(m_mob08) + 0x68) & 2u) {
        m_stunDurationFixed28 = MobStunStatus(m_mob08)->GetStunDuration().m_raw;
    } else {
        m_stunDurationFixed28 = MobGetActionMapper(m_mob08)->GetStunDuration(m_mob08).m_raw;
    }

    int bacId = 0x44;
    if (MobFlags(m_mob08)->m_air54 || (MobGetStatusFlags(m_mob08) & 0x10u) != 0) {
        bacId = 0x47;
    }
    MobPlayAction(m_mob08, bacId);
}

// 0x140136ed0
int MobShareStateStun::OnUpdate(float dt) {
    if (IsMobRemote(m_mob08) != 0) {
        return 0;
    }

    int loopBac;
    int endBac;
    if (MobFlags(m_mob08)->m_air54 || (MobGetStatusFlags(m_mob08) & 0x10u) != 0) {
        endBac = 0x49;
        loopBac = 0x48;
    } else {
        endBac = 0x46;
        loopBac = 0x45;
    }

    int cancel = CheckCancelTransition();
    if (cancel != 0) {
        return cancel;
    }

    MobAction* act = GetMobAction();
    switch (act->m_actionIdB8) {
    case 0x44:
    case 0x47:
        if (act->IsCurrentAnimFinished()) {
            MobPlayAction(m_mob08, loopBac);
        }
        break;
    case 0x45:
    case 0x48:
        if (static_cast<int>(static_cast<uint32_t>(m_stateTimer14 * 3932160.0f)) >= m_stunDurationFixed28) {
            MobPlayAction(m_mob08, endBac);
        }
        m_stateTimer14 += dt;
        break;
    case 0x46:
    case 0x49:
        if (act->IsCurrentAnimFinished()) {
            return CheckMovementOrIdle(0, 0);
        }
        break;
    default:
        return CheckMovementOrIdle(0, 0);
    }
    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
