#include "Game/Quest/Cate/QuestRaidWCategory.h"
#include "Game/Quest/Cate/QuestRaidTypes.h"
#include "XG/Heap.h"

#include <algorithm>

namespace XG {
namespace Game {
namespace Quest {
namespace Cate {

QuestRaidWCategory::QuestRaidWCategory(int type) : QuestHighLevelCategory(type), m_bossLevel188(0.0f) {
    m_bossLevel188 = RaidBossSpec::GetDefaultLevel();
}

void QuestRaidWCategory::vf02() {
    RaidQuestSystem* quest = g_1415681b8;
    if (quest == nullptr) {
        return;
    }
    RaidQuestServer* server = quest->m_server938;
    if (server == nullptr) {
        return;
    }
    if (server->GetBossWSpec() == nullptr) {
        server->RequestBossSpec();
    }
    RaidWBossSpec* spec;
    if (quest->m_server938 != nullptr && (spec = quest->m_server938->GetBossWSpec()) != nullptr) {
        m_bossLevel188 = spec->m_level2c;
    }
}

void QuestRaidWCategory::vf03(void* owner, QuestCast* cast) {
    if (owner == nullptr || cast == nullptr) {
        return;
    }
    QuestHighLevelCategory::vf03(owner, cast);
    RaidQuestCast* raid = reinterpret_cast<RaidQuestCast*>(cast);
    if (IsRaidBossScaled() && (raid->m_flags304 & 8)) {
        raid->m_bossLevel308 = m_bossLevel188 > 1.0f ? m_bossLevel188 : 1.0f;
    }
}

void QuestRaidWCategory::vf04() {
    RaidQuestSystem* quest = g_1415681b8;
    if (quest == nullptr || quest->m_server938 == nullptr) {
        return;
    }
    RaidWBossSpec* spec = quest->m_server938->GetBossWSpec();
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

void QuestRaidWCategory::vf06(float delta) {
    QuestHighLevelCategory::vf06(delta);
    RaidEventCast* cast = QmlIdToEventCast(GetFirstBoss());
    if (cast != nullptr) {
        m_bossLevel188 = cast->m_bossLevel308;
    }
}

// Clamps to [0, 1].
inline float Saturate(float value) {
    return value < 0.0f ? 0.0f : (value < 1.0f ? value : 1.0f);
}

// GUESS: name. Sums each living cast's share of the boss's damage limit,
// each share clamped to [0, 1].
struct RaidWBossShare {
    float Sum(RaidWBossSpec* spec);
};

float RaidWBossShare::Sum(RaidWBossSpec* spec) {
    if (spec == nullptr) {
        return 0.0f;
    }
    float sum = 0.0f;
    for (RaidQuestCast* cast : spec->m_casts40) {
        if (cast->IsAlive()) {
            float share = cast->m_damage314 / spec->m_damageLimit28;
            sum += share < 0.0f ? 0.0f : (share < 1.0f ? share : 1.0f);
        }
    }
    return sum;
}

void QuestRaidWCategory::vf14() {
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
            QuestRaidCategory::Damage& entry = m_damage38[i];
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
                    RaidWBossSpec* spec;
                    RaidQuestCast* owner;
                    if (current != nullptr && current->m_server938 != nullptr &&
                        (spec = current->m_server938->GetBossWSpec()) != nullptr && current->m_map960 != nullptr &&
                        (owner = current->m_map960->GetCast(index)) != nullptr) {
                        m_damage38[index].m_active = 1;
                        m_damage38[index].m_id = owner->GetId();
                        RaidDamageTable* table = g_14157f958;
                        if (table->Contains(owner->GetIndex())) {
                            float limit = spec->m_damageLimit28;
                            float dealt = g_14157f958->Get(index)->m_damage20;
                            m_damage38[index].m_amount = dealt < limit ? dealt : limit;
                        }
                        xv2p_DprintfPatched2("RaidWBossSpec:Damage(Mob:%d)(Damage:%f)", index,
                                             static_cast<double>(m_damage38[index].m_amount));
                    }
                }
            }
            if (!quest->m_session930->IsOffline() && entry.m_active != 0) {
                server->SendDamage(entry.m_id, entry.m_amount);
            }
        }
    }
    RaidWBossSpec* spec;
    if (quest->m_server938 != nullptr && (spec = quest->m_server938->GetBossWSpec()) != nullptr) {
        RaidWBossSpec* current = nullptr;
        if (quest->m_server938 != nullptr) {
            current = quest->m_server938->GetBossWSpec();
        }
        RaidWBossShare share;
        float ratio = share.Sum(current);
        if (ratio >= 0.9999999f && ratio <= 1.0000001f) {
            ratio = 1.0f;
        }
        ratio = std::min(std::max(ratio, 0.0f), 1.0f);
        if (ratio > 0.0f) {
            server->SendBossLevel(static_cast<long long>(static_cast<unsigned long long>(ratio * spec->m_level2c)));
        }
    }
    if (!quest->m_session930->IsOffline()) {
        server->Commit();
    }
}

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
