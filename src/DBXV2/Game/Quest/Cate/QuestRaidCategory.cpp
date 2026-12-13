#include "Game/Quest/Cate/QuestRaidCategory.h"
#include "XG/Heap.h"

void xv2p_DprintfPatched2(const char* format, ...);

namespace XG {
namespace Game {
namespace Quest {

// GUESS: names. The spec of the raid boss the server hands out.
struct RaidBossSpec {
    static float GetDefaultLevel();  // 0x1407c6510

    void ApplyToBoss(struct RaidQuestCast* cast);  // sub_1407c6520
    void ApplyToMob(struct RaidQuestCast* cast);   // sub_1407c66a0

    unsigned char m_unknown00[0x20];
    float m_damageCap20;
    unsigned char m_unknown24[0x28 - 0x24];
    float m_damageLimit28;
    float m_level2c;
    unsigned char m_unknown30[0x40 - 0x30];
    struct RaidBossState* m_state40;
};

struct RaidBossState {
    int IsActive();  // sub_1407de8c0
};

#define XG_RAID_SLOT(n) virtual void vf##n() = 0;
struct RaidQuestCast {
    XG_RAID_SLOT(00) XG_RAID_SLOT(01) XG_RAID_SLOT(02) XG_RAID_SLOT(03) XG_RAID_SLOT(04)
    XG_RAID_SLOT(05) XG_RAID_SLOT(06) XG_RAID_SLOT(07) XG_RAID_SLOT(08) XG_RAID_SLOT(09)
    XG_RAID_SLOT(10) XG_RAID_SLOT(11) XG_RAID_SLOT(12) XG_RAID_SLOT(13) XG_RAID_SLOT(14)
    XG_RAID_SLOT(15) XG_RAID_SLOT(16) XG_RAID_SLOT(17) XG_RAID_SLOT(18) XG_RAID_SLOT(19)
    XG_RAID_SLOT(20) XG_RAID_SLOT(21) XG_RAID_SLOT(22) XG_RAID_SLOT(23) XG_RAID_SLOT(24)
    XG_RAID_SLOT(25) XG_RAID_SLOT(26) XG_RAID_SLOT(27) XG_RAID_SLOT(28) XG_RAID_SLOT(29)
    XG_RAID_SLOT(30) XG_RAID_SLOT(31) XG_RAID_SLOT(32) XG_RAID_SLOT(33) XG_RAID_SLOT(34)
    XG_RAID_SLOT(35) XG_RAID_SLOT(36) XG_RAID_SLOT(37) XG_RAID_SLOT(38) XG_RAID_SLOT(39)
    XG_RAID_SLOT(40) XG_RAID_SLOT(41) XG_RAID_SLOT(42) XG_RAID_SLOT(43) XG_RAID_SLOT(44)
    XG_RAID_SLOT(45) XG_RAID_SLOT(46) XG_RAID_SLOT(47) XG_RAID_SLOT(48) XG_RAID_SLOT(49)
    XG_RAID_SLOT(50) XG_RAID_SLOT(51) XG_RAID_SLOT(52) XG_RAID_SLOT(53) XG_RAID_SLOT(54)
    XG_RAID_SLOT(55) XG_RAID_SLOT(56) XG_RAID_SLOT(57) XG_RAID_SLOT(58) XG_RAID_SLOT(59)
    XG_RAID_SLOT(60) XG_RAID_SLOT(61) XG_RAID_SLOT(62) XG_RAID_SLOT(63) XG_RAID_SLOT(64)
    XG_RAID_SLOT(65) XG_RAID_SLOT(66) XG_RAID_SLOT(67) XG_RAID_SLOT(68) XG_RAID_SLOT(69)
    XG_RAID_SLOT(70) XG_RAID_SLOT(71) XG_RAID_SLOT(72) XG_RAID_SLOT(73) XG_RAID_SLOT(74)
    XG_RAID_SLOT(75) XG_RAID_SLOT(76) XG_RAID_SLOT(77) XG_RAID_SLOT(78) XG_RAID_SLOT(79)
    XG_RAID_SLOT(80) XG_RAID_SLOT(81) XG_RAID_SLOT(82) XG_RAID_SLOT(83) XG_RAID_SLOT(84)
    XG_RAID_SLOT(85)
    virtual long long GetId() = 0;  // [86]

    int GetIndex();  // sub_1407de420

    unsigned char m_unknown008[0x2dc - 8];
    int m_kind2dc;
    unsigned char m_unknown2e0[0x2f8 - 0x2e0];
    unsigned char m_flags2f8;
    unsigned char m_unknown2f9[0x2fc - 0x2f9];
    unsigned int m_flags2fc;
    unsigned char m_unknown300[0x304 - 0x300];
    unsigned int m_flags304;
    float m_bossLevel308;
};
#undef XG_RAID_SLOT

struct RaidQuestMap {
    unsigned int GetObjectCount();          // sub_1407e3080
    RaidQuestCast* GetObject(unsigned int index);  // sub_1407e3000
    RaidQuestCast* GetCast(int index);      // sub_1407e3530
    unsigned int GetCastCount();            // sub_1407e35b0
};

struct RaidQuestServer {
    RaidBossSpec* GetBossSpec();                      // 0x1402510f0
    void RequestBossSpec();                           // sub_140807df0
    void SendBossLevel(long long level);              // sub_140807c00
    void SendDamage(long long id, float amount);      // sub_140807f10
    void Commit();                                    // sub_140808060
};

struct RaidQuestSession {
    int IsActive();   // sub_1408064f0
    int IsOffline();  // sub_140806580
};

struct RaidQuestSystem {
    unsigned char m_unknown000[0x930];
    RaidQuestSession* m_session930;
    RaidQuestServer* m_server938;
    unsigned char m_unknown940[0x960 - 0x940];
    RaidQuestMap* m_map960;
};
extern RaidQuestSystem* g_1415681b8;

int IsRaidBossScaled();  // sub_140818bf0: quest flag bit 8

struct RaidDamageRecord {
    unsigned char m_unknown00[0x20];
    float m_damage20;
};
struct RaidDamageTable {
    int Contains(int index);           // sub_1407f9e80
    RaidDamageRecord* Get(int index);  // sub_1407f9d20
};
extern RaidDamageTable* g_14157f958;

struct RaidEventCast {
    unsigned char m_unknown000[0x308];
    float m_bossLevel308;
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG

XG::Game::Quest::RaidEventCast* QmlIdToEventCast(int id);

namespace XG {
namespace Game {
namespace Quest {
namespace Cate {

QuestRaidCategory::QuestRaidCategory(int type) : QuestHighLevelCategory(type), m_bossLevel188(0.0f) {
    m_bossLevel188 = RaidBossSpec::GetDefaultLevel();
}

void QuestRaidCategory::vf02() {
    RaidQuestSystem* quest = g_1415681b8;
    if (quest == nullptr) {
        return;
    }
    RaidQuestServer* server = quest->m_server938;
    if (server == nullptr) {
        return;
    }
    if (server->GetBossSpec() == nullptr) {
        server->RequestBossSpec();
    }
    RaidBossSpec* spec;
    if (quest->m_server938 != nullptr && (spec = quest->m_server938->GetBossSpec()) != nullptr) {
        m_bossLevel188 = spec->m_level2c;
    }
}

void QuestRaidCategory::vf03(void* owner, QuestCast* cast) {
    if (owner == nullptr || cast == nullptr) {
        return;
    }
    QuestHighLevelCategory::vf03(owner, cast);
    RaidQuestCast* raid = reinterpret_cast<RaidQuestCast*>(cast);
    if (IsRaidBossScaled() && (raid->m_flags304 & 8)) {
        raid->m_bossLevel308 = m_bossLevel188;
    }
}

void QuestRaidCategory::vf04() {
    RaidQuestSystem* quest = g_1415681b8;
    if (quest == nullptr || quest->m_server938 == nullptr) {
        return;
    }
    RaidBossSpec* spec = quest->m_server938->GetBossSpec();
    if (spec == nullptr || quest->m_map960 == nullptr) {
        return;
    }
    unsigned int count = quest->m_map960->GetObjectCount();
    for (unsigned int i = 0; i < count; ++i) {
        RaidQuestCast* object;
        if (quest->m_map960 == nullptr || (object = quest->m_map960->GetObject(i)) == nullptr ||
            !(object->m_flags2f8 & 0x20) || (object->m_flags2fc & 0x4000000)) {
            continue;
        }
        if (object->m_flags304 & 8) {
            spec->ApplyToBoss(object);
        } else if (object->m_kind2dc == 2) {
            spec->ApplyToMob(object);
        }
    }
}

void QuestRaidCategory::vf06(float delta) {
    QuestHighLevelCategory::vf06(delta);
    RaidEventCast* cast = QmlIdToEventCast(GetFirstBoss());
    if (cast != nullptr) {
        m_bossLevel188 = cast->m_bossLevel308;
    }
}

void QuestRaidCategory::vf14() {
    QuestHighLevelCategory::vf14();
    RaidQuestSystem* quest = g_1415681b8;
    if (quest == nullptr) {
        return;
    }
    RaidQuestServer* server = quest->m_server938;
    if (server == nullptr || !quest->m_session930->IsActive()) {
        return;
    }
    if (quest->m_map960 != nullptr) {
        unsigned int count = quest->m_map960->GetCastCount();
        for (unsigned int i = 0; i < count; ++i) {
            Damage& entry = m_damage38[i];
            entry.m_active = 0;
            entry.m_id = -1;
            entry.m_amount = 0.0f;
            RaidQuestCast* cast;
            if (quest->m_map960 != nullptr && (cast = quest->m_map960->GetCast(i)) != nullptr &&
                (cast->m_flags2f8 & 0x20)) {
                int index = cast->GetIndex();
                if (index >= 0) {
                    m_damage38[index].m_id = -1;
                    m_damage38[index].m_amount = 0.0f;
                    RaidQuestSystem* current = g_1415681b8;
                    RaidBossSpec* spec;
                    RaidQuestCast* owner;
                    if (current != nullptr && current->m_server938 != nullptr &&
                        (spec = current->m_server938->GetBossSpec()) != nullptr && current->m_map960 != nullptr &&
                        (owner = current->m_map960->GetCast(index)) != nullptr) {
                        m_damage38[index].m_active = 1;
                        m_damage38[index].m_id = owner->GetId();
                        RaidDamageTable* table = g_14157f958;
                        if (table->Contains(owner->GetIndex())) {
                            float limit = spec->m_damageLimit28;
                            float dealt = g_14157f958->Get(index)->m_damage20;
                            m_damage38[index].m_amount = dealt < limit ? dealt : limit;
                        }
                        xv2p_DprintfPatched2("RaidBossSpec:Damage(Mob:%d)(Damage:%f)", index,
                                             static_cast<double>(m_damage38[index].m_amount));
                    }
                }
            }
            if (!quest->m_session930->IsOffline() && entry.m_active != 0) {
                server->SendDamage(entry.m_id, entry.m_amount);
            }
        }
    }
    RaidBossSpec* spec;
    if (quest->m_server938 != nullptr && (spec = quest->m_server938->GetBossSpec()) != nullptr &&
        spec->m_state40 != nullptr && spec->m_state40->IsActive()) {
        float level;
        if (quest->m_server938 != nullptr && (spec = quest->m_server938->GetBossSpec()) != nullptr) {
            level = spec->m_level2c;
        } else {
            level = 0.0f;
        }
        int rounded = static_cast<int>(level >= 0.0f ? level + 0.5f : level - 0.49999994f);
        server->SendBossLevel(static_cast<int>(static_cast<unsigned int>(static_cast<float>(rounded))));
    }
    if (!quest->m_session930->IsOffline()) {
        server->Commit();
    }
}

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
