#include "Game/Quest/Attach/AttachRegenerate.h"
#include <string>
#include "Game/Quest/Attach/AttachChara.h"
#include "Game/Quest/Attach/AttachPowerUp.h"
#include "Game/Quest/QuestStats.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Attach {

// GUESS: names. The quest data of the battle (dat_1415681b8 +0x920).
struct RegenerateQuestData {
    std::string GetCharaName(int player, int code);  // sub_140801ed0
};

struct RegenerateBattleSystem {
    unsigned char m_unknown000[0x920];
    RegenerateQuestData* m_quest920;
};
extern RegenerateBattleSystem* g_1415681b8;

AttachRegenerate::AttachRegenerate() : m_limit08(-1), m_seconds0c(0.0f), m_timer10(0.0f) {
}

void AttachRegenerate::vf01(AttachChara* chara, const AttachParam* param, const AttachOwner* owner) {
    if (chara != nullptr && param != nullptr && owner != nullptr) {
        chara->m_flags2f8 |= 0x10000;
        m_seconds0c = static_cast<float>(param->m_seconds28);
        m_timer10 = 0.0f;
    }
}

int AttachRegenerate::vf04(AttachChara* chara) {
    if ((chara->m_flags2f8 & 0x10000) == 0) {
        return 1;
    }
    if (m_limit08 >= 0) {
        QuestStats* stats = QuestStats::GetInstancePtr();
        if (stats != nullptr) {
            const QuestStatsElem40* player = stats->GetPlayerStats(chara->GetPlayerIndex());
            const int limit = m_limit08;
            if (player->m_regenerates0c >= limit) {
                return 1;
            }
        }
    }
    return 0;
}

void AttachRegenerate::vf02(AttachChara* chara, float delta) {
    if (chara == nullptr) {
        return;
    }
    if ((chara->m_flags2f8 & 2) == 0 || (chara->m_flags2f8 & 0x10000) == 0) {
        return;
    }
    m_timer10 += delta;
    if (m_timer10 <= m_seconds0c) {
        return;
    }
    m_timer10 = 0.0f;
    QuestStats* stats = QuestStats::GetInstancePtr();
    if (stats == nullptr) {
        return;
    }
    stats->AddRegenerate(chara->GetPlayerIndex());
    chara->m_flags2f8 |= 0x10000;
    chara->SetState(1, 1);
    chara->PlayEffect(0xb, 0, 0);
    chara->SetSubState(-1);
    RegenerateQuestData* quest = g_1415681b8->m_quest920;
    if (quest == nullptr) {
        return;
    }
    std::string name = quest->GetCharaName(chara->GetPlayerIndex(), chara->GetCharaCode());
    chara->SetName(name.c_str(), 1);
}

}  // namespace Attach
}  // namespace Quest
}  // namespace Game
}  // namespace XG
