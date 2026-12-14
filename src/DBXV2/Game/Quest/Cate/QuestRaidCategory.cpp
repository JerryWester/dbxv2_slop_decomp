#include "Game/Quest/Cate/QuestRaidCategory.h"
#include "Game/Quest/Cate/QuestRaidTypes.h"
#include "XG/Heap.h"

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
        spec->m_boss40 != nullptr && spec->m_boss40->IsAlive()) {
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
