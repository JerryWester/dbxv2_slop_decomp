#include "Game/Quest/Event/ChangeFade.h"
#include "Game/Quest/Event/ChangeView.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {

namespace Event {

// GUESS: names. The default fade times: two seconds each, in frames.
static float s_fadeOutTime = SecondsToFrames(2.0f);
static float s_fadeInTime = SecondsToFrames(2.0f);

ChangeFade::ChangeFade() : m_fadeOut20(s_fadeOutTime), m_fadeIn24(s_fadeInTime) {
    m_type10 = 0;
    m_name18 = nullptr;
    m_player08 = -1;
    m_value0c = -1;
    m_skill28 = -1;
    m_motion2c = -1;
}

ChangeFade::~ChangeFade() {
}

void ChangeFade::vf09() {
    if (g_1415681b8 != nullptr) {
        g_1415681b8->SetWait(0.0f);
    }
}

void ChangeFade::ApplySkills(ChangeChara* chara) {
    if (chara == nullptr) {
        return;
    }
    if (m_skill28 >= 0) {
        chara->SetSkill(m_skill28);
    }
    if (m_motion2c >= 0) {
        chara->SetMotion(m_motion2c);
    }
}

int ChangeFade::vf01(ChangeChara* chara) {
    if (g_1415681c0 != nullptr && m_player08 >= 0 && m_value0c != -1 && !g_1415681c0->IsPaused() &&
        chara != nullptr && chara->m_player44 == m_player08) {
        return 1;
    }
    return 0;
}

int ChangeFade::vf02(ChangeChara* chara, int target) {
    ChangeArea* area = g_1415681c0->m_area4a68;
    if (chara != nullptr && area != nullptr) {
        int current = area->m_area928;
        if (current == chara->GetArea()) {
            return 1;
        }
    }
    return 0;
}

int ChangeFade::vf11(ChangeChara* chara) {
    ChangeQuestSystem* quest = g_1415681b8;
    if (quest == nullptr) {
        return 1;
    }
    if (quest->IsRunning()) {
        quest->SetMode(0x2a);
        if (chara == nullptr || m_motion2c < 0) {
            return 1;
        }
        ChangeMotion& motion = chara->m_motion11d0;
        if (m_motion2c == motion.m_idb8 && motion.IsPlaying()) {
            return 1;
        }
        if (m_motion2c != chara->m_motion11d0.m_idb8) {
            return 1;
        }
    }
    return 0;
}

int ChangeFade::vf05(ChangeChara* chara) {
    if (g_1415681b8 != nullptr) {
        return g_1415681b8->IsFading();
    }
    return 1;
}

void ChangeFade::vf10(ChangeChara* chara) {
    int type = m_type10;
    unsigned int color = g_1414c1db8;
    switch (type) {
    case 0:
        color = g_1414c1db8;
        break;
    case 1:
        color = g_1414c1dbc;
        break;
    case 2:
        color = g_1414c1db8;
        break;
    case 3:
        color = g_1414c1dbc;
        break;
    }
    ChangeColor fade(color);
    if (g_1415681b8 != nullptr) {
        g_1415681b8->FadeOut(fade, m_fadeOut20, 0x3f);
    }
    ApplyName();
    ApplySkills(chara);
    ChangeQuestChara* quest_chara = FindQuestChara(chara);
    if (quest_chara != nullptr) {
        quest_chara->Reset();
    }
}

void ChangeFade::vf04(ChangeChara* chara) {
    int type = m_type10;
    unsigned int color = g_1414c1db8;
    if (type == 2 || type == 3) {
        color = g_1414c1dbc;
    }
    ChangeQuestSystem* quest = g_1415681b8;
    if (quest != nullptr) {
        quest->FadeIn(ChangeColor(color), m_fadeIn24, 0x3f);
    }
}

void ChangeFade::Setup(int player, int value, const char* name, int type, float fade_out,
                       float fade_in, int skill, int motion) {
    m_player08 = player;
    m_value0c = value;
    m_name18 = name;
    m_type10 = type;
    m_fadeOut20 = fade_out >= 0.0f ? SecondsToFrames(fade_out) : s_fadeOutTime;
    m_fadeIn24 = fade_in >= 0.0f ? SecondsToFrames(fade_in) : s_fadeInTime;
    m_skill28 = skill;
    m_motion2c = motion;
}

void ChangeFade::vf12() {
    m_player08 = -1;
    m_value0c = -1;
}

void ChangeFade::ApplyName() {
    if (static_cast<unsigned int>(m_player08) >= 14) {
        return;
    }
    ChangeChara* chara = g_1415681c0->m_players3a58[m_player08];
    if (chara == nullptr) {
        return;
    }
    ChangeQuestChara* quest_chara = FindQuestChara(chara);
    if (quest_chara == nullptr) {
        return;
    }
    if (m_name18 != nullptr) {
        quest_chara->SetName(m_name18, 1);
    } else {
        quest_chara->SetNameId(m_value0c, 1);
    }
}

}  // namespace Event
}  // namespace Quest
}  // namespace Game
}  // namespace XG
