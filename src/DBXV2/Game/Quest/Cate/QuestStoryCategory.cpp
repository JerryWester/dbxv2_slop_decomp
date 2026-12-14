#include "Game/Quest/Cate/QuestStoryCategory.h"
#include "Game/Common/ScrFade.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {

// GUESS: names. Views of the quest objects the story category touches.
struct StoryStats {
    int GetLevel();             // sub_1407e61d0
    void SetAttack(float rate);    // sub_1407e6450
    void SetKiAttack(float rate);  // sub_1407e64e0
    void SetStrike(float rate);    // sub_1407e6500
    void SetBlast(float rate);     // sub_1407e6520
    void SetHealth(float rate);    // sub_1401c43a0
    void SetDefense(float rate);   // sub_1407e64d0
    void SetKiDefense(float rate); // sub_1407e64f0
    void SetGuard(float rate);     // sub_1407e6510
};

struct StoryChara {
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
    virtual void SetHudVisible(int visible) = 0;  // [29]
    virtual void vf30() = 0;
    virtual void vf31() = 0;
    virtual void vf32() = 0;
    virtual void vf33() = 0;
    virtual void vf34() = 0;
    virtual void vf35() = 0;
    virtual void vf36() = 0;
    virtual void vf37() = 0;
    virtual void vf38() = 0;
    virtual void Refresh(int mode) = 0;  // [39]

    unsigned char m_unknown008[0x38];
    StoryStats m_stats40;
    unsigned char m_unknown041[0x2f8 - 0x41];
    unsigned int m_flags2f8;
    unsigned char m_unknown2fc[0x358 - 0x2fc];
    int m_value358;
};
StoryChara* FindQuestChara(void* battle_chara);  // sub_1408147f0

struct StoryBattleChara {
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
    virtual void vf39() = 0;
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
    virtual int IsDead() = 0;  // [62]
    virtual void vf63() = 0;
    virtual void vf64() = 0;
    virtual int IsHidden() = 0;  // [65]
};

struct StoryBattleSystem {
    unsigned char m_unknown0000[0x3a58];
    StoryBattleChara* m_players3a58[14];
};
extern StoryBattleSystem* g_1415681c0;

struct StoryTalk {
    int IsActive(int kind);  // sub_1407b6550
};
struct StoryEventManager {
    StoryTalk* GetTalk();  // sub_140804860
};
struct StoryMap {
    int GetCount();                  // sub_1407e2eb0
    StoryChara* GetPlayer(int index);  // sub_1407e2e30
    unsigned int GetObjectCount();   // sub_1407e35b0
    StoryChara* GetObject(int index);  // sub_1407e3530
};

struct StoryQuestSystem {
    // GUESS: names. Quest state bits at +0xc8.
    int IsSubjugation() const { return (m_flagsC8 >> 4) & 1; }
    int IsHudHidden() const { return (m_flagsC8 >> 12) & 1; }
    bool IsBusy() const { return (m_flagsC8 & 0x40020000) != 0; }

    unsigned char m_unknown000[0xc8];
    unsigned long long m_flagsC8;
    unsigned char m_unknown0d0[0x940 - 0xd0];
    StoryEventManager* m_events940;
    unsigned char m_unknown948[0x960 - 0x948];
    StoryMap* m_map960;
};
extern StoryQuestSystem* g_1415681b8;

struct StoryMenu {
    int IsOpen() const;  // ICF 0x1400431a0 (the int at +0x0c)
};
extern StoryMenu* g_1415681e0;
extern Common::ScrFade* g_141568230;

// GUESS: names. The save/system object and its raid progress.
struct StoryRaid {
    void Start(int index, int fresh);  // sub_1408378f0
};
struct StorySystem {
    StoryRaid* GetRaid();         // ICF 0x140251ba0
    bool IsCleared(int index);    // sub_140833fc0
};
StorySystem* GetStorySystem(void* root);  // ICF 0x14004b9b0
extern void* g_141568310;

int IsLevelScaledQuest();  // sub_140816d00
int GetPlayerCount();      // sub_140815fa0

namespace Cate {

QuestStoryCategory::QuestStoryCategory(int type) : QuestCateInterface(type) {
}

QuestStoryCategory::~QuestStoryCategory() {
}

void QuestStoryCategory::vf17() {
    if (g_1415681b8 == nullptr || !g_1415681b8->IsSubjugation()) {
        return;
    }
    switch (m_type10) {
    case 0x60:
        StartSubjugationRaid(1, 0);
        break;
    case 0x61:
        StartSubjugationRaid(0, 1);
        break;
    }
}

void QuestStoryCategory::vf05() {
    if (IsLevelScaledQuest()) {
        ScaleEnemiesToLevel();
    }
}

void QuestStoryCategory::vf06(float delta) {
    StoryBattleSystem* battle = g_1415681c0;
    if (battle == nullptr) {
        return;
    }
    StoryQuestSystem* quest = g_1415681b8;
    if (quest == nullptr) {
        return;
    }
    Common::ScrFade* fade = g_141568230;
    if (fade == nullptr) {
        return;
    }
    StoryMenu* menu = g_1415681e0;
    if (menu == nullptr) {
        return;
    }
    for (int i = 0; i < GetPlayerCount(); ++i) {
        if (static_cast<unsigned int>(i) >= 14) {
            continue;
        }
        StoryBattleChara* chara = battle->m_players3a58[i];
        if (chara == nullptr) {
            continue;
        }
        StoryChara* quest_chara = FindQuestChara(chara);
        if (quest_chara == nullptr) {
            continue;
        }
        int visible;
        if (quest->IsHudHidden() || fade->IsDrawable() || menu->IsOpen() ||
            quest->IsBusy()) {
            visible = 0;
        } else {
            if (quest->m_events940 != nullptr) {
                StoryTalk* talk = quest->m_events940->GetTalk();
                if (talk != nullptr && talk->IsActive(2)) {
                    continue;
                }
            }
            if (chara->IsDead() || chara->IsHidden()) {
                continue;
            }
            visible = 1;
        }
        quest_chara->SetHudVisible(visible);
    }
}

void QuestStoryCategory::ScaleEnemiesToLevel() {
    StoryQuestSystem* quest = g_1415681b8;
    if (quest->m_map960 == nullptr || quest->m_map960->GetCount() <= 1) {
        return;
    }
    StoryChara* player = quest->m_map960->GetPlayer(1);
    if (player == nullptr) {
        return;
    }
    int level = player->m_stats40.GetLevel();
    if (quest->m_map960 == nullptr) {
        return;
    }
    unsigned int count = quest->m_map960->GetObjectCount();
    for (unsigned int i = 0; i < count; ++i) {
        if (quest->m_map960 == nullptr) {
            continue;
        }
        StoryChara* object = quest->m_map960->GetObject(i);
        if (object == nullptr || !(object->m_flags2f8 & 0x20) || object->m_value358 != 0) {
            continue;
        }
        int object_level = object->m_stats40.GetLevel();
        int diff = level - object_level;
        diff = diff > 0 ? diff : 0;
        diff = diff < 10 ? diff : 10;
        float scale = static_cast<float>(diff * 5) * 0.01f;
        scale = scale > 1.0f ? 1.0f : scale;
        scale = scale < 0.0f ? 0.0f : scale;
        float offense = 1.0f - scale * 0.5f;
        float defense = scale + 1.0f;
        if (level <= object_level) {
            offense = 1.0f;
            defense = 1.0f;
        }
        if (offense >= 0.0f) {
            object->m_stats40.SetAttack(offense);
        }
        if (offense >= 0.0f) {
            object->m_stats40.SetKiAttack(offense);
        }
        if (offense >= 0.0f) {
            object->m_stats40.SetStrike(offense);
        }
        if (offense >= 0.0f) {
            object->m_stats40.SetBlast(offense);
        }
        if (defense >= 0.0f) {
            object->m_stats40.SetHealth(defense);
        }
        if (defense >= 0.0f) {
            object->m_stats40.SetDefense(defense);
        }
        if (defense >= 0.0f) {
            object->m_stats40.SetKiDefense(defense);
        }
        if (defense >= 0.0f) {
            object->m_stats40.SetGuard(defense);
        }
        object->Refresh(0);
    }
}

void QuestStoryCategory::StartSubjugationRaid(int first, int second) {
    StorySystem* system = GetStorySystem(g_141568310);
    StoryRaid* raid = system->GetRaid();
    raid->Start(first, !system->IsCleared(second));
}

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
