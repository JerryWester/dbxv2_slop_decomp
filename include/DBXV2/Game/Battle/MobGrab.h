#pragma once
#include "Eva/EmMath.h"

namespace XG {
namespace Game {
namespace Battle {

class Mob;

// Who grabs whom and with which linked actions (GUESS: names).
struct MobGrabPlan {
    Mob* m_attackers00[2];
    Mob* m_victims10[2];
    int m_attackerAction20;
    int m_value24;
    int m_victimActions28[2];  // by place in m_victims10
    unsigned short m_kind30;
    unsigned char m_pad32[0x06];
};
static_assert(sizeof(MobGrabPlan) == 0x38, "MobGrabPlan size");

// Keeps a bone of one fighter on a bone of the other (GUESS: names).
struct MobGrabHold {
    // Bits of m_flags20. A fighter is moved by the hold, or moves the other: the attacker leads unless
    // kVictimLeads is set or one of the comparisons of size says otherwise.
    enum Flags {
        kNoBlend = 0x400,          // goes to the place at once
        kKeepPitch = 0x1000,
        kByReach = 0x2000,         // the one that reaches farther leads, without a blend
        kByReachSmooth = 0x4000,
        kByHeight = 0x10000,       // the taller one leads, without a blend
        kByHeightSmooth = 0x20000,
        kVictimLeads = 0x40000,
        kStopAtWall = 0x80000,
        kTurnByMotion = 0x100000,  // the offset turns with the fighter, not with its bone
    };
    int m_active00;
    int m_attackerBone04;
    int m_victimBone08;
    unsigned char m_pad0c[0x04];
    Eva::EmVector m_offset10;
    int m_flags20;
    unsigned char m_pad24[0x0c];
};
static_assert(sizeof(MobGrabHold) == 0x30, "MobGrabHold size");

// The grab a fighter takes part in: Mob +0xa10 (GUESS: names).
class MobGrab {
public:
    // How the current step ends, and the results of Update.
    enum End { kEndVictimLanded = 0x80, kEndLanded = 0x100, kEndAction = 0x200 };

    MobGrab();                              // 0x14010d2d0
    ~MobGrab();                             // 0x14001f580, shared with other empty destructors
    int IsNotAttacking();                   // 0x14010d3b0
    int IsNotHeld();                        // 0x14010d3c0
    void DropHolds();                       // 0x14010d3d0, the ones that the attacker gave up
    void Stop();                            // 0x14010d430
    Eva::EmVector GetSentPos();             // 0x14010d4b0
    void StartAttack(const MobGrabPlan* plan);  // 0x14010d4e0
    void StartHeld(const MobGrabPlan* plan);    // 0x14010d5a0
    int Update();                           // 0x14010d620, 0 while the step goes on
    int HasSentPos();                       // 0x14010d760
    void ClearSentPos();                    // 0x14010d7a0
    void Reset();                           // 0x14010d7c0
    void ResetPlan();                       // 0x14010d880
    void Forget(Mob* mob);                  // 0x14010d950
    void Clear();                           // 0x14010d990
    void SetHold(int index, unsigned short attackerBone, unsigned short victimBone, const Eva::EmVector* offset, int flags);  // 0x14010da60
    void SetSentPos(const Eva::EmVector* pos);  // 0x14010dad0
    void SetUsesSentPos(unsigned char value);   // 0x14010daf0
    void Start();                           // 0x14010db00
    void MoveTogether();                    // 0x14010ddc0

private:
    void ClearHolds();
    void ClearStep();
    void ClearInline();
    void SetHoldInline(int index, unsigned short attackerBone, unsigned short victimBone, const Eva::EmVector* offset, int flags);

public:
    Mob* m_owner00;
    int m_value08;
    unsigned char m_pad0c[0x04];
    MobGrabPlan m_plan10;     // +0x10 (Mob +0xa20)
    unsigned char m_pad48[0x08];
    MobGrabHold m_holds50[2];  // +0x50 (Mob +0xa60)
    int m_nextActionb0;       // -1 for none
    int m_endStateb4;
    unsigned int m_stepFlagsb8;
    unsigned char m_padbc[0x04];
    Eva::EmVector m_blendFromc0;
    float m_blendd0;          // 0 to 1
    float m_stunFramesd4;     // -1 for none
    int m_applyStund8;
    int m_byWalldc;           // a wall is in front, so that the victim leads
    int m_usesSentPose0;
    int m_hasSentPose4;
    unsigned char m_pade8[0x08];
    Eva::EmVector m_sentPosf0;  // from the machine of the other player
};
static_assert(sizeof(MobGrab) == 0x100, "MobGrab size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
