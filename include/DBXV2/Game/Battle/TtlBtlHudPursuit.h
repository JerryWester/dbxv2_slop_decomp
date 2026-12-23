#pragma once
#include "Eva/EmMath.h"
#include "Game/Sprite/Sprite.h"

namespace XG {
namespace Game {
namespace Battle {

// The row of up to five buttons of a pursuit attack: which one is due, which
// were hit or missed, and the count before the start (vtable 0x14111e3a8).
// GUESS: all names but that of the class.
class TtlBtlHudPursuit {
public:
    enum { BUTTON_COUNT = 5 };

    TtlBtlHudPursuit();           // 0x14088c4b0
    virtual ~TtlBtlHudPursuit();  // 0x14088c7e0

    void Draw();                                             // 0x14088c8e0
    int IsNotFinishing() const;                              // 0x14088ca90
    int IsHidden() const;                                    // 0x14088caa0
    int IsCountOver() const;                                 // 0x14088cab0
    int IsCurrentJudged() const;                             // 0x14088cae0
    int IsShown() const;                                     // 0x14088cb10
    void Finish();                                           // 0x14088cb20
    void Hide(int at_once);                                  // 0x14088cc00
    void Reset();                                            // 0x14088cd70
    void SetCurrent(int index);                              // 0x14088cea0
    void Judge(int index, int hit);                          // 0x14088cee0
    void Setup(void* provider, void* auxiliary);             // 0x14088cf90
    void Show(const unsigned int (*buttons)[BUTTON_COUNT]);  // 0x14088d170
    void StartCount();                                       // 0x14088d350
    void Update(float seconds);                              // 0x14088d3a0

private:
    enum State { STATE_HIDDEN, STATE_OPEN, STATE_SHOWN, STATE_FINISH, STATE_FINISHED, STATE_CLOSE };
    enum ButtonState {
        BUTTON_NONE, BUTTON_APPEAR, BUTTON_WAIT, BUTTON_DUE, BUTTON_JUDGE, BUTTON_JUDGED, BUTTON_LEAVE
    };
    // 0 to 5 belong to the frame and the buttons, 6 to 10 to the flashes.
    enum Part {
        PART_BUTTON = 1,
        PART_LAST_BUTTON = 5,
        PART_FLASH = 6,
        PART_LAST_FLASH = 10,
        PART_PLACES = 11,
        PART_COUNTDOWN = 12,
        PART_COUNT = 13,
        OPEN_PARTS = 6
    };

    struct Button {
        Eva::EmVector position;
        float icon10;   // the frame of the picture of the button
        float frame14;
        int state18;
        int node1c;
        int hit20;

        Button() : position(Eva::EmMathConst::vZero), icon10(0.0f), frame14(0.0f), state18(BUTTON_NONE), node1c(-1), hit20(0) {}
        void Reset() {
            icon10 = 0.0f;
            frame14 = 0.0f;
            state18 = BUTTON_NONE;
            node1c = -1;
            hit20 = 0;
        }
        void Set(float frame, int node, int state) {
            frame14 = frame;
            node1c = node;
            state18 = state;
        }
        void Judge(int hit) {
            if (state18 == BUTTON_WAIT || state18 == BUTTON_DUE) {
                state18 = BUTTON_JUDGE;
                frame14 = 0.0f;
                hit20 = hit;
                node1c = hit ? 9 : 11;
            }
        }
    };
    struct Flash {
        Eva::EmVector position;
        float frame10;

        Flash() : position(Eva::EmMathConst::vZero), frame10(0.0f) {}
        void Reset() { frame10 = 0.0f; }
    };

    void Release();
    void SetParts(float frame, int paused, int visible);
    void ChangeState(int state);
    void JudgeButton(int index, int hit);   // 0x14088d590
    void UpdateState(float seconds);        // 0x14088d600

    int m_setup10;
    int m_hides_buttons14;  // GUESS: only cleared in this unit
    float m_frame18;
    int m_state1c;
    Sprite::Sprite* m_sprites20[PART_COUNT];
    int m_nodes88[PART_COUNT];
    Button m_buttonsc0[BUTTON_COUNT];
    Flash m_flashes1b0[BUTTON_COUNT];
    int m_current250;
};
static_assert(sizeof(TtlBtlHudPursuit) == 0x260, "element size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
