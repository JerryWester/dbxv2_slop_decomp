#include "Game/Quest/Event/ChangeFade.h"
#include "Game/Common/FrameTiming.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {

// GUESS: names. Views of the battle objects the change events use.
struct ChangeQuestChara {
    void SetName(const char* name, int notify);  // sub_1407def40
    void SetNameId(int id, int notify);          // sub_1407dee50
    void Reset();                                // sub_1407dfa90
};
ChangeQuestChara* FindQuestChara(ChangeChara* chara);  // sub_1408147f0

struct ChangeArea {
    unsigned char m_unknown000[0x928];
    int m_area928;
};

struct ChangeMotion {
    int IsPlaying();  // sub_1400ef230
};

struct ChangeChara {
    void SetSkill(int skill);    // sub_1400c4570
    void SetMotion(int motion);  // sub_1400c3be0
    int GetArea();               // sub_1400c95f0

    unsigned char m_unknown0000[0x44];
    int m_player44;
    unsigned char m_unknown0048[0x11d0 - 0x48];
    ChangeMotion m_motion11d0;
    unsigned char m_unknown11d1[0x1288 - 0x11d1];
    int m_motionId1288;
};

struct ChangeBattleSystem {
    int IsPaused();  // sub_140156180

    unsigned char m_unknown0000[0x3a58];
    ChangeChara* m_players3a58[14];
    unsigned char m_unknown3ac8[0x4a68 - 0x3ac8];
    ChangeArea* m_area4a68;
};
extern ChangeBattleSystem* g_1415681c0;

// GUESS: name. A packed RGBA colour passed by reference.
struct ChangeColor {
    explicit ChangeColor(unsigned int value) : m_value(value) {}
    unsigned int m_value;
};

struct ChangeQuestSystem {
    void FadeOut(const ChangeColor& color, float frames, int flags);  // sub_1408101d0
    void FadeIn(const ChangeColor& color, float frames, int flags);   // sub_140810240
    int IsFading();                                                    // sub_14080f270
    int IsRunning();                                                   // sub_14080f230
    void SetWait(float frames);                                        // sub_140812690
    void SetMode(int mode);                                            // sub_1408126b0
};
extern ChangeQuestSystem* g_1415681b8;

// GUESS: names. The fade colours (white, black) and default fade times.
extern unsigned int g_1414c1db8;
extern unsigned int g_1414c1dbc;
extern float g_14158e4c4;
extern float g_14158e4c8;

namespace Event {

// GUESS: an inlined helper. Seconds to frames, through 16.16 fixed point.
inline float SecondsToFrames(float seconds) {
    int fixed = static_cast<int>(Common::GetNominalFrameRate() * seconds * 65536.0f);
    return static_cast<float>(fixed & 0xffff) * (1.0f / 65536.0f) + static_cast<float>(fixed >> 16);
}

ChangeFade::ChangeFade() : m_fadeOut20(g_14158e4c4), m_fadeIn24(g_14158e4c8) {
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

int ChangeFade::vf02(ChangeChara* chara) {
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
        if (m_motion2c == chara->m_motionId1288 && chara->m_motion11d0.IsPlaying()) {
            return 1;
        }
        if (m_motion2c != chara->m_motionId1288) {
            return 1;
        }
    }
    return 0;
}

int ChangeFade::vf05() {
    if (g_1415681b8 != nullptr) {
        return g_1415681b8->IsFading();
    }
    return 1;
}

void ChangeFade::vf10(ChangeChara* chara) {
    unsigned int color = g_1414c1db8;
    switch (m_type10) {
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
    if (g_1415681b8 != nullptr) {
        g_1415681b8->FadeOut(ChangeColor(color), m_fadeOut20, 0x3f);
    }
    ApplyName();
    ApplySkills(chara);
    ChangeQuestChara* quest_chara = FindQuestChara(chara);
    if (quest_chara != nullptr) {
        quest_chara->Reset();
    }
}

void ChangeFade::vf04() {
    unsigned int color = g_1414c1db8;
    if (static_cast<unsigned int>(m_type10 - 2) <= 1) {
        color = g_1414c1dbc;
    }
    if (g_1415681b8 != nullptr) {
        g_1415681b8->FadeIn(ChangeColor(color), m_fadeIn24, 0x3f);
    }
}

void ChangeFade::Setup(int player, int value, const char* name, int type, float fade_out,
                       float fade_in, int skill, int motion) {
    m_player08 = player;
    m_value0c = value;
    m_name18 = name;
    m_type10 = type;
    m_fadeOut20 = fade_out >= 0.0f ? SecondsToFrames(fade_out) : g_14158e4c4;
    m_fadeIn24 = fade_in >= 0.0f ? SecondsToFrames(fade_in) : g_14158e4c8;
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
