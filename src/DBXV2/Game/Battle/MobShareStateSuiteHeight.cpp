#include "Game/Battle/MobShareStateSuiteHeight.h"

#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

const int BAC_RISE = 0x15;
const int BAC_DESCEND = 0x17;
const int SE_RISE = 0x57;
const int SE_DESCEND = 0x58;
const int SE_LAND = 0x5b;

extern "C" {
int MobCheckGroundContact(Mob* mob, int arg);                 // 0x1400c3b30
void MobPlayAction(Mob* mob, int bacId);                      // 0x1400c3be0
float MobGetCeilingHeight(Mob* mob);                          // 0x1400c8530 (GUESS: name)
uint64_t MobGetStatusFlags(Mob* mob);                         // 0x1400c8b00
int MobGetGuardMoveMode(Mob* mob);                            // 0x1400c8bb0
int MobCheckHeight(Mob* mob, float minHeight);                // 0x1400d0030
int IsMobLocal(Mob* mob);                                     // 0x1400d0210
int IsMobRemote(Mob* mob);                                    // 0x1400d02d0
void MobSetGrounded(Mob* mob);                                // 0x1400d0ed0
void MobSetAirborne(Mob* mob);                                // 0x1400da800
void MobSetPitch(Mob* mob, float pitch, int flag);            // 0x1400e7950
void MobSoundPlay(void* sndMgr, int ch, int seId, int mode);  // 0x1401162c0
void MobSoundStop(void* sndMgr, int ch, int seId);            // 0x1401173e0
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(mob) + offset);
}
inline int IsRemoteControlled(Mob* mob) {
    return IsMobRemote(mob) != 0 && MobField<int>(mob, 0x273c) == 1;
}
inline float PosY(Mob* mob) {
    return MobField<float>(mob, 0x1a74);
}
inline Mob* LockTarget(Mob* mob) {
    int mode = MobField<int>(mob, 0x2134);
    if (mode >= 2) return nullptr;
    if (mode < 0) return nullptr;
    return MobField<Mob*>(mob, 0x2020);
}
// Less than 0.2 left between the top of the mob and the ceiling.
inline bool IsAtCeiling(Mob* mob) {
    if (mob == nullptr) {
        return false;
    }
    float height = MobField<float>(mob, 0x300) + 1.0f;
    float ceiling = MobGetCeilingHeight(mob);
    Eva::EmVector pos = mob->GetPos1a70();
    if (MobGetGuardMoveMode(mob) == 0xc) {
        height = 11.0f;
    }
    float top = (MobField<float>(mob, 0x300) > height ? MobField<float>(mob, 0x300) : height) + pos.y;
    if (ceiling - top < 0.2f) {
        return true;
    }
    return false;
}

}  // namespace

// 0x140137010
void MobShareStateSuiteHeight::OnExit() {
    int descending = m_descending28;
    void* sound = MobField<void*>(m_mob08, 0x9d8);
    MobSoundStop(sound, 0, SE_DESCEND);
    if (descending == 0) {
        MobSoundPlay(sound, 0, SE_LAND, 0);
    }
}

// 0x140137060
void MobShareStateSuiteHeight::OnEnter() {
    MobStateShareBase::OnEnter();
    if (IsRemoteControlled(m_mob08)) {
        return;
    }
    MobSetPitch(m_mob08, 0.0f, 0);
    m_descending28 = 1;
    Mob* target = LockTarget(m_mob08);
    if (target != nullptr) {
        if (m_mob08->GetPos1a70().y < target->GetPos1a70().y) m_descending28 = 0;
    }
    void* sound = MobField<void*>(m_mob08, 0x9d8);
    int se;
    if (m_descending28 != 0) {
        se = SE_DESCEND;
        MobPlayAction(m_mob08, BAC_DESCEND);
    } else {
        MobSetAirborne(m_mob08);
        se = SE_RISE;
        MobPlayAction(m_mob08, BAC_RISE);
    }
    MobSoundPlay(sound, 0, se, 2);
    MobField<float>(m_mob08, 0x12c8) = 1.5f;
}

// 0x140137140
int MobShareStateSuiteHeight::OnUpdate(float) {
    if (!IsRemoteControlled(m_mob08)) {
        int next = CheckCancelTransition();
        if (next != 0) {
            return next;
        }
    }
    if (IsMobLocal(m_mob08) != 0) {
        if (GetMobAction()->IsActionAnimFinished(4) != 0) {
            return MOB_STATE_SHOOTING_FW;
        }
        Mob* target = LockTarget(m_mob08);
        if (target != nullptr) {
            if (m_descending28 != 0) {
                if (m_mob08->GetPos1a70().y <= target->GetPos1a70().y) {
                    return MOB_STATE_SHOOTING_FW;
                }
            } else if (m_mob08->GetPos1a70().y >= target->GetPos1a70().y) {
                return MOB_STATE_SHOOTING_FW;
            }
        }
    }
    if (IsRemoteControlled(m_mob08)) {
        return 0;
    }
    if (m_descending28 != 0) {
        int floats = MobGetGuardMoveMode(m_mob08) == 0xb;
        float minHeight = floats ? 0.8f : 0.2f;
        if (GetMobAction()->m_actionIdB8 == BAC_DESCEND &&
            (MobCheckGroundContact(m_mob08, 0) != 0 || MobCheckHeight(m_mob08, minHeight) == 0)) {
            if ((MobGetStatusFlags(m_mob08) & 0x10) != 0 || floats) {
                return MOB_STATE_SHOOTING_FW;
            }
            MobSetGrounded(m_mob08);
            MobPlayAction(m_mob08, GetActionTableId(4, 0));
            MobSoundPlay(MobField<void*>(m_mob08, 0x9d8), 0, SE_LAND, 0);
        }
    } else if (IsAtCeiling(m_mob08)) {
        return CheckMovementOrIdle(0, 0);
    }
    return 0;
}

// Folds with the shared 0x140029c70.
void MobShareStateSuiteHeight::Reset() {
    m_descending28 = 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
