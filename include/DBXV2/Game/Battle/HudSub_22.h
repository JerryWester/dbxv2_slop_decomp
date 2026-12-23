#pragma once
#include "Game/Battle/HudText.h"
#include "Game/Common/Message/File.h"
#include "Game/Sprite/Sprite.h"

namespace XG {
namespace Game {
namespace Battle {

// Member of HudCockpit without RTTI: a message with a button next to it that
// slides in, waits and slides out again. The message has two styles; the second
// one shows a gray text. GUESS: all names.
class HudSub_22 {
public:
    enum Style { STYLE_NORMAL, STYLE_GRAY, STYLE_NUM };
    enum Phase { PHASE_NONE = -1, PHASE_ENTER, PHASE_WAIT, PHASE_LEAVE, PHASE_CLOSE, PHASE_NUM };

    HudSub_22();   // 0x1401c3d90
    ~HudSub_22();  // 0x1401c3eb0

    void DrawTexts(Eva::EmDrawContext* context);  // 0x1401c3f30
    void DrawSprites();                           // 0x1401c3f80
    int IsPhaseDone();                            // 0x1401c4060
    void Play(int style, int phase);              // 0x1401c40f0
    void Hide();                                  // 0x1401c42b0
    void Reset();                                 // 0x1401c4380
    void SetWaitRate(float rate);                 // 0x1401c43a0, folded
    void SetSprite(int index, void* provider, void* auxiliary, int node);  // 0x1401c43b0
    void InitTexts(const Common::Message::MsgData* data);                  // 0x1401c4470
    void Update();                                                         // 0x1401c4810

private:
    // The first three sprites are played: one for each style and one for the
    // last phase. The others are places inside of them.
    enum {
        kClose = 2,
        kNormalText = 3,
        kNormalTextParent = 4,
        kNormalButton = 5,
        kNormalButtonParent = 6,
        kGrayText = 7,
        kGrayTextParent = 8,
        kGrayButton = 9,
        kGrayButtonParent = 10,
        kSprites = 11,
    };
    enum { kButton = 0x184 };  // for the markup of the button

    struct Range {
        int style;
        int phase;
        float start;
        float end;
    };
    static Range s_ranges[STYLE_NUM * PHASE_NUM];  // 0x141489000

    static int GetPlayed(int style, int phase) {
        if (phase == PHASE_CLOSE) return kClose;
        switch (style) {
        case STYLE_NORMAL: return 0;
        case STYLE_GRAY: return 1;
        }
        return -1;
    }
    void Release();
    void GetRange(int style, int phase, float* start, float* end);  // 0x1401c4cb0

    Sprite::Sprite* m_sprites00[kSprites];
    int m_nodes58[kSprites];
    HudText m_normalText88;
    HudText m_grayTextf8;
    HudText m_buttonText168;
    int m_style1d8;
    int m_phase1dc;
    float m_waitRate1e0;  // place inside of the waiting phase, 0 to 1
    int m_opaque1e4;      // only cleared
};
static_assert(sizeof(HudSub_22) == 0x1e8, "HudSub_22");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
