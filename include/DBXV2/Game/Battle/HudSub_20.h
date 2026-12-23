#pragma once
#include "Game/Battle/HudText.h"
#include "Game/Sprite/Sprite.h"

namespace XG { namespace Game {
namespace Common { namespace Message { struct MsgData; }}
namespace Battle {

// One of three texts with its own set of sprites, a member of HudCockpit.
// The caller plays it phase by phase. No RTTI. GUESS: method and member names.
class HudSub_20 {
public:
    enum { kKinds = 3 };
    enum Phase { kPhaseOpen, kPhaseShort, kPhaseNoText, kPhaseEnd, kPhases };

    HudSub_20();   // 0x1401c9440
    ~HudSub_20();  // 0x1401c95c0

    void SetupTexts(int value);                // 0x1401c9640
    void DrawCurrentText(Eva::EmDrawContext* ctx);    // 0x1401c9840
    void DrawSprites();                        // 0x1401c9860
    int GetKind();                             // 0x1401c9940
    float GetPhaseFrame(int phase);            // 0x1401c9950
    int GetPhase();                            // 0x1401c9990
    int IsPhaseFinished();                     // 0x1401c99a0
    void Play(int kind, int phase);            // 0x1401c9a40
    void Stop();                               // 0x1401c9bc0
    void Reset();                              // 0x1401c9c60
    void SetValue23c(float value);             // 0x1401c9c80
    void SetSprite(int index, void* provider, void* auxiliary, int part);  // 0x1401c9c90
    void SetMessage(const Common::Message::MsgData* message);              // 0x1401c9d50

private:
    enum { kSprites = 18 };

    void Release();

    Sprite::Sprite* m_sprites00[kSprites];  // four for each kind, then six others
    int m_parts90[kSprites];
    HudText m_textsd8[kKinds];
    const Common::Message::MsgData* m_message228;
    int m_kind230;
    int m_phase234;
    int m_text238;
    float m_value23c;
    int m_unk240;
    int m_unk244;
    void* m_unk248;  // not written here
};
static_assert(sizeof(HudSub_20) == 0x250, "member of the cockpit");
}}}
