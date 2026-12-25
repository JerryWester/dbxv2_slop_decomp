// What the automatic talks of a mission (QuestAutoTalk) ask about the quest;
// the kinds 5, 7 and 10 to 13 of their conditions.
#include "Game/Quest/QuestCommandViews.h"

namespace XG {
namespace Game {
namespace Quest {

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

// Whether the large shot of the boss has just come out (set) or just gone
// (QuestCateInterface::BossState).
int IsBossShotOutChanged(int set) {
    CommandQuest* quest = g_1415681b8;
    if (IsBossKind(quest->GetKind())) {
        CommandCate* cate = quest->m_cate968;
        if (cate != nullptr) {
            if (set) {
                if (!cate->m_wasShotOut0c && cate->m_isShotOut08) {
                    return 1;
                }
            } else {
                if (cate->m_wasShotOut0c && !cate->m_isShotOut08) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

// Whether the large shot of the boss is over and was not broken
// (QuestCateInterface::BossState).
int IsBossShotUnbroken() {
    CommandQuest* quest = g_1415681b8;
    if (IsBossKind(quest->GetKind())) {
        CommandCate* cate = quest->m_cate968;
        if (cate != nullptr && cate->m_isShotOver08) {
            return cate->m_isShotUnbroken08;
        }
    }
    return 0;
}

// The same, whether that became true (set) or false.
int IsBossShotUnbrokenChanged(int set) {
    CommandQuest* quest = g_1415681b8;
    if (IsBossKind(quest->GetKind())) {
        CommandCate* cate = quest->m_cate968;
        if (cate != nullptr && cate->m_isShotOver08) {
            if (set) {
                if (!cate->m_wasShotUnbroken0c && cate->m_isShotUnbroken08) {
                    return 1;
                }
            } else {
                if (cate->m_wasShotUnbroken0c && !cate->m_isShotUnbroken08) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

// Whether a large shot has just hit the boss (set), or that has just ended.
int IsBossHitByShotChanged(int set) {
    CommandQuest* quest = g_1415681b8;
    if (IsBossKind(quest->GetKind())) {
        CommandCate* cate = quest->m_cate968;
        if (cate != nullptr) {
            if (set) {
                if (!cate->m_wasHitByShot0c && cate->m_isHitByShot08) {
                    return 1;
                }
            } else {
                if (cate->m_wasHitByShot0c && !cate->m_isHitByShot08) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

// Whether the guard of this stage has just come into the battle (set) or has just
// been beaten; styles 4 and 5.
int IsGuardActiveChanged(int stage, int set) {
    if (g_1415681b8 != nullptr && g_1415681b8->m_stylea10 != nullptr) {
        EventCast* guard = g_1415681b8->m_stylea10->FindGuard(stage);
        if (guard != nullptr) {
            if (set) {
                return !(guard->m_snapFlags468 & 0x2000) && (guard->m_flagWord2f8 & 0x2000);
            }
            return (guard->m_flagWord2f8 & 0x2000) && !(guard->m_snapFlags468 & 2) && (guard->m_flagWord2f8 & 2);
        }
    }
    return 0;
}

// Whether HasStyleGuards has just become true (set) or false.
int HasStyleGuardsChanged(int set) {
    CommandQuest* quest = g_1415681b8;
    if (IsBossKind(quest->GetKind())) {
        CommandStyleFlags* style = reinterpret_cast<CommandStyleFlags*>(quest->m_stylea00);
        if (style != nullptr && !style->m_isRunning08) {
            if (set) {
                if (!style->m_hadGuards0c && style->m_hasGuards08) {
                    return 1;
                }
            } else {
                if (style->m_hadGuards0c && !style->m_hasGuards08) {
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
