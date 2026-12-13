#pragma once
#include "Game/Common/FrameTiming.h"
#include "Game/Quest/ChangeEvent.h"

namespace XG {
namespace Game {
namespace Quest {

// GUESS: names. Local views of the battle and quest objects the quest change
// events (ChangeFade, ChangeRecovery) use; only the members they touch.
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

// GUESS: names. The fade colours (white, black).
extern unsigned int g_1414c1db8;
extern unsigned int g_1414c1dbc;

namespace Event {

// GUESS: an inlined helper. Seconds to frames, through 16.16 fixed point.
inline float SecondsToFrames(float seconds) {
    int fixed = static_cast<int>(Common::GetNominalFrameRate() * seconds * 65536.0f);
    return static_cast<float>(fixed & 0xffff) * (1.0f / 65536.0f) + static_cast<float>(fixed >> 16);
}

}  // namespace Event
}  // namespace Quest
}  // namespace Game
}  // namespace XG
