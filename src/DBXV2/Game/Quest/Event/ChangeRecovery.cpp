#include "Game/Quest/Event/ChangeRecovery.h"
#include "Game/Quest/Event/ChangeView.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {

// GUESS: names. The character's health and ki gauges.
struct RecoveryGauge {
    void Refill();   // sub_14010b300 (+0x1cf0)
    void Refill2();  // sub_14010b2f0 (+0x1d04)
};

// GUESS: names. The battle camera and its manager.
struct RecoveryCamera {
    virtual void vf00() = 0;
    virtual void Release() = 0;  // [1]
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
    virtual void Reset(int screen) = 0;  // [26]
};

struct RecoveryCameraManager {
    int IsLocked(int screen);                  // sub_1400b9260
    RecoveryCamera* GetCamera(int screen);     // sub_1400b9ec0
};
extern RecoveryCameraManager* g_14157f168;

namespace Event {

// GUESS: names. The default fade times: two seconds each, in frames.
static float s_fadeOutTime = SecondsToFrames(2.0f);
static float s_fadeInTime = SecondsToFrames(2.0f);

ChangeRecovery::ChangeRecovery() : m_fadeOut20(s_fadeOutTime), m_fadeIn24(s_fadeInTime) {
    m_type10 = 0;
    m_name18 = nullptr;
    m_player08 = -1;
    m_value0c = -1;
    m_skill28 = -1;
    m_motion2c = -1;
}

ChangeRecovery::~ChangeRecovery() {
}

void ChangeRecovery::vf10(ChangeChara* chara) {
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
    reinterpret_cast<RecoveryGauge*>(reinterpret_cast<char*>(chara) + 0x1cf0)->Refill();
    reinterpret_cast<RecoveryGauge*>(reinterpret_cast<char*>(chara) + 0x1d04)->Refill2();
    RecoveryCameraManager* cameras = g_14157f168;
    if (cameras != nullptr && !cameras->IsLocked(0)) {
        RecoveryCamera* camera = cameras->GetCamera(0);
        if (camera != nullptr) {
            camera->Reset(0);
            camera->Release();
        }
    }
    ChangeQuestChara* quest_chara = FindQuestChara(chara);
    if (quest_chara != nullptr) {
        quest_chara->Reset();
    }
}

void ChangeRecovery::Setup(int player, int value, const char* name, int type, float fade_out,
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

}  // namespace Event
}  // namespace Quest
}  // namespace Game
}  // namespace XG
