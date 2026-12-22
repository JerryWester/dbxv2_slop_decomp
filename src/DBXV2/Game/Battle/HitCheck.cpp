#include "Game/Battle/HitCheck.h"
#include "Game/Battle/CombiCombinationData.h"
#include "Game/Battle/Core/MainSystem.h"
#include "Game/Battle/Hit.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/Shot/Manager.h"
#include <cstring>
#include <vector>

// Views of what this unit reads.
struct HitCheckTeam {
    int sub_1400928f0();  // the hits are settled on this machine alone (GUESS)
};
struct HitCheckBattleState {
    unsigned char m_pad00[0x34];
    int m_paused34;  // GUESS: name
};
struct HitCheckStage {
    unsigned char m_pad000[0x928];
    int m_area928;
};
struct HitCheckCombi {
    XG::Game::Battle::CombiDisconnectSnapshot* sub_1401074d0();
    int sub_1401088d0();
};
extern const int dat_14157f998[];  // first action id of each skill slot

XG::Game::Battle::Mob* sub_1402799e0(int index);  // null when it is not in the battle
void sub_1400d5500(void* grabs);
void sub_1400d54f0(void* hits);
int sub_140120520(XG::Game::Battle::Mob* mob);
int sub_140120650(int state);
int sub_1401205f0(XG::Game::Battle::Mob* mob);
int sub_14011f880(XG::Game::Battle::Mob* mob, int arg);  // guards (GUESS)

namespace XG {
namespace Game {
namespace Battle {

namespace {

enum { kMobs = 14, kStateClash = 0x41, kStateCombiStart = 0x46, kStateCombiJoin = 0x47 };

struct Grabs : MobGrabResult {
    Grabs() { Clear(); }
    void Clear() { sub_1400d5500(this); }
    MobNearestSearch* Search() { return reinterpret_cast<MobNearestSearch*>(this); }
};
struct Hits : MobHitResult {
    Hits() { sub_1400d54f0(this); }
    MobNearestSearch* Search() { return reinterpret_cast<MobNearestSearch*>(this); }
};
struct Reaction : MobHitReaction {
    Reaction() {
        m_state00 = 0;
        m_flags04 = 0;
        m_stop08 = 0.0f;
        m_stop0c = 0.0f;
        m_stop10 = 0.0f;
        m_shake14 = -1;
        m_shakeFrames16 = 0;
        m_record18 = nullptr;
    }
};
struct Report : MobHitReport {
    Report() {
        m_attacker00 = nullptr;
        m_target08 = nullptr;
        m_state10 = 0;
        m_flags14 = 0;
        m_damage18 = -1;
        m_stop1c = 0.0f;
        m_stop20 = 0.0f;
        m_stop24 = 0.0f;
        m_ki28 = 0.0f;
        m_shake2c = -1;
        m_shakeFrames2e = 0;
        m_value30 = -1;
        m_value34 = -1;
        m_value38 = 0;
        m_value3c = -1;
    }
};

// The one that is grabbed or grabs cannot take part in another grab.
__forceinline void RemoveFromGrabs(Grabs* grabs, Mob* mob) {
    for (int i = 0; i < kMobs; ++i) {
        grabs[i].m_others08[static_cast<unsigned int>(mob->GetIndex())] = nullptr;
    }
}

__forceinline HitCheckCombi* CombiOf(Mob* mob) { return reinterpret_cast<HitCheckCombi*>(&mob->GetCombiHudComponent()); }

__forceinline int FirstActionOf(int slot) { return slot != 0 ? dat_14157f998[slot] : 0; }

}  // namespace

int HitCheck::IsFromLinked(const Mob* mob, const MobHitRecord* record) {
    if (mob != nullptr && record != nullptr && (record->m_flags90 & 1) != 0) {
        const Mob* attacker = record->m_other48;
        if (attacker != nullptr && (attacker->m_flags54 & 0x400) != 0 && attacker->m_link1e20[0] == mob) {
            return 1;
        }
    }
    return 0;
}

void HitCheck::Run() {
    Core::MainSystem* battle = Core::MainSystem::GetInstancePtr();
    Hit* hit = Hit::GetInstancePtr();
    MobHitList* list = reinterpret_cast<MobHitList*>(hit);
    hit->ProcessReceivedNetHits();
    if (battle->m_state4a80 != nullptr && battle->m_state4a80->m_paused34 == 1) {
        return;
    }
    Core::MainSystemSub58* ko = &battle->m_sub58;
    if (ko != nullptr && ko->Func0431E0() != -1) {
        return;
    }

    // Grabs come first. Two fighters that grab each other both miss.
    Grabs grabs[kMobs];
    for (int i = 0; i < kMobs; ++i) {
        Mob* mob = battle->GetPlayer(static_cast<unsigned int>(i));
        if (mob != nullptr) {
            mob->vf71(list, &grabs[i]);
        }
    }
    for (int i = 0; i < kMobs; ++i) {
        if (battle->GetPlayer(static_cast<unsigned int>(i)) == nullptr) {
            continue;
        }
        for (int j = 0; j < kMobs; ++j) {
            Mob* attacker = grabs[i].m_others08[j];
            if (attacker != nullptr) {
                grabs[static_cast<unsigned int>(attacker->m_index44)].Clear();
            }
        }
    }
    int found = 0;
    for (int i = 0; i < kMobs; ++i) {
        Mob* mob = sub_1402799e0(i);
        if (mob == nullptr) {
            continue;
        }
        int index = mob->m_index44;
        grabs[index].m_nearest78 = nullptr;
        grabs[index].Search()->FindAiming();
        if (grabs[index].m_nearest78 != nullptr) {
            found = 1;
            RemoveFromGrabs(grabs, grabs[index].m_nearest78);
        }
    }
    if (found == 0) {
        std::vector<int> order = battle->GetPlayerOrder();
        for (unsigned int i = 0; i < order.size(); ++i) {
            int index = order[i];
            if (sub_1402799e0(index) == nullptr) {
                continue;
            }
            grabs[index].m_nearest78 = nullptr;
            grabs[index].Search()->Find();
            if (grabs[index].m_nearest78 != nullptr) {
                RemoveFromGrabs(grabs, grabs[index].m_nearest78);
            }
        }
    }

    int grabbed[kMobs] = {0};
    for (int i = 0; i < kMobs; ++i) {
        Mob* mob = battle->GetPlayer(static_cast<unsigned int>(i));
        if (mob == nullptr || mob->m_sub11d0.m_state3f0 == kStateClash) {
            continue;
        }
        Mob* attacker = grabs[i].m_nearest78;
        if (attacker == nullptr || mob == nullptr) {
            continue;
        }
        int by = attacker->m_index44;
        const MobGrabResult::Hit& grab = grabs[i].m_hits80[by];
        MobHitEntry entry = *grab.m_entry10;
        mob->Func0E2620(grab.m_record08, reinterpret_cast<unsigned __int64>(grab.m_data00), &entry, 10, grab.m_record08->m_part30, 0, 0, 0, 0);
        if (attacker->IsRemote()) {
            continue;
        }
        MobGrabPlan plan = {};
        plan.m_attackers00[0] = attacker;
        plan.m_victims10[0] = mob;
        const BcmEntry* command = static_cast<const BcmEntry*>(grab.m_data00);
        if (command == nullptr) {
            continue;
        }
        int slot = (*reinterpret_cast<const unsigned int*>(reinterpret_cast<const unsigned char*>(attacker->m_state4e8) + 0xea0) >> 8) & 0xf;
        int first = FirstActionOf(slot);
        plan.m_attackerAction20 = reinterpret_cast<const short*>(command)[0x13] + first;
        plan.m_victimActions28[0] = reinterpret_cast<const short*>(command)[0x14] + first;
        if (grabs[i].m_attackerAction240 >= 0) {
            plan.m_attackerAction20 = grabs[i].m_attackerAction240;
            plan.m_victimActions28[0] = grabs[i].m_victimAction244;
        }
        plan.m_kind30 = static_cast<unsigned short>(grabs[i].m_category248);
        if (reinterpret_cast<HitCheckTeam*>(battle->GetLocalContext7C())->sub_1400928f0()) {
            mob->vf72(list);
            battle->m_sub4d78.sub_14014fce0(&plan);
        } else if ((attacker->m_sub_a10.m_value08 & 1) == 0) {
            // Another machine has to agree first.
            mob->vf72(list);
            battle->m_sub4d78.sub_14014ffc0(&plan, by);
            attacker->m_sub_a10.m_value08 |= 1;
        }
        grabbed[i] = 1;
        grabbed[by] = 1;
    }

    // The attack with which each fighter hits another first, for the combination attacks.
    Hits hits[kMobs];
    int joined[kMobs] = {0};
    int busy[kMobs] = {0};
    for (int i = 0; i < kMobs; ++i) {
        Mob* mob = battle->GetPlayer(static_cast<unsigned int>(i));
        if (mob != nullptr) {
            mob->vf73(list, &hits[i]);
        }
    }
    for (int i = 0; i < kMobs; ++i) {
        Mob* mob = sub_1402799e0(i);
        if (mob != nullptr) {
            int index = mob->m_index44;
            hits[index].m_others08[14] = nullptr;
            hits[index].Search()->FindAiming();
        }
    }
    for (int i = 0; i < kMobs; ++i) {
        Mob* mob = battle->GetPlayer(static_cast<unsigned int>(i));
        if (mob != nullptr && sub_140120520(mob)) {
            busy[i] = 1;
        }
    }

    // What the hits do to each fighter.
    Reaction reactions[kMobs];
    Report reports[kMobs];
    for (int i = 0; i < kMobs; ++i) {
        Mob* mob = battle->GetPlayer(static_cast<unsigned int>(i));
        if (mob == nullptr) {
            continue;
        }
        mob->m_value1f30 = 0;
        if (grabbed[i] != 0) {
            continue;
        }
        Core::MainSystemSub4D78* locks = &battle->m_sub4d78;
        if (locks != nullptr && locks->sub_14014fb80(i)) {
            continue;
        }
        if (busy[i] != 0 && hits[i].m_value2b0 == 0 && !CombiOf(battle->m_players3a58[i])->sub_1401088d0()) {
            continue;
        }
        static_cast<MobHitReaction&>(reactions[i]) = battle->m_players3a58[i]->vf70(list, &reports[i]);
    }

    // A hit that starts or joins a combination attack.
    for (int i = 0; i < kMobs; ++i) {
        Mob* mob = battle->GetPlayer(static_cast<unsigned int>(i));
        if (mob == nullptr || mob->m_sub11d0.m_state3f0 == kStateClash || static_cast<unsigned int>(mob->m_sub11d0.m_state3f0 - 0x33) <= 1 ||
            mob->vf62() != 0) {
            continue;
        }
        Mob* attacker = hits[i].m_others08[14];
        if (attacker == nullptr || mob->m_sub11d0.m_state3f0 == kStateClash || sub_140120650(attacker->m_sub11d0.m_state3f0)) {
            continue;
        }
        int area = attacker->GetQuestCastValue();
        if (area < 0) {
            area = battle->m_stage4a68->m_area928;
        }
        if (area == 7 || battle->sub_140156480(mob->m_index44, attacker->m_index44) == 1) {
            continue;
        }
        const Reaction& reaction = reactions[i];
        if (reaction.m_state00 == 0x15 || (reaction.m_flags04 & 0x31) != 1 || reaction.m_record18 == nullptr || (reaction.m_flags04 & 0x800) != 0) {
            continue;
        }
        if (!reinterpret_cast<HitCheckTeam*>(battle->GetLocalContext7C())->sub_1400928f0()) {
            int where = mob->vf74(reaction.m_record18->m_pos10, 0, 0, 0);
            if (sub_14011f880(mob, 0) && ((mob->m_flags58 & 0x10) != 0 || where != 3)) {
                continue;
            }
            if (where == 5) {
                continue;
            }
        }
        if (mob->IsLocal()) {
            mob->m_flags5c |= 0x80;
        }
        if (attacker->IsRemote()) {
            continue;
        }
        CombiDisconnectSnapshot snapshot;
        int starts = mob->m_sub11d0.m_state3f0 != kStateCombiJoin ? 1 : 0;
        Core::MainSystemSub4DC8* combi = &battle->m_sub4dc8;
        if (mob->m_sub11d0.m_state3f0 == kStateCombiStart) {
            combi->sub_14014e980(CombiOf(mob)->sub_1401074d0()->m_entries00[1].m_value, CombiOf(mob)->sub_1401074d0(), mob->m_index44);
        }
        if (mob->m_sub11d0.m_state3f0 == kStateCombiJoin && attacker->GetOverrideValue168() == 0xb) {
            combi->sub_14014e980(CombiOf(mob)->sub_1401074d0()->m_entries00[1].m_value, CombiOf(mob)->sub_1401074d0(), mob->m_index44);
            starts = 1;
        }
        const MobHitLink& link = hits[i].m_links80[attacker->m_index44];
        const HitResultEntry* record;
        if (starts != 0) {
            record = reinterpret_cast<const HitResultEntry*>(link.m_record);
            if (record == nullptr || record->m_bcmEntry78 != nullptr || record->m_altBcmEntryC8 == nullptr) {
                continue;
            }
            int slot = record->m_altSkillSlotD0;
            if (slot != attacker->GetOverrideSlot()) {
                continue;
            }
            const BcmEntry* command = record->m_altBcmEntryC8;
            const MobHitEntry* entry = link.m_entry;
            if (reaction.m_state00 == 0x16) {
                entry = link.m_entries;
            }
            if (!combi->sub_14014f2c0(&snapshot, mob, attacker, command, slot, entry, reaction.m_state00 == 0x16 ? 1 : 0)) {
                continue;
            }
        } else {
            if (!combi->sub_14014d140(mob) || !combi->sub_14014d1a0(mob, attacker)) {
                continue;
            }
            record = reinterpret_cast<const HitResultEntry*>(link.m_record);
            if (record == nullptr || record->m_bcmEntry78 != nullptr || record->m_altBcmEntryC8 != nullptr) {
                continue;
            }
            if (!combi->sub_14014edf0(&snapshot, CombiOf(mob)->sub_1401074d0(), mob, attacker, link.m_entry)) {
                continue;
            }
            attacker = reinterpret_cast<Mob*>(snapshot.Func107830(0));
        }
        joined[i] = 1;
        combi->sub_14014e840(attacker->m_index44, &snapshot, mob->m_index44);
        HitResultEntry sent;
        std::memset(&sent, 0, sizeof(sent));
        sent = *reinterpret_cast<const HitResultEntry*>(reaction.m_record18);
        sent.m_unkC4 = 1;
        hit->SendNetHit(&sent);
    }

    // A hit from outside ends the combination attack its target takes part in.
    for (int i = 0; i < kMobs; ++i) {
        Mob* mob = battle->GetPlayer(static_cast<unsigned int>(i));
        if (mob == nullptr || joined[i] != 0 || mob->m_clash2710 != 0) {
            continue;
        }
        const MobHitRecord* record = reactions[i].m_record18;
        if (record == nullptr || record->m_other48 == nullptr || record->m_other48->IsRemote() || !sub_1401205f0(mob)) {
            continue;
        }
        int ends = reactions[i].m_flags04 & 1;
        if (mob->m_sub11d0.m_state3f0 == kStateClash) {
            ends = 1;
        }
        Core::MainSystemSub4D78* locks = &battle->m_sub4d78;
        if (grabbed[i] != 0 || (locks != nullptr && locks->sub_14014fb80(i)) ||
            static_cast<unsigned int>(mob->m_sub11d0.m_state3f0 - 0x33) <= 1 || ends != 0) {
            battle->m_sub4dc8.sub_14014e980(CombiOf(mob)->sub_1401074d0()->m_entries00[1].m_value, CombiOf(mob)->sub_1401074d0(), mob->m_index44);
        }
    }

    for (int i = 0; i < kMobs; ++i) {
        Mob* mob = battle->GetPlayer(static_cast<unsigned int>(i));
        const Reaction& reaction = reactions[i];
        if (mob == nullptr || (reaction.m_flags04 & 0x101) == 0 || mob->m_clash2710 != 0 || mob->m_sub11d0.m_state3f0 == kStateClash ||
            joined[i] != 0) {
            continue;
        }
        if (reaction.m_record18 != nullptr && reaction.m_record18->m_valuec4 != 0) {
            continue;
        }
        if ((reaction.m_flags04 & 0x100) == 0) {
            mob->vf76(&reaction);
        }
        if (reaction.m_record18 != nullptr) {
            hit->SendNetHit(reinterpret_cast<const HitResultEntry*>(reaction.m_record18));
        }
    }
    for (int i = 0; i < kMobs; ++i) {
        const Report& report = reports[i];
        if (report.m_attacker00 == nullptr) {
            continue;
        }
        if ((report.m_flags14 & 0x2000) != 0) {
            Shot::Manager::GetInstancePtr()->ApplyHitReaction(report.m_attacker00, reinterpret_cast<const Shot::ShotHitReactionPacket*>(&report));
        }
        Mob* mob = battle->GetPlayer(static_cast<unsigned int>(report.m_attacker00->m_index44));
        if (mob != nullptr && mob->m_clash2710 == 0 && mob->m_sub11d0.m_state3f0 != kStateClash && (report.m_flags14 & 0x80) == 0) {
            mob->vf75(&report);
        }
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
