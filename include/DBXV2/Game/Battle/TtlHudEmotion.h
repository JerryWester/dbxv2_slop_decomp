#pragma once
#include "Eva/EmMath.h"
#include "Game/Battle/HudText.h"
#include "Game/Sprite/Sprite.h"

namespace XG {
namespace Game {
namespace Battle {

// The menu of four emotions in a figure battle: opened with a held button, one
// is chosen with a direction and played on both machines (vtable 0x14111d090).
// Setup, Show and Hide write "Setup", "Start" and "Stop" to the log. GUESS:
// the other names.
class TtlHudEmotion {
public:
    TtlHudEmotion();           // 0x1408785a0
    virtual ~TtlHudEmotion();  // 0x140878670

    void DrawTexts(Eva::EmDrawContext* context);  // 0x140878730
    void Draw();                                  // 0x140878790
    void Release();                               // 0x140878910
    int IsShown() const;                          // 0x1408789a0
    void Reset();                                 // 0x1408789b0
    void SetEnabled(int enabled);                 // 0x140878c80
    void Setup(void* provider, void* auxiliary);  // 0x140878cb0
    void Hide();                                  // 0x140878e30
    void Update(float seconds);                   // 0x140878f00

private:
    static const unsigned int kSpriteCount = 17;
    static const unsigned int kTextCount = 4;
    // 0 to 3 are the buttons, 4 to 7 the emotions, 8 to 11 the chosen one, 12
    // gives the place of the menu and 13 to 16 those of the texts.
    enum Part { PART_LAST_ICON = 7, PART_EMOTION = 4, PART_CHOSEN = 8, PART_PLACE = 12, PART_TEXT = 13 };
    enum State { STATE_OPEN, STATE_SHOWN, STATE_CLOSE, STATE_HIDDEN };
    enum Input { INPUT_OFF, INPUT_CLOSED, INPUT_OPENED, INPUT_CHOSEN };

    void ChangeState(unsigned int state);
    void SetState(unsigned int state);  // 0x1408789d0
    void UpdatePosition();              // 0x140878fa0
    void UpdateState(float seconds);    // 0x140879000
    void UpdateInput();                 // 0x140879330

    int m_setup10;
    int m_input14;
    unsigned int m_state18;
    int m_chosen1c;  // or -1
    Sprite::Sprite* m_sprites20[kSpriteCount];
    Eva::EmVector m_positionb0;
    float m_framec0;
    HudText m_textsc8[kTextCount];
    int m_texts_set288;
};
static_assert(sizeof(TtlHudEmotion) == 0x290, "element size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
