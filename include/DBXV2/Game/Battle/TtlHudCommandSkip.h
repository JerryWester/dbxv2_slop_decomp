#pragma once
#include "Eva/EmMath.h"
#include "Game/Battle/TtlHudText.h"
#include "Game/Sprite/Sprite.h"

namespace XG {
namespace Game {
namespace Battle {

// Shows the button that skips the fight of a figure battle (vtable
// 0x14111cbc8). Setup, Show and Hide write "Setup", "Start" and "Stop" to the
// log. GUESS: the other names.
class TtlHudCommandSkip {
public:
    TtlHudCommandSkip();           // 0x140874eb0
    virtual ~TtlHudCommandSkip();  // 0x140874f80

    void DrawTexts(Eva::EmDrawContext* context);   // 0x140875030
    void Draw();                                   // 0x140875090
    void Release();                                // 0x1408752d0
    void Reset();                                  // 0x140875360
    void Setup(void* provider, void* auxiliary);   // 0x140875380
    void Show();                                   // 0x140875500
    void Hide();                                   // 0x140875530
    void Update(float seconds);                    // 0x140875580

private:
    static const unsigned int kSpriteCount = 6;
    static const unsigned int kTextCount = 2;
    struct Position {
        Eva::EmVector m_value;
    };
    enum State { STATE_OPEN, STATE_SHOWN, STATE_CLOSE, STATE_HIDDEN };

    void SetState(unsigned int state);  // 0x140875590
    void UpdatePositions();          // 0x140875780
    void UpdateState(float seconds);  // 0x140875840

    int m_setup;                             // +0x10
    int m_unk14;                             // +0x14
    unsigned int m_state;                    // +0x18
    int m_unk1c;                             // +0x1c
    Sprite::Sprite* m_sprites[kSpriteCount];  // +0x20
    Position m_positions[kTextCount];        // +0x50 of the texts
    float m_frame;                           // +0x70
    TtlHudText m_texts[kTextCount];          // +0x78
    int m_texts_set;                         // +0x158
};
static_assert(sizeof(TtlHudCommandSkip) == 0x160, "element size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
