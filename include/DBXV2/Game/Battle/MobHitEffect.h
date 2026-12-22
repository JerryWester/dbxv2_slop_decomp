#pragma once
#include "Game/Battle/MobVfxParam.h"

namespace XG {
namespace Game {
namespace Battle {

class Mob;

// The effects of the hits of one fighter, one for each kind of status, so that they can be stopped or played
// again (GUESS: names).
struct MobHitEffects {
    enum { kCount = 0x23 };
    struct Entry {
        MobVfxParam m_param00;
        int m_place80;    // -1 for none
        int m_bone84;
        int m_shared88;   // played again for the whole fighter
        int m_started8c;
    };

    MobHitEffects();                       // sub_1400bec20
    ~MobHitEffects();                      // folded, 0x14001f580
    void Stop(int status);                 // 0x14010b1f0
    int IsShared(int status) const;        // 0x14010b280
    int IsStarted(int status) const;       // 0x14010b2c0
    void Keep(int status, const MobVfxParam& param, int place, int bone);  // 0x14010b320
    void PlayAgain(int status);            // 0x14010b3c0

    Entry m_entries0000[kCount];
};
static_assert(sizeof(MobHitEffects) == 0x13b0, "MobHitEffects size");

// The surface of the water a fighter is in, or flies over (GUESS: names). Times are in frames, 16.16.
struct MobWaterSurface {
    MobWaterSurface();
    void Reset();                               // 0x14010b300
    void Update(Mob* mob, const int& step);     // 0x14010b5d0
    void PlayRipple(Mob* mob);                  // 0x14010b960

    float m_height00;        // +0x00 (Mob +0x1cf0), used as the floor while m_in is set
    union {
        unsigned int m_flags04;  // +0x04 (Mob +0x1cf4)
        struct {
            unsigned int m_always : 1;  // in the water, wherever the fighter is
            unsigned int m_in : 1;
            unsigned int m_topUnder : 1;
            unsigned int m_bottomUnder : 1;
            unsigned int m_centerUnder : 1;
        };
    };
    int m_splashTime08;      // since the last splash
    int m_idleTime0c;        // since the last ripple
    int m_moveTime10;        // since the last ripple of a fighter that moves
};

// An effect that plays at bone 2 of a fighter again and again (GUESS: names).
struct MobRepeatedEffect {
    void Reset();                               // 0x14010b2f0
    void Set(int on, int effect, int frames);   // 0x14010b3a0
    void Update(Mob* mob, const int& step);     // 0x14010b430

    int m_on00;
    int m_effect04;
    int m_frames08;  // from one to the next, only 16 bits count
    int m_time0c;    // 16.16
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
