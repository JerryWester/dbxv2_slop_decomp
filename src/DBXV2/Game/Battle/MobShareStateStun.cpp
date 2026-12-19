#include "Game/Battle/MobShareStateStun.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

struct FixedFrameVal {
    int m_raw;
};

struct StunActionMapper {
    FixedFrameVal* GetStunDuration(FixedFrameVal* outVal, Mob* mob) {
        typedef FixedFrameVal* (__fastcall *Fn)(StunActionMapper*, FixedFrameVal*, Mob*);
        void** vtbl = *reinterpret_cast<void***>(this);
        return reinterpret_cast<Fn>(vtbl[0x50 / 8])(this, outVal, mob);
    }
};

extern "C" {
int IsMobRemote(Mob* mob);                                            // 0x1400d02d0
FixedFrameVal* MobSubFB0GetStunDuration(void* subFB0, FixedFrameVal* outVal); // 0x140104760
StunActionMapper* MobGetActionMapper(Mob* mob);                       // 0x1400c8a70
uint64_t MobGetStatusFlags(Mob* mob);                                 // 0x1400c8b00
void MobPlayAction(Mob* mob, int bacId);                              // 0x1400c3be0
}

inline uint32_t MobFlags54(const Mob* mob) {
    return *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(mob) + 0x54);
}
inline uint32_t& MobFlags68(Mob* mob) {
    return *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(mob) + 0x68);
}
inline uint32_t MobFlags6C(const Mob* mob) {
    return *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(mob) + 0x6c);
}

}  // namespace

// 0x140136e20
void MobShareStateStun::OnEnter() {
    MobStateShareBase::OnEnter();
    m_stunDurationFixed28 = 0;

    if (IsMobRemote(m_mob08) != 0) {
        return;
    }

    if ((MobFlags6C(m_mob08) & 2u) != 0) {
        MobFlags68(m_mob08) &= ~2u;
        return;
    }

    FixedFrameVal durA;
    FixedFrameVal durB;
    const FixedFrameVal* dur;
    if ((*reinterpret_cast<const uint8_t*>(reinterpret_cast<const uint8_t*>(m_mob08) + 0x68) & 2u) != 0) {
        dur = MobSubFB0GetStunDuration(reinterpret_cast<uint8_t*>(m_mob08) + 0xfb0, &durA);
    } else {
        StunActionMapper* mapper = MobGetActionMapper(m_mob08);
        dur = mapper->GetStunDuration(&durB, m_mob08);
    }
    m_stunDurationFixed28 = dur->m_raw;

    int bacId = 0x44;
    if ((MobFlags54(m_mob08) & 0x30u) != 0 || (MobGetStatusFlags(m_mob08) & 0x10u) != 0) {
        bacId = 0x47;
    }
    MobPlayAction(m_mob08, bacId);
}

// 0x140136ed0
int MobShareStateStun::OnUpdate(float dt) {
    if (IsMobRemote(m_mob08) != 0) {
        return 0;
    }

    int endBac;
    int loopBac;
    if ((MobFlags54(m_mob08) & 0x30u) != 0 || (MobGetStatusFlags(m_mob08) & 0x10u) != 0) {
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
        if (act->IsCurrentAnimFinished() != 0) {
            MobPlayAction(m_mob08, loopBac);
            return 0;
        }
        break;
    case 0x45:
    case 0x48: {
        float& timer = *reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(this) + 0x14);
        if (static_cast<int>(static_cast<uint32_t>(timer * 3932160.0f)) >= m_stunDurationFixed28) {
            MobPlayAction(m_mob08, endBac);
        }
        timer += dt;
        return 0;
    }
    case 0x46:
    case 0x49:
        if (act->IsCurrentAnimFinished() != 0) {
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
