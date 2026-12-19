#include "Game/Battle/MobShareStateFall.h"
#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

extern "C" {
int IsMobLocal(Mob* mob);                                                    // 0x1400d0210
int IsMobRemote(Mob* mob);                                                   // 0x1400d02d0
void MobSetPitch(Mob* mob, float pitch, int flag);                           // 0x1400e7950
void MobPlayAction(Mob* mob, int bacId);                                     // 0x1400c3be0
void MobSoundPlay(void* sndMgr, int ch, int seId, int mode);                 // 0x1401162c0
int MobCheckGroundContact(Mob* mob, int arg);                                // 0x1400c3b30
int MobGetGuardMoveMode(Mob* mob);                                           // 0x1400c8bb0
uint64_t MobGetStatusFlags(Mob* mob);                                        // 0x1400c8b00
void MobSetGrounded(Mob* mob);                                               // 0x1400d0ed0
int MobStateSelectLandingBac(MobStateShareBase* state, int table, int arg);  // 0x14011c230
}

inline Command* MobCommand(Mob* mob) {
    return *reinterpret_cast<Command**>(reinterpret_cast<uint8_t*>(mob) + 0x4e8);
}
inline void* MobSoundMgr9D8(Mob* mob) {
    return *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(mob) + 0x9d8);
}
inline int MobVal273C(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x273c);
}

inline int CmdVCallIsDescendHeld(Command* cmd) {
    typedef int (__fastcall *Fn)(Command*);
    void** vtbl = *reinterpret_cast<void***>(cmd);
    return reinterpret_cast<Fn>(vtbl[0x88 / 8])(cmd);
}

}  // namespace

// 0x14012b780
void MobShareStateFall::OnEnter() {
    MobStateShareBase::OnEnter();
    Mob* mob = m_mob08;
    if (IsMobRemote(mob) != 0 && MobVal273C(mob) == 1) {
        return;
    }
    MobSetPitch(m_mob08, 0.0f, 0);
    MobPlayAction(m_mob08, 0x17);
    MobSoundPlay(MobSoundMgr9D8(m_mob08), 0, 0x58, 2);
}

// 0x14012b7f0
int MobShareStateFall::OnUpdate(float dt) {
    (void)dt;
    Mob* mob = m_mob08;
    if (IsMobRemote(mob) == 0 || MobVal273C(mob) != 1) {
        int cancel = CheckCancelTransition();
        if (cancel != 0) {
            return cancel;
        }
    }

    if (IsMobLocal(m_mob08) != 0) {
        if (CmdVCallIsDescendHeld(MobCommand(m_mob08)) == 0) {
            return CheckMovementOrIdle(0, 0);
        }
        if (IsStickTiltedRun() != 0) {
            return MOB_STATE_RUN;
        }
    }

    Mob* mob2 = m_mob08;
    if (IsMobRemote(mob2) == 0 || MobVal273C(mob2) != 1) {
        if (GetMobAction()->IsActionAnimFinished(4) != 0) {
            return CheckMovementOrIdle(0, 0);
        }
    }

    Mob* mob3 = m_mob08;
    if (IsMobRemote(mob3) == 0 || MobVal273C(mob3) != 1) {
        if (GetMobAction()->IsCurrentActionInTable(4) == 0 &&
            MobCheckGroundContact(m_mob08, 1) != 0) {
            if (MobGetGuardMoveMode(m_mob08) == 0x0b ||
                (MobGetStatusFlags(m_mob08) & 0x10u) != 0) {
                return MOB_STATE_SHOOTING_FW;
            }
            MobSetGrounded(m_mob08);
            int landBac = MobStateSelectLandingBac(this, 4, 0);
            MobPlayAction(m_mob08, landBac);
            MobSoundPlay(MobSoundMgr9D8(m_mob08), 0, 0x5b, 0);
        }
    }

    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
