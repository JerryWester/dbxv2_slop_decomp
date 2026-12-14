#include "Game/Quest/Cate/QuestCharengeCategory.h"
#include "Drv/Drv.h"
#include "XG/Heap.h"
#include <string>

int xv2p_ProtectIsGbbMode();

namespace XG {
namespace Drv {
namespace Pad {

// GUESS: names. Only the members the challenge category reads.
struct Input {
    float m_stickX;
    float m_stickY;
    unsigned char m_unknown08[0x60];
    unsigned int m_buttons68;
};

}  // namespace Pad
}  // namespace Drv

namespace Game {
namespace Quest {

// GUESS: names. Views of the objects the challenge category touches.
struct CharengeTeam {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual int GetSide();  // [3]
};

struct CharengePadOwner {
    unsigned char m_unknown000[0x130];
    unsigned int m_pad130;
};
struct CharengeControl {
    unsigned char m_unknown000[0xd48];
    CharengePadOwner* m_owner;
};

struct CharengeChara {
    unsigned char m_unknown000[0x78];
    unsigned int m_flags78;
    unsigned char m_unknown07c[0x90 - 0x7c];
    CharengeTeam m_team90;
    unsigned char m_unknown098[0x4e8 - 0x98];
    CharengeControl* m_control4e8;
};

struct CharengeView {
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
    virtual CharengeChara* GetPlayer() = 0;  // [37]
};
struct CharengeMap {
    CharengeView* GetView();  // sub_1407e3290
};

struct CharengeEvents {
    void Notify(int kind);  // sub_1408043d0
};

struct CharengeQuestSystem {
    int IsPaused();  // sub_14080f770
    const char* GetQuestName(int category, int type);               // sub_1408090d0
    const char* GetQuestName(int category, int value, int type);    // sub_1408090e0
    int GetCategory() const { return m_category0a0 >= 0x13 ? 0x12 : m_category0a0; }

    unsigned char m_unknown000[0xa0];
    int m_category0a0;
    int m_type0a4;
    int m_value0a8;
    unsigned char m_unknown0ac[0x928 - 0xac];
    CharengeQuestSystem* m_data928;
    unsigned char m_unknown930[0x940 - 0x930];
    CharengeEvents* m_events940;
    unsigned char m_unknown948[0x960 - 0x948];
    CharengeMap* m_map960;
};
extern CharengeQuestSystem* g_1415681b8;

struct CharengeCombo {
    int IsHit();     // sub_1401d1080
    int IsBroken();  // sub_1401d1070
};
struct CharengeBattleHud {
    unsigned char m_unknown00000[0x21c60];
    CharengeCombo m_combo21c60;
};
struct CharengeBattleSystem {
    unsigned char m_unknown0000[0x4a58];
    CharengeBattleHud* m_hud4a58;
};
extern CharengeBattleSystem* g_1415681c0;

int IsQuestFlagSet(int flag);  // sub_140818df0

// The challenge names after the quest-name prefix, and the prefix.
extern const char* g_1414c1b00[5];
extern const char* g_1414c1b28;
// The notice sent for three combos in a row, by side.
extern const int g_14110a778[2];

namespace Cate {

int QuestCharengeCategory::FindChallengeIndex() {
    CharengeQuestSystem* quest = g_1415681b8;
    if (quest == nullptr || !xv2p_ProtectIsGbbMode()) {
        return -1;
    }
    const char* name;
    if (!IsQuestFlagSet(3)) {
        name = quest->m_data928->GetQuestName(quest->GetCategory(), quest->m_type0a4);
    } else {
        name = quest->m_data928->GetQuestName(quest->GetCategory(), quest->m_value0a8, quest->m_type0a4);
    }
    if (name == nullptr) {
        return -1;
    }
    std::string text(name);
    int position = static_cast<int>(text.find(g_1414c1b28, 0));
    if (position != -1) {
        for (int i = 0; i < 5; ++i) {
            if (static_cast<int>(text.find(g_1414c1b00[i], position)) != -1) {
                return i;
            }
        }
    }
    return -1;
}

QuestCharengeCategory::QuestCharengeCategory(int type)
    : QuestCateInterface(type), m_idleTime18(0.0f), m_combos1c(0) {
}

int QuestCharengeCategory::IsType15() const {
    return m_type10 == 15;
}

void QuestCharengeCategory::vf06(float delta) {
    if (m_type10 == 0) {
        return;
    }
    CharengeQuestSystem* quest = g_1415681b8;
    if (quest == nullptr || quest->m_map960 == nullptr) {
        return;
    }
    CharengeView* view = quest->m_map960->GetView();
    if (view == nullptr) {
        return;
    }
    CharengeChara* player = view->GetPlayer();
    if (player == nullptr) {
        return;
    }
    CharengeEvents* events = quest->m_events940;
    if (events == nullptr) {
        return;
    }
    CharengeControl* control = player->m_control4e8;
    if (control != nullptr && control->m_owner != nullptr) {
        const Drv::Pad::Input* input = &Drv::Pad::GetInput(control->m_owner->m_pad130);
        if (input != nullptr) {
            int moved = 0;
            if (input->m_stickX > 0.05f || input->m_stickX < -0.05f) {
                moved = 1;
            }
            if (input->m_stickY > 0.05f || input->m_stickY < -0.05f) {
                moved = 1;
            }
            if (input->m_buttons68 != 0 || moved) {
                m_idleTime18 = 0.0f;
            }
        }
    }
    if (!quest->IsPaused() && (~(player->m_flags78 >> 4) & 1)) {
        m_idleTime18 += delta;
    }
    if (m_idleTime18 > 25.0f) {
        m_idleTime18 = 0.0f;
        events->Notify(9);
    }
    CharengeBattleSystem* battle = g_1415681c0;
    if (battle == nullptr || battle->m_hud4a58 == nullptr) {
        return;
    }
    CharengeCombo* combo = &battle->m_hud4a58->m_combo21c60;
    if (combo->IsHit()) {
        ++m_combos1c;
    }
    if (combo->IsBroken()) {
        m_combos1c = 0;
    }
    if (m_combos1c >= 3) {
        m_combos1c = 0;
        events->Notify(g_14110a778[player->m_team90.GetSide() & 1]);
    }
}

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
