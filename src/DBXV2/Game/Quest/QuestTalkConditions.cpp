// What the automatic talks of a mission (QuestAutoTalk) ask about the quest;
// the kinds 10 to 12 of their conditions.
#include "Game/Quest/QuestCommandViews.h"

namespace XG {
namespace Game {
namespace Quest {

// The kinds of quests with a boss for many players, as in QuestCommandConditions.cpp.
inline int IsBossKind(int kind) {
    switch (kind) {
    case 4:
    case 5:
    case 12:
    case 13:
    case 14:
    case 16:
        return 1;
    case 0:
    case 1:
    case 2:
    case 3:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 15:
    case 17:
    case 18:
        return 0;
    }
    return 0;
}

// The stage of the boss in the battles on several stages (styles 4 and 5, see
// Style::StyleRisanBattle), -1 in all others.
int GetRisanStage() {
    CommandQuest* quest = g_1415681b8;
    if (quest != nullptr && quest->m_stylea00 != nullptr) {
        switch (quest->m_stylea00->GetType()) {
        case 4:
        case 5:
            return quest->GetStyleStage();
        }
    }
    return -1;
}

// Whether the large shot of the boss is over and was not broken
// (QuestCateInterface::BossState).
int IsBossShotUnbroken() {
    CommandQuest* quest = g_1415681b8;
    if (IsBossKind(quest->GetKind())) {
        CommandCate* cate = quest->m_cate968;
        if (cate != nullptr && cate->m_wasDown08) {
            return cate->m_hasHealth08;
        }
    }
    return 0;
}

// The same, whether that became true (set) or false.
int IsBossShotUnbrokenChanged(int set) {
    CommandQuest* quest = g_1415681b8;
    if (IsBossKind(quest->GetKind())) {
        CommandCate* cate = quest->m_cate968;
        if (cate != nullptr && cate->m_wasDown08) {
            if (set) {
                if (!cate->m_hadHealth0c && cate->m_hasHealth08) {
                    return 1;
                }
            } else {
                if (cate->m_hadHealth0c && !cate->m_hasHealth08) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
