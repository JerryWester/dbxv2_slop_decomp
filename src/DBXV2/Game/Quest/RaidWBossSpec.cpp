#include "Game/Quest/RaidWBossSpec.h"
#include "Game/Quest/Cate/QuestRaidTypes.h"
#include "XG/Heap.h"

#include <algorithm>

// The target keeps these standard-library members as separate instantiations.
extern template void std::vector<XG::Game::Quest::RaidQuestCast*>::_Tidy();  // sub_14003e8b0
extern template XG::Game::Quest::RaidQuestCast** std::vector<XG::Game::Quest::RaidQuestCast*>::_Emplace_reallocate<
    XG::Game::Quest::RaidQuestCast* const&>(XG::Game::Quest::RaidQuestCast** const,
                                           XG::Game::Quest::RaidQuestCast* const&);  // sub_1400638b0

namespace XG {
namespace Game {
namespace Quest {

namespace {

inline int RoundToInt(float value) {
    return static_cast<int>(value >= 0.0f ? value + 0.5f : value - 0.49999994f);
}

inline float ClampStat(float value) {
    float low = value > 0.0f ? value : 0.0f;
    return low < 3.0f ? low : 3.0f;
}

}  // namespace

RaidWBossSpec::RaidWBossSpec() {
    m_ready08 = 0;
    m_total10 = 1;
    m_dealt18 = 1;
    m_hp20 = 1;
    m_hard24 = false;
    m_damageLimit28 = 1.0f;
    m_level2c = 0.0f;
    m_stage30 = 0;
    m_scale34 = 1.0f;
    m_unknown38 = 0xc7;
    m_casts40.clear();
    m_stage58 = nullptr;
}

int RaidWBossSpec::ApplyToBoss(RaidQuestCast* cast) {
    if (cast == nullptr || m_ready08 == 0) {
        return 0;
    }
    if (std::count(m_casts40.begin(), m_casts40.end(), cast) == 0) {
        m_casts40.push_back(cast);
    }
    RaidQuestCast* boss = cast;
    boss->m_bossLevel308 = m_level2c;
    boss->SetHitPoints(m_damageLimit28);
    boss->m_motion40.SetSpeed(1.0f);
    if (m_stage58 != nullptr) {
        if (m_stage58->m_bossStats04[0] >= 0.0f) {
            boss->m_stats240[0] = m_stage58->m_bossStats04[0];
        }
        if (m_stage58->m_bossStats04[1] >= 0.0f) {
            boss->m_stats240[1] = m_stage58->m_bossStats04[1];
        }
        if (m_stage58->m_bossStats04[2] >= 0.0f) {
            boss->m_stats240[2] = m_stage58->m_bossStats04[2];
        }
        if (m_stage58->m_bossStats04[3] >= 0.0f) {
            boss->m_stats240[3] = m_stage58->m_bossStats04[3];
        }
        if (m_stage58->m_bossStats04[4] >= 0.0f) {
            boss->m_stats240[4] = m_stage58->m_bossStats04[4];
        }
        if (m_stage58->m_bossStats04[5] >= 0.0f) {
            boss->m_stats240[5] = m_stage58->m_bossStats04[5];
        }
        if (m_stage58->m_bossStats04[6] >= 0.0f) {
            boss->m_stats240[6] = ClampStat(m_stage58->m_bossStats04[6]);
        }
        boss->ApplyStats();
        boss->SetPose(0);
        boss->Refresh();
        RaidCastBody* body = boss->GetBody();
        if (body != nullptr) {
            body->m_flags70 |= 4;
        }
    }
    return 1;
}

int RaidWBossSpec::ApplyToMob(RaidQuestCast* cast) {
    if (cast == nullptr || m_ready08 == 0) {
        return 0;
    }
    if (m_stage58 != nullptr) {
        if (m_stage58->m_mobStat28 >= 0.0f) {
            cast->m_mobStat23c = m_stage58->m_mobStat28;
        }
        if (m_stage58->m_mobStats2c[0] >= 0.0f) {
            cast->m_stats240[1] = m_stage58->m_mobStats2c[0];
        }
        if (m_stage58->m_mobStats2c[1] >= 0.0f) {
            cast->m_stats240[2] = m_stage58->m_mobStats2c[1];
        }
        if (m_stage58->m_mobStats2c[2] >= 0.0f) {
            cast->m_stats240[3] = m_stage58->m_mobStats2c[2];
        }
        if (m_stage58->m_mobStats2c[3] >= 0.0f) {
            cast->m_stats240[4] = m_stage58->m_mobStats2c[3];
        }
        if (m_stage58->m_mobStats2c[4] >= 0.0f) {
            cast->m_stats240[5] = m_stage58->m_mobStats2c[4];
        }
        if (m_stage58->m_mobStats2c[5] >= 0.0f) {
            cast->m_stats240[6] = ClampStat(m_stage58->m_mobStats2c[5]);
        }
        if (cast->m_ai390 == 0 && cast->m_ai394 == 0 && m_stage58->m_mobAi44 < 0) {
            cast->SetAi(m_stage58->m_mobAi44);
        }
        cast->ApplyStats();
        RaidSpawnParams params = *GetDefaultSpawnParams();
        cast->Spawn(&params, 1, 0, cast->GetTeam(), 0);
        cast->Refresh();
        RaidCastBody* body = cast->GetBody();
        if (body != nullptr) {
            body->m_flags70 |= 4;
        }
    }
    return 1;
}

void RaidWBossSpec::Setup(unsigned long long total, unsigned long long dealt, unsigned int hp, bool hard) {
    m_hp20 = hp;
    m_ready08 = 1;
    m_dealt18 = dealt > 1 ? dealt : 1;
    m_total10 = total > m_dealt18 ? total : m_dealt18;
    m_hard24 = hard;
    SelectStage(hp, hard);
    if (m_stage58 != nullptr) {
        m_scale34 = m_stage58->m_scale48;
        if (m_scale34 < 0.0f) {
            m_scale34 = 1.0f;
        }
        m_unknown38 = m_stage58->m_unknown4c;
    }
}

void RaidWBossSpec::SelectStage(unsigned int hp, unsigned int table) {
    m_stage58 = nullptr;
    m_stage30 = 0;
    unsigned int clamped = hp >= 30000 ? hp : 30000;
    m_damageLimit28 = static_cast<float>(clamped >= 100000 ? 100000 : clamped);
    m_level2c = 0.0f;
    RaidQuestSystem* quest = g_1415681b8;
    RaidTables* tables;
    if (quest != nullptr && (tables = quest->GetRaidWTables()) != nullptr) {
        unsigned int wanted = table > 0 ? table : 0;
        unsigned int last = tables->m_count08 - 1;
        unsigned int id = wanted < last ? wanted : last;
        int index = tables->FindTable(id);
        if (index < 0) {
            xv2p_DprintfPatched2("RaidTableMissing [%d]", id);
            index = 0;
        }
        int stages = tables->GetStageCount(index);
        int baseHp = RoundToInt(m_damageLimit28);
        unsigned long long remaining = m_total10 - m_dealt18;
        float left = 0.0f;
        int found = -1;
        for (int stage = 0; stage < stages; ++stage) {
            RaidStage* entry = tables->GetStage(index, stage);
            float rate = entry != nullptr ? entry->m_hpRate00 : 1.0f;
            int hp = rate <= 0.0f ? baseHp : RoundToInt(std::min(300.0f, rate) * m_damageLimit28);
            unsigned long long stageHp = static_cast<unsigned long long>(static_cast<float>(hp));
            if (remaining < stageHp) {
                found = stage;
                left = static_cast<float>(stageHp - remaining);
                if (stageHp > m_dealt18) {
                    left = static_cast<float>(m_dealt18);
                }
                break;
            }
            remaining -= stageHp;
        }
        m_stage30 = stages - 1;
        m_stage58 = nullptr;
        if (found >= 0) {
            m_stage30 = found;
        }
        m_stage58 = tables->GetStage(index, m_stage30);
        if (m_stage58 != nullptr && m_stage58->m_hpRate00 > 0.0f) {
            float hp = std::min(300.0f, m_stage58->m_hpRate00) * m_damageLimit28;
            m_level2c = left;
            m_damageLimit28 = hp;
            if (found < 0) {
                unsigned long long stageHp =
                    static_cast<unsigned long long>(static_cast<float>(RoundToInt(m_damageLimit28)));
                while (remaining > stageHp) {
                    remaining -= stageHp;
                }
                m_level2c = static_cast<float>(stageHp - remaining);
                if (stageHp > m_dealt18) {
                    m_level2c = static_cast<float>(m_dealt18);
                }
            }
        }
    }
    m_level2c = m_level2c > 3000.0f ? m_level2c : 3000.0f;
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
