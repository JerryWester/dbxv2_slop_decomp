#include "Game/Quest/Cate/QuestPlayerRaidCategory.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {

// GUESS: names. The status block of a cast (at +0x40) and its stat-rate setters.
struct PlayerRaidStatus {
    int GetLevel();                  // sub_1407e61d0
    void SetDamageRate(float rate);  // sub_1407e6450
    void SetKiDamageRate(float rate);   // sub_1407e64e0
    void SetStrikeDamageRate(float rate);  // sub_1407e6500
    void SetSuperDamageRate(float rate);   // sub_1407e6520
    void SetDefenseRate(float rate);       // sub_1401c43a0
    void SetKiDefenseRate(float rate);     // sub_1407e64d0
    void SetStrikeDefenseRate(float rate);  // sub_1407e64f0
    void SetSuperDefenseRate(float rate);   // sub_1407e6510

    void SetBaseDamageRates(float rate) {
        if (rate >= 0.0f) {
            SetDamageRate(rate);
            SetKiDamageRate(rate);
            SetStrikeDamageRate(rate);
        }
    }
    void SetSuperDamage(float rate) {
        if (rate >= 0.0f) {
            SetSuperDamageRate(rate);
        }
    }
    void SetBaseDefense(float rate) {
        if (rate >= 0.0f) {
            SetDefenseRate(rate);
        }
    }
    void SetOtherDefenseRates(float rate) {
        if (rate >= 0.0f) {
            SetKiDefenseRate(rate);
            SetStrikeDefenseRate(rate);
            SetSuperDefenseRate(rate);
        }
    }
};

struct PlayerRaidPlayer {
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual void vf14() = 0;
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual void vf17() = 0;
    virtual void vf18() = 0;
    virtual void vf19() = 0;
    virtual void vf20() = 0;
    virtual void vf21() = 0;
    virtual void vf22() = 0;
    virtual void vf23() = 0;
    virtual void vf24() = 0;
    virtual void vf25() = 0;
    virtual void vf26() = 0;
    virtual void vf27() = 0;
    virtual void vf28() = 0;
    virtual void vf29() = 0;
    virtual void vf30() = 0;
    virtual void vf31() = 0;
    virtual void vf32() = 0;
    virtual void vf33() = 0;
    virtual void vf34() = 0;
    virtual void vf35() = 0;
    virtual void vf36() = 0;
    virtual void vf37() = 0;
    virtual void vf38() = 0;
    virtual void Refresh(int flags) = 0;  // [39]
    virtual void vf40() = 0;
    virtual void vf41() = 0;
    virtual void vf42() = 0;
    virtual void vf43() = 0;
    virtual void vf44() = 0;
    virtual void vf45() = 0;
    virtual void vf46() = 0;
    virtual void vf47() = 0;
    virtual void vf48() = 0;
    virtual void vf49() = 0;
    virtual void vf50() = 0;
    virtual void vf51() = 0;
    virtual void vf52() = 0;
    virtual void vf53() = 0;
    virtual void vf54() = 0;
    virtual void vf55() = 0;
    virtual void vf56() = 0;
    virtual void vf57() = 0;
    virtual void vf58() = 0;
    virtual void vf59() = 0;
    virtual void vf60() = 0;
    virtual void vf61() = 0;
    virtual void vf62() = 0;
    virtual void vf63() = 0;
    virtual void vf64() = 0;
    virtual void vf65() = 0;
    virtual void vf66() = 0;
    virtual void vf67() = 0;
    virtual void vf68() = 0;
    virtual void vf69() = 0;
    virtual void vf70() = 0;
    virtual void vf71() = 0;
    virtual void vf72() = 0;
    virtual void vf73() = 0;
    virtual void vf74() = 0;
    virtual int IsAlive() = 0;  // [75]
    virtual void vf76() = 0;
    virtual void vf77() = 0;
    virtual void vf78() = 0;
    virtual void vf79() = 0;
    virtual void vf80() = 0;
    virtual void vf81() = 0;
    virtual void vf82() = 0;
    virtual void vf83() = 0;
    virtual void vf84() = 0;
    virtual int GetId() = 0;  // [85]

    unsigned char m_unknown008[0x40 - 8];
    PlayerRaidStatus m_status40;  // +0x40
};

struct QuestCast {
    int GetIndex();  // sub_1407de420

    unsigned char m_unknown000[0x304];
    unsigned int m_flags304;
};

struct PlayerRaidCast : PlayerRaidPlayer {
    unsigned char m_unknown048[0x2f8 - 0x48];
    unsigned char m_flags2f8;
    unsigned char m_unknown2f9[0x358 - 0x2f9];
    int m_excluded358;
};

struct PlayerRaidMap {
    int GetPlayerCount();                      // sub_1407e2eb0
    PlayerRaidPlayer* GetPlayer(int index);    // sub_1407e2e30
    PlayerRaidCast* GetCast(int index);        // sub_1407e3530
    unsigned int GetCastCount();               // sub_1407e35b0
};

struct PlayerRaidQuestSystem {
    unsigned char m_unknown000[0x960];
    PlayerRaidMap* m_map960;
};
extern PlayerRaidQuestSystem* g_1415681b8;

// GUESS: names. The battle's member slots and the boss camera.
struct PlayerRaidSlots {
    int GetLocalIndex();  // nt_training_qol_140092050
};
struct PlayerRaidCamera {
    void Focus(int mode, int target, float duration);  // sub_14010f670
};
struct PlayerRaidMember {
    unsigned char m_unknown0000[0x1fd0];
    PlayerRaidCamera m_camera1fd0;
    unsigned char m_unknown1fd1[0x2020 - 0x1fd1];
    void* m_target2020;
    unsigned char m_unknown2028[0x2134 - 0x2028];
    unsigned int m_state2134;
};
int GetMemberState(PlayerRaidMember* member);  // sub_1400c9340
struct PlayerRaidBattle {
    unsigned char m_unknown0000[0x7c];
    PlayerRaidSlots m_slots7c;
    unsigned char m_unknown007d[0x3a58 - 0x7d];
    PlayerRaidMember* m_members3a58[14];
};
extern PlayerRaidBattle* g_1415681c0;

struct PlayerRaidBossView {
    unsigned char m_unknown00[0x44];
    int m_target44;
};
struct PlayerRaidEventCast {
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual void vf14() = 0;
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual void vf17() = 0;
    virtual void vf18() = 0;
    virtual void vf19() = 0;
    virtual void vf20() = 0;
    virtual void vf21() = 0;
    virtual void vf22() = 0;
    virtual void vf23() = 0;
    virtual void vf24() = 0;
    virtual void vf25() = 0;
    virtual void vf26() = 0;
    virtual void vf27() = 0;
    virtual void vf28() = 0;
    virtual void vf29() = 0;
    virtual void vf30() = 0;
    virtual void vf31() = 0;
    virtual void vf32() = 0;
    virtual void vf33() = 0;
    virtual void vf34() = 0;
    virtual void vf35() = 0;
    virtual void vf36() = 0;
    virtual PlayerRaidBossView* GetChara() = 0;  // [37]
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG

XG::Game::Quest::PlayerRaidEventCast* QmlIdToEventCast(int id);

namespace XG {
namespace Game {
namespace Quest {
namespace Cate {

QuestPlayerRaidCategory::QuestPlayerRaidCategory(int type) : QuestCateInterface(type), m_bossIndex18(-1) {
}

int QuestPlayerRaidCategory::IsBoss(int id) {
    PlayerRaidQuestSystem* quest = g_1415681b8;
    if (quest->m_map960 == nullptr) {
        return 0;
    }
    int index = m_bossIndex18;
    if (index < 0 || index >= quest->m_map960->GetPlayerCount()) {
        return 0;
    }
    PlayerRaidPlayer* boss = quest->m_map960->GetPlayer(index);
    if (boss == nullptr || !boss->IsAlive()) {
        return 0;
    }
    return id == boss->GetId();
}

void QuestPlayerRaidCategory::vf21() {
    PlayerRaidBattle* battle = g_1415681c0;
    unsigned int slot = battle->m_slots7c.GetLocalIndex();
    if (slot >= 14) {
        return;
    }
    PlayerRaidMember* member = battle->m_members3a58[static_cast<int>(slot)];
    if (member == nullptr) {
        return;
    }
    switch (GetMemberState(member)) {
    case 1:
    case 3:
        return;
    }
    if (member->m_state2134 <= 1 && member->m_target2020 != nullptr) {
        return;
    }
    PlayerRaidEventCast* cast = QmlIdToEventCast(m_bossIndex18);
    if (cast == nullptr) {
        return;
    }
    PlayerRaidBossView* boss = cast->GetChara();
    if (boss != nullptr) {
        member->m_camera1fd0.Focus(4, boss->m_target44, 300.0f);
    }
}

void QuestPlayerRaidCategory::vf03(void* owner, QuestCast* cast) {
    if (owner != nullptr && cast != nullptr && (cast->m_flags304 & 8)) {
        m_bossIndex18 = cast->GetIndex();
    }
}

void QuestPlayerRaidCategory::vf05() {
    ScaleCastsToBoss();
}

void QuestPlayerRaidCategory::ScaleCastsToBoss() {
    PlayerRaidQuestSystem* quest = g_1415681b8;
    if (quest->m_map960 == nullptr) {
        return;
    }
    int index = m_bossIndex18;
    if (index < 0 || index >= quest->m_map960->GetPlayerCount()) {
        return;
    }
    PlayerRaidPlayer* boss = quest->m_map960->GetPlayer(index);
    if (boss == nullptr) {
        return;
    }
    int bossLevel = boss->m_status40.GetLevel();
    if (quest->m_map960 == nullptr) {
        return;
    }
    unsigned int count = quest->m_map960->GetCastCount();
    for (unsigned int i = 0; i < count; ++i) {
        PlayerRaidCast* cast;
        if (quest->m_map960 == nullptr || (cast = quest->m_map960->GetCast(i)) == nullptr ||
            !(cast->m_flags2f8 & 0x20) || cast->m_excluded358 != 0) {
            continue;
        }
        int level = cast->m_status40.GetLevel();
        int gap = bossLevel - level;
        gap = gap > 0 ? gap : 0;
        gap = gap < 10 ? gap : 10;
        float rate = static_cast<float>(gap * 5) * 0.01f;
        rate = rate > 1.0f ? 1.0f : rate;
        rate = rate < 0.0f ? 0.0f : rate;
        float damage = 1.0f - rate;
        float defense = 1.0f - damage + 1.0f;
        if (bossLevel <= level) {
            damage = 1.0f;
            defense = 1.0f;
        }
        if (damage >= 0.0f) {
            cast->m_status40.SetDamageRate(damage);
        }
        if (damage >= 0.0f) {
            cast->m_status40.SetKiDamageRate(damage);
        }
        if (damage >= 0.0f) {
            cast->m_status40.SetStrikeDamageRate(damage);
        }
        if (damage >= 0.0f) {
            cast->m_status40.SetSuperDamageRate(damage);
        }
        if (defense >= 0.0f) {
            cast->m_status40.SetDefenseRate(defense);
        }
        if (defense >= 0.0f) {
            cast->m_status40.SetKiDefenseRate(defense);
        }
        if (defense >= 0.0f) {
            cast->m_status40.SetStrikeDefenseRate(defense);
        }
        if (defense >= 0.0f) {
            cast->m_status40.SetSuperDefenseRate(defense);
        }
        cast->Refresh(0);
    }
}

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
