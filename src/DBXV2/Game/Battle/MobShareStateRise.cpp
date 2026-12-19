#include "Game/Battle/MobShareStateRise.h"
#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

extern "C" {
extern const float g_riseHoverAlt140f6e508;                  // 0x140f6e508 (1.0f)
int IsMobLocal(Mob* mob);                                    // 0x1400d0210
int IsMobRemote(Mob* mob);                                   // 0x1400d02d0
void MobSetAirborne(Mob* mob);                               // 0x1400da800
void MobPlayAction(Mob* mob, int bacId);                     // 0x1400c3be0
void MobSoundPlay(void* sndMgr, int ch, int seId, int mode); // 0x1401162c0
void MobSoundStop(void* sndMgr, int ch, int seId);           // 0x1401173e0
void MobGetPosition(Mob* mob, Eva::EmVector* outPos);        // 0x1400c96a0
float MobGetGroundHeight(Mob* mob);                          // 0x1400c8b40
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

inline int CmdVCallIsAscendHeld(Command* cmd) {
    typedef int (__fastcall *Fn)(Command*);
    void** vtbl = *reinterpret_cast<void***>(cmd);
    return reinterpret_cast<Fn>(vtbl[0x78 / 8])(cmd);
}

}  // namespace

// 0x140131dc0
void MobShareStateRise::OnExit() {
    void* snd = MobSoundMgr9D8(m_mob08);
    MobSoundStop(snd, 0, 0x58);
    MobSoundPlay(snd, 0, 0x5b, 0);
}

// 0x140131e00
void MobShareStateRise::OnEnter() {
    MobStateShareBase::OnEnter();
    Mob* mob = m_mob08;
    if (IsMobRemote(mob) != 0 && MobVal273C(mob) == 1) {
        return;
    }
    MobSetAirborne(m_mob08);
    MobPlayAction(m_mob08, 0x15);
    MobSoundPlay(MobSoundMgr9D8(m_mob08), 0, 0x57, 2);
}

// 0x140131e70
int MobShareStateRise::OnUpdate(float dt) {
    (void)dt;
    Mob* mob = m_mob08;
    if (IsMobRemote(mob) != 0 && MobVal273C(mob) == 1) {
        return 0;
    }

    int cancel = CheckCancelTransition();
    if (cancel != 0) {
        return cancel;
    }

    if (CanEnterFall() != 0) {
        return MOB_STATE_FALL;
    }

    if (IsMobLocal(m_mob08) != 0) {
        float alt;
        {
            Mob* m = m_mob08;
            Eva::EmVector pos;
            MobGetPosition(m, &pos);
            alt = pos.y - MobGetGroundHeight(m);
        }
        if (alt < g_riseHoverAlt140f6e508 - 0.25f || alt >= g_riseHoverAlt140f6e508 + 0.25f) {
            if (CmdVCallIsAscendHeld(MobCommand(m_mob08)) == 0) {
                return CheckMovementOrIdle(0, 0);
            }
        }
        if (IsStickTiltedRun() != 0) {
            return MOB_STATE_RUN;
        }
    }

    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
