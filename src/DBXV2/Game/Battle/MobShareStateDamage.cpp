#include "Game/Battle/MobShareStateDamage.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

static const int kFallbackDamageBacIds[36] = {
    0x5d, 0x5f, 0x61, 0x63, 0x65, 0x67, 0x69, 0x6b, 0xe2, 0xe4, 0xe6, 0xe8,
    0x6d, 0x6f, 0x71, 0x73, 0x75, 0x77, 0x79, 0x7b, 0xea, 0xec, 0xee, 0xf0,
    0x7d, 0x7f, 0x81, 0x83, 0x85, 0x87, 0x89, 0x8b, 0xf2, 0xf4, 0xf6, 0xf8,
};

extern "C" {
int IsMobRemote(Mob* mob);                                            // 0x1400d02d0
int MobCheckTransformReset(Mob* mob, float value);                    // 0x1400d00c0
void MobRevertTransform(Mob* mob);                                    // 0x1400d0ed0
int MobGetGuardMoveMode(Mob* mob);                                    // 0x1400c8bb0
void MobPlayAction(Mob* mob, int bacId);                              // 0x1400c3be0
int AdjustDamageReactionFlags(uint32_t* flags, Mob* mob, int mode);   // 0x14011fb50
}

inline uint32_t MobFlags54(const Mob* mob) {
    return *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(mob) + 0x54);
}
inline Eva::EmRandom* MobRandomPtr(Mob* mob) {
    return reinterpret_cast<Eva::EmRandom*>(reinterpret_cast<uint8_t*>(mob) + 0x90);
}
inline uint32_t MobPendingDamageFlags1DF8(const Mob* mob) {
    return *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(mob) + 0x1df8);
}
inline int MobVal273C(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x273c);
}

}  // namespace

// 0x140128650
void MobShareStateDamage::OnEnter() {
    MobStateShareBase::OnEnter();

    Mob* mob = m_mob08;
    if (IsMobRemote(mob) != 0 && MobVal273C(mob) == 1) {
        return;
    }

    if (MobCheckTransformReset(m_mob08, -1.0f) != 0) {
        MobRevertTransform(m_mob08);
    }

    if (MobGetGuardMoveMode(m_mob08) == 0xb) {
        m_deferredPlay28 = 1;
        return;
    }

    m_deferredPlay28 = 0;
    int bacId = SelectDamageBacId();
    MobPlayAction(m_mob08, bacId);
}

// 0x1401286e0
int MobShareStateDamage::OnUpdate(float /*dt*/) {
    Mob* mob = m_mob08;
    if (IsMobRemote(mob) == 0 || MobVal273C(mob) != 1) {
        if (m_deferredPlay28 != 0 && MobGetGuardMoveMode(m_mob08) != 0xb) {
            m_deferredPlay28 = 0;
            int bacId = SelectDamageBacId();
            MobPlayAction(m_mob08, bacId);
        }

        int cancelState = CheckCancelTransition();
        if (cancelState != 0) {
            return cancelState;
        }

        if (GetMobAction()->IsCurrentAnimFinished() != 0) {
            return CheckMovementOrIdle(0, 0);
        }
        if (m_deferredPlay28 != 0) {
            return CheckMovementOrIdle(0, 0);
        }
    }

    return 0;
}

// 0x140128780
int MobShareStateDamage::SelectDamageBacId() {
    int candidates[128];
    int count = 0;
    uint32_t flags = MobPendingDamageFlags1DF8(m_mob08);
    int allowLight = AdjustDamageReactionFlags(&flags, m_mob08, 0);

    // Zone 0: High (bit 0)
    if ((flags & 0x01u) != 0) {
        if ((flags & 0x08u) != 0) {
            if (allowLight != 0) candidates[count++] = 0x6f;
            if ((flags & 0x80u) != 0) candidates[count++] = 0x6d;
            if ((flags & 0x100u) != 0) candidates[count++] = 0x71;
            if ((flags & 0x200u) != 0) candidates[count++] = 0x73;
        }
        if ((flags & 0x10u) != 0) {
            if (allowLight != 0) candidates[count++] = 0x77;
            if ((flags & 0x80u) != 0) candidates[count++] = 0x75;
            if ((flags & 0x100u) != 0) candidates[count++] = 0x79;
            if ((flags & 0x200u) != 0) candidates[count++] = 0x7b;
        }
        if ((flags & 0x20u) != 0) {
            if (allowLight != 0) candidates[count++] = 0xec;
            if ((flags & 0x80u) != 0) candidates[count++] = 0xea;
            if ((flags & 0x100u) != 0) candidates[count++] = 0xee;
            if ((flags & 0x200u) != 0) candidates[count++] = 0xf0;
        }
    }

    // Zone 1: Mid / Torso (bit 1)
    if ((flags & 0x02u) != 0) {
        if ((flags & 0x08u) != 0) {
            if (allowLight != 0) candidates[count++] = 0x5f;
            if ((flags & 0x80u) != 0) candidates[count++] = 0x5d;
            if ((flags & 0x100u) != 0) candidates[count++] = 0x61;
            if ((flags & 0x200u) != 0) candidates[count++] = 0x63;
        }
        if ((flags & 0x10u) != 0) {
            if (allowLight != 0) candidates[count++] = 0x67;
            if ((flags & 0x80u) != 0) candidates[count++] = 0x65;
            if ((flags & 0x100u) != 0) candidates[count++] = 0x69;
            if ((flags & 0x200u) != 0) candidates[count++] = 0x6b;
        }
        if ((flags & 0x20u) != 0) {
            if (allowLight != 0) candidates[count++] = 0xe4;
            if ((flags & 0x80u) != 0) candidates[count++] = 0xe2;
            if ((flags & 0x100u) != 0) candidates[count++] = 0xe6;
            if ((flags & 0x200u) != 0) candidates[count++] = 0xe8;
        }
    }

    // Zone 2: Low (bit 2)
    if ((flags & 0x04u) != 0) {
        if ((flags & 0x08u) != 0) {
            if (allowLight != 0) candidates[count++] = 0x7f;
            if ((flags & 0x80u) != 0) candidates[count++] = 0x7d;
            if ((flags & 0x100u) != 0) candidates[count++] = 0x81;
            if ((flags & 0x200u) != 0) candidates[count++] = 0x83;
        }
        if ((flags & 0x10u) != 0) {
            if (allowLight != 0) candidates[count++] = 0x87;
            if ((flags & 0x80u) != 0) candidates[count++] = 0x85;
            if ((flags & 0x100u) != 0) candidates[count++] = 0x89;
            if ((flags & 0x200u) != 0) candidates[count++] = 0x8b;
        }
        if ((flags & 0x20u) != 0) {
            if (allowLight != 0) candidates[count++] = 0xf4;
            if ((flags & 0x80u) != 0) candidates[count++] = 0xf2;
            if ((flags & 0x100u) != 0) candidates[count++] = 0xf6;
            if ((flags & 0x200u) != 0) candidates[count++] = 0xf8;
        }
    }

    if (static_cast<unsigned int>(count) >= 128u) {
        count = 127;
    }

    int bacId;
    if (count > 0) {
        int air = ((MobFlags54(m_mob08) & 0x30u) != 0) ? 1 : 0;
        bacId = candidates[MobRandomPtr(m_mob08)->GetInt() % static_cast<unsigned int>(count)] + air;
    } else {
        int air = ((MobFlags54(m_mob08) & 0x30u) != 0) ? 1 : 0;
        bacId = kFallbackDamageBacIds[MobRandomPtr(m_mob08)->GetInt() %
                                      (sizeof(kFallbackDamageBacIds) / sizeof(kFallbackDamageBacIds[0]))] +
                air;
    }
    return bacId;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
