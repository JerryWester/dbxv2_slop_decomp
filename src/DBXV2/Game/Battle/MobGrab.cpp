#include "Game/Battle/MobGrab.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"
#include "Game/Common/FrameTiming.h"
#include <cmath>
#include <cstring>

// Views of what this unit reads.
struct MobGrabBattle {
    int sub_140156120(XG::Game::Battle::Mob* mob);  // the fight stands still for this fighter
};
extern MobGrabBattle* dat_1415681c0;
extern int dat_14157f998;  // the action that goes with the own animations (GUESS)

int sub_140120bd0(XG::Game::Battle::Mob* mob);  // takes part in a grab
void sub_140140210(void* physics, int collides);
int sub_140143d10(void* body, const XG::Eva::EmVector* from, const XG::Eva::EmVector* to, int layers, XG::Eva::EmVector* pos,
                  XG::Eva::EmVector* normal, float* fraction);  // something is in the way

namespace XG {
namespace Game {
namespace Battle {

namespace {

enum { kStateAttacking = 0x33, kStateHeld = 0x34 };

}  // namespace

__forceinline void MobGrab::ClearHolds() {
    m_holds50[0].m_active00 = 0;
    m_holds50[0].m_attackerBone04 = 0;
    m_holds50[0].m_victimBone08 = 0;
    m_holds50[0].m_offset10 = Eva::EmMathConst::vZero;
    m_holds50[0].m_flags20 = 0;
    m_holds50[1].m_active00 = 0;
    m_holds50[1].m_attackerBone04 = 0;
    m_holds50[1].m_victimBone08 = 0;
    m_holds50[1].m_offset10 = Eva::EmMathConst::vZero;
    m_holds50[1].m_flags20 = 0;
}

__forceinline void MobGrab::ClearStep() {
    m_nextActionb0 = -1;
    m_endStateb4 = 0;
    m_stepFlagsb8 = 0;
    m_blendFromc0 = Eva::EmMathConst::vW;
    m_blendd0 = 0.0f;
}

__forceinline void MobGrab::ClearInline() {
    m_owner00 = nullptr;
    m_value08 = 0;
    std::memset(&m_plan10, 0, sizeof(m_plan10));
    ClearHolds();
    ClearStep();
    m_stunFramesd4 = -1.0f;
    m_applyStund8 = 0;
    m_byWalldc = 0;
    m_usesSentPose0 = 0;
    m_hasSentPose4 = 0;
    m_sentPosf0 = Eva::EmMathConst::vW;
}

MobGrab::MobGrab() { ClearInline(); }

int MobGrab::IsNotAttacking() { return m_owner00->m_sub11d0.m_state3f0 != kStateAttacking ? 1 : 0; }

int MobGrab::IsNotHeld() { return m_owner00->m_sub11d0.m_state3f0 != kStateHeld ? 1 : 0; }

void MobGrab::DropHolds() {
    if (m_owner00->m_sub11d0.m_state3f0 != kStateHeld) {
        return;
    }
    if (m_holds50[0].m_active00 != 0 && m_plan10.m_attackers00[0] != nullptr &&
        m_plan10.m_attackers00[0]->m_sub_a10.m_holds50[0].m_active00 == 0) {
        m_holds50[0].m_active00 = 0;
        m_owner00->m_flags54 &= ~0x40;
    }
    if (m_holds50[1].m_active00 != 0 && m_plan10.m_attackers00[1] != nullptr &&
        m_plan10.m_attackers00[1]->m_sub_a10.m_holds50[1].m_active00 == 0) {
        m_holds50[1].m_active00 = 0;
        m_owner00->m_flags54 &= ~0x40;
    }
}

void MobGrab::Stop() {
    if (!sub_140120bd0(m_owner00)) {
        return;
    }
    if (m_owner00->m_owned4e0 != nullptr) {
        sub_140140210(m_owner00->m_owned4e0, 1);
    }
    if (m_owner00->m_sub11d0.m_state3f0 != kStateAttacking) {
        m_owner00->m_body4d8->vf86(-1);
        m_owner00->m_sub11d0.m_borrowedSet0a0 = nullptr;
    }
    m_stunFramesd4 = -1.0f;
    m_applyStund8 = 0;
}

Eva::EmVector MobGrab::GetSentPos() {
    if (m_hasSentPose4 != 0) {
        return m_sentPosf0;
    }
    return Eva::EmMathConst::vW;
}

void MobGrab::StartAttack(const MobGrabPlan* plan) {
    if (m_owner00->m_sub11d0.m_state3f0 == kStateAttacking) {
        return;
    }
    m_plan10 = *plan;
    m_owner00->ChangeState(kStateAttacking);
    for (int i = 0; i < 2; ++i) {
        Mob* victim = plan->m_victims10[i];
        if (victim == nullptr) {
            continue;
        }
        MobState4E8* state = m_owner00->m_state4e8;
        if (state != nullptr) {
            int slot = (*reinterpret_cast<const unsigned int*>(reinterpret_cast<const unsigned char*>(state) + 0xea0) >> 8) & 0xf;
            victim->SetHitSkill(m_owner00, slot != 0 ? slot - 1 : -1);
        }
    }
    m_owner00->ClearForcedState();
}

void MobGrab::StartHeld(const MobGrabPlan* plan) {
    if (m_owner00->m_sub11d0.m_state3f0 == kStateHeld) {
        return;
    }
    m_plan10 = *plan;
    m_owner00->ChangeState(kStateHeld);
    m_owner00->ClearForcedState();
    m_owner00->GetActionMapper()->OnGrabbed(m_owner00, plan);
}

int MobGrab::Update() {
    unsigned int flags = m_stepFlagsb8;
    if ((flags & (kEndVictimLanded | kEndLanded | kEndAction)) == 0) {
        flags |= kEndAction;
    }
    if ((flags & kEndAction) != 0 && reinterpret_cast<MobAction*>(&m_owner00->m_sub11d0)->IsCurrentAnimFinished()) {
        return kEndAction;
    }
    if ((flags & kEndLanded) != 0 && m_owner00->CheckGroundContact(0) && m_owner00->Timer1e38(3) <= 0.0f) {
        return kEndLanded;
    }
    if ((flags & kEndVictimLanded) != 0) {
        for (__int64 i = 0; i < 2; ++i) {
            Mob* mob = m_plan10.m_attackers00[i];
            if (mob != nullptr && mob->m_sub11d0.m_state3f0 == kStateAttacking && mob->CheckGroundContact(0) &&
                mob->Timer1e38(3) <= 0.0f) {
                return kEndVictimLanded;
            }
        }
        for (__int64 i = 0; i < 2; ++i) {
            Mob* mob = m_plan10.m_victims10[i];
            if (mob != nullptr && mob->m_sub11d0.m_state3f0 == kStateHeld && mob->CheckGroundContact(0) &&
                mob->Timer1e38(3) <= 0.0f) {
                return kEndVictimLanded;
            }
        }
    }
    return 0;
}

int MobGrab::HasSentPos() { return sub_140120bd0(m_owner00) && m_hasSentPose4 != 0 && m_usesSentPose0 != 0 ? 1 : 0; }

void MobGrab::ClearSentPos() {
    m_hasSentPose4 = 0;
    m_sentPosf0 = Eva::EmMathConst::vW;
}

void MobGrab::Reset() {
    m_value08 = 0;
    if (m_owner00->m_sub11d0.m_state3f0 != kStateHeld) {
        ClearHolds();
    }
    ClearStep();
    m_byWalldc = 0;
    m_usesSentPose0 = 0;
    m_hasSentPose4 = 0;
    m_sentPosf0 = Eva::EmMathConst::vW;
}

void MobGrab::ResetPlan() {
    std::memset(&m_plan10, 0, sizeof(m_plan10));
    m_value08 = 0;
    if (m_owner00->m_sub11d0.m_state3f0 != kStateHeld) {
        ClearHolds();
    }
    ClearStep();
    m_byWalldc = 0;
    m_usesSentPose0 = 0;
    m_hasSentPose4 = 0;
    m_sentPosf0 = Eva::EmMathConst::vW;
}

void MobGrab::Forget(Mob* mob) {
    if (m_owner00 == mob) {
        m_owner00 = nullptr;
    }
    for (int i = 0; i < 2; ++i) {
        if (m_plan10.m_attackers00[i] == mob) {
            m_plan10.m_attackers00[i] = nullptr;
        }
    }
    for (int i = 0; i < 2; ++i) {
        if (m_plan10.m_victims10[i] == mob) {
            m_plan10.m_victims10[i] = nullptr;
        }
    }
}

void MobGrab::Clear() { ClearInline(); }

__forceinline void MobGrab::SetHoldInline(int index, unsigned short attackerBone, unsigned short victimBone, const Eva::EmVector* offset,
                                          int flags) {
    MobGrabHold* hold = &m_holds50[index];
    hold->m_attackerBone04 = attackerBone;
    hold->m_victimBone08 = victimBone;
    hold->m_active00 = 1;
    if (offset != nullptr) {
        hold->m_offset10 = *offset;
    } else {
        hold->m_offset10 = Eva::EmMathConst::vZero;
    }
    hold->m_flags20 = flags;
    if ((flags & MobGrabHold::kKeepPitch) == 0) {
        m_owner00->SetPitch(0.0f, 0);
    }
}

void MobGrab::SetHold(int index, unsigned short attackerBone, unsigned short victimBone, const Eva::EmVector* offset, int flags) {
    SetHoldInline(index, attackerBone, victimBone, offset, flags);
}

void MobGrab::SetSentPos(const Eva::EmVector* pos) {
    m_sentPosf0 = *pos;
    m_hasSentPose4 = 1;
}

void MobGrab::SetUsesSentPos(unsigned char value) { m_usesSentPose0 = value; }

// Starts the linked action of this side. The held fighter first gets to the same footing as the attacker.
void MobGrab::Start() {
    if (!sub_140120bd0(m_owner00)) {
        return;
    }
    if (m_owner00->m_owned4e0 != nullptr) {
        sub_140140210(m_owner00->m_owned4e0, 0);
    }
    if (m_owner00->m_sub11d0.m_state3f0 == kStateAttacking) {
        m_owner00->PlayAction(m_plan10.m_attackerAction20);
        if (m_plan10.m_attackerAction20 == 600) {
            Eva::EmVector from = m_owner00->GetCenterPos();
            Eva::EmVector to;
            to.v = _mm_add_ps(from.v, _mm_mul_ps(_mm_set1_ps(1.5f), m_owner00->GetDir1cd0().v));
            float fraction = 0.0f;
            Eva::EmVector normal = Eva::EmMathConst::vW;
            PhysVarChar* physics = m_owner00->m_owned4e0;
            if (physics != nullptr && sub_140143d10(physics->GetBody(), &from, &to, 0x1f, nullptr, &normal, &fraction)) {
                m_byWalldc = 1;
            }
        }
    } else {
        Mob* attacker = m_plan10.m_attackers00[0];
        if (attacker == nullptr) {
            return;
        }
        switch (m_owner00->m_mode40) {
        case 0:
        case 3: {
            int airborne = (attacker->m_flags54 & 0x30) != 0 ? 1 : 0;
            if (airborne != ((m_owner00->m_flags54 & 0x30) != 0 ? 1 : 0)) {
                Eva::EmVector pos = m_owner00->m_pos1a70;
                pos.y = airborne ? pos.y + m_owner00->m_stats0b0.m_centerHeight24c : pos.y - m_owner00->m_stats0b0.m_centerHeight24c;
                m_owner00->m_pos1a70 = pos;
                m_owner00->m_pos1a70.w = 1.0f;
                m_owner00->SetAirborneOrGrounded((attacker->m_flags54 & 0x30) != 0 ? 1 : 0);
            }
            m_owner00->TurnToRoot(0);
            m_owner00->SetDir(&attacker->GetDir1cd0(), 1);
            m_owner00->m_body4d8->vf86(attacker->m_index44);
            m_owner00->m_sub11d0.m_borrowedSet0a0 = attacker->m_sub11d0.m_currentSet0b0;
            m_owner00->m_sub11d0.m_borrowedBase0a8 = reinterpret_cast<MobAction*>(&attacker->m_sub11d0)->GetCurrentBacBaseId();
            break;
        }
        case 1:
            m_owner00->m_body4d8->vf86(-1);
            m_owner00->m_sub11d0.m_borrowedSet0a0 = m_owner00->m_sub11d0.m_common28[4];
            m_owner00->m_sub11d0.m_borrowedBase0a8 = dat_14157f998;
            break;
        }
        int index = 0;
        if (m_owner00->m_sub11d0.m_state3f0 == kStateHeld) {
            for (; index < 2; ++index) {
                if (m_plan10.m_victims10[index] == m_owner00) {
                    break;
                }
            }
            if (index == 2) {
                index = 0;
            }
        }
        m_owner00->PlayAction(m_plan10.m_victimActions28[index]);
    }
    m_stunFramesd4 = -1.0f;
    m_applyStund8 = 0;
}

// Rotation by the three angles, roll first.
__forceinline void MobGrabRotation(Eva::EmMatrix* out, float pitch, float yaw, float roll) {
    float sp = std::sin(pitch);
    float cp = std::cos(pitch);
    float sy = std::sin(yaw);
    float cy = std::cos(yaw);
    float sr = std::sin(roll);
    float cr = std::cos(roll);
    out->m[0][0] = sy * sp * sr + cr * cy;
    out->m[0][1] = sr * cp;
    out->m[0][2] = sr * sp * cy - cr * sy;
    out->m[1][0] = cr * sp * sy - sr * cy;
    out->m[1][1] = cr * cp;
    out->m[1][2] = cy * sp * cr + sr * sy;
    out->m[2][0] = sy * cp;
    out->m[2][1] = -sp;
    out->m[2][2] = cy * cp;
}

// Moves one fighter so that its bone stays on the bone of the other. Runs on the attacker.
void MobGrab::MoveTogether() {
    if (dat_1415681c0->sub_140156120(m_owner00) || m_owner00->m_sub11d0.m_state3f0 != kStateAttacking) {
        return;
    }
    for (int i = 0; i < 2; ++i) {
        MobGrabHold& hold = m_holds50[i];
        Mob* victim = m_plan10.m_victims10[i];
        if (victim == nullptr || victim->m_sub11d0.m_state3f0 != kStateHeld || hold.m_active00 == 0) {
            continue;
        }
        victim->m_sub_a10.SetHoldInline(i, static_cast<unsigned short>(hold.m_attackerBone04), static_cast<unsigned short>(hold.m_victimBone08),
                                        &hold.m_offset10, hold.m_flags20);
        switch (victim->m_mode40) {
        case 0:
        case 3: {
            MobBody* ownBody = m_owner00->m_body4d8;
            MobBody* victimBody;
            if (ownBody == nullptr || (victimBody = victim->m_body4d8) == nullptr) {
                break;
            }
            int blends = 1;
            int ownLeads = (hold.m_flags20 & MobGrabHold::kVictimLeads) == 0 ? 1 : 0;
            if ((hold.m_flags20 & (MobGrabHold::kByReach | MobGrabHold::kByReachSmooth)) != 0) {
                float own = ownBody->vf97();
                float other = victimBody->vf97();
                if ((hold.m_flags20 & MobGrabHold::kByReachSmooth) != 0) {
                    ownLeads = own >= other ? 1 : 0;
                }
                if ((hold.m_flags20 & MobGrabHold::kByReach) != 0) {
                    ownLeads = own >= other ? 1 : 0;
                    blends = 0;
                }
            } else if ((hold.m_flags20 & (MobGrabHold::kByHeight | MobGrabHold::kByHeightSmooth)) != 0) {
                float own = ownBody->vf98();
                float other = victimBody->vf98();
                if ((hold.m_flags20 & MobGrabHold::kByHeightSmooth) != 0) {
                    ownLeads = own >= other ? 1 : 0;
                }
                if ((hold.m_flags20 & MobGrabHold::kByHeight) != 0) {
                    ownLeads = own >= other ? 1 : 0;
                    blends = 0;
                }
            }
            if ((hold.m_flags20 & MobGrabHold::kNoBlend) != 0) {
                blends = 0;
            }
            if (m_byWalldc != 0) {
                ownLeads = 0;
            }
            Mob* leader;
            Mob* moved;
            MobBody* leaderBody;
            MobBody* movedBody;
            int leaderBone;
            int movedBone;
            if (ownLeads != 0) {
                leader = m_owner00;
                moved = victim;
                leaderBody = ownBody;
                movedBody = victimBody;
                leaderBone = hold.m_attackerBone04;
                movedBone = hold.m_victimBone08;
            } else {
                leader = victim;
                moved = m_owner00;
                leaderBody = victimBody;
                movedBody = ownBody;
                leaderBone = hold.m_victimBone08;
                movedBone = hold.m_attackerBone04;
            }
            if (leader == nullptr || moved == nullptr) {
                break;
            }
            Eva::EmVector pos = Eva::EmMathConst::vZero;
            Eva::EmVector bone = Eva::EmMathConst::vZero;
            leaderBody->vf66(&pos, leaderBone);
            movedBody->vf66(&bone, movedBone);
            pos = pos + (moved->m_pos1a70 - bone);
            Eva::EmVector offset = hold.m_offset10;
            Eva::EmMatrix basis;
            if ((hold.m_flags20 & MobGrabHold::kTurnByMotion) != 0) {
                basis = Eva::EmMathConst::mIdentity;
                MobGrabRotation(&basis, leader->m_motion1cb0[2], leader->m_motion1cb0[0], leader->m_motion1cb0[4]);
            } else {
                leaderBody->vf72(basis, leaderBone);
            }
            pos.v = _mm_add_ps(pos.v, _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(offset.x), basis.r[0]),
                                                            _mm_mul_ps(_mm_set1_ps(offset.y), basis.r[1])),
                                                 _mm_mul_ps(_mm_set1_ps(offset.z), basis.r[2])));
            if (blends != 0) {
                float rate = m_blendd0;
                if (rate == 0.0f) {
                    m_blendFromc0 = moved->m_pos1a70;
                }
                if ((moved->m_flags54 & 0x30) != 0) {
                    m_blendd0 = 1.0f;
                    rate = 1.0f;
                }
                pos.v = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(pos.v, m_blendFromc0.v), _mm_set1_ps(rate)), m_blendFromc0.v);
                float next = Common::GetFrameDelta() * 8.0f + m_blendd0;
                m_blendd0 = next < 0.0f ? 0.0f : (next < 1.0f ? next : 1.0f);
            }
            moved->m_flags54 |= 0x40;
            moved->m_previousPos1a80 = moved->m_pos1a70;
            moved->m_pos1a70 = pos;
            moved->m_pos1a70.w = 1.0f;
            moved->PlaceBody();
            if ((hold.m_flags20 & MobGrabHold::kStopAtWall) != 0) {
                PhysVarChar* physics = moved->m_owned4e0;
                if (physics != nullptr) {
                    Eva::EmVector from = physics->GetPos();
                    from.y += 0.1f;
                    Eva::EmVector to = pos;
                    Eva::EmVector hit = Eva::EmMathConst::vZero;
                    if (!sub_140143d10(physics->GetBody(), &from, &to, 0x1f, &hit, nullptr, nullptr)) {
                        physics->SetPos(to);
                    }
                }
            }
            break;
        }
        case 1: {
            // A giant stays where it is: the attacker moves to its bone.
            Eva::EmVector pos;
            victim->m_body4d8->vf66(&pos, hold.m_victimBone08);
            Eva::EmVector bone;
            m_owner00->m_body4d8->vf66(&bone, hold.m_attackerBone04);
            pos = pos + (m_owner00->m_pos1a70 - bone);
            m_owner00->m_previousPos1a80 = m_owner00->m_pos1a70;
            m_owner00->m_pos1a70 = pos;
            m_owner00->m_pos1a70.w = 1.0f;
            m_owner00->m_flags54 |= 0x40;
            m_owner00->PlaceBody();
            m_owner00->SetDir(&victim->GetDir1cd0(), 0);
            break;
        }
        }
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
