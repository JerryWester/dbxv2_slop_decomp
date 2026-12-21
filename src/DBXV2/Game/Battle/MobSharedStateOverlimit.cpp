#include "Game/Battle/MobSharedStateOverlimit.h"

#include <cstddef>
#include <cstdint>

#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

// One fighter's battle setup, 0x1f0 bytes each at g_1415681c0.
struct FighterSetup {
    unsigned char m_unknown000[0x194];
    int m_superSoul194;  // +0x194 item id, -1 when nothing is equipped (GUESS: super soul)
    unsigned char m_unknown198[0x1f0 - 0x198];
};
static_assert(sizeof(FighterSetup) == 0x1f0, "FighterSetup size");

struct ItemEntry {
    unsigned char m_unknown00[0x34];
    short m_camEffect34;  // +0x34 effect played on activation (GUESS: name)
};
static_assert(offsetof(ItemEntry, m_camEffect34) == 0x34, "ItemEntry layout");

struct CamEffectParam {
    int m_id00;                  // +0x00
    void* m_owner08;             // +0x08 Mob+0x9e0
    int m_unk10;                 // +0x10
    Eva::EmVector m_pos20;       // +0x20
    std::uint64_t m_unk30;       // +0x30
    int m_unk38;                 // +0x38
    int m_mobIndex3c;            // +0x3c
};
static_assert(sizeof(CamEffectParam) == 0x40, "CamEffectParam size");

extern "C" {
extern FighterSetup* g_1415681c0;  // 0x1415681c0
extern void* g_141568308;          // 0x141568308 character file tables
extern void* g_14157f980;          // 0x14157f980 camera effect manager

void* GetCharaFileTable(void* files, int type);              // 0x14086aa60
ItemEntry* FindItemEntry(void* table, int id);   // 0x14085f180
void PlayCamEffect(void* manager, const CamEffectParam* p);  // 0x14079c570
int IsMobRemote(Mob* mob);                                   // 0x1400d02d0
void MobPlayAction(Mob* mob, int bacId);                     // 0x1400c3be0
}

inline int GetLimitBurstCamEffect(int mobIndex) {
    const FighterSetup* setup = &g_1415681c0[mobIndex];
    if (setup->m_superSoul194 == -1) {
        return -1;
    }
    void* table = GetCharaFileTable(g_141568308, 7);
    if (table == nullptr) {
        return -1;
    }
    const ItemEntry* entry = FindItemEntry(table, setup->m_superSoul194);
    if (entry == nullptr) {
        return -1;
    }
    return entry->m_camEffect34;
}

}  // namespace

// 0x140131090
void MobSharedStateOverlimit::OnEnter() {
    MobStateShareBase::OnEnter();
    Mob* mob = m_mob08;
    if (mob != nullptr) {
        int index = mob->GetIndex();
        CamEffectParam param;
        param.m_id00 = GetLimitBurstCamEffect(index);
        param.m_owner08 = reinterpret_cast<std::uint8_t*>(mob) + 0x9e0;
        param.m_unk30 = 0;
        param.m_unk38 = 0;
        param.m_unk10 = -1;
        param.m_pos20 = mob->GetPos1a70();
        param.m_mobIndex3c = index;
        PlayCamEffect(g_14157f980, &param);
    }
    if (IsMobRemote(m_mob08) == 0) {
        MobPlayAction(m_mob08, 0x1d6);
    }
}

// Folds with 0x14001f580.
void MobSharedStateOverlimit::OnExit() {}

// Folds with MobSharedStateFlashRevive::OnUpdate (0x14012b9c0).
int MobSharedStateOverlimit::OnUpdate(float) {
    int next = 0;
    if (IsMobRemote(m_mob08) != 0) {
        return 0;
    }
    if (GetMobAction()->IsCurrentAnimFinished() != 0) {
        next = CheckMovementOrIdle(0, 0);
    }
    return next;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
