#pragma once
#include "Game/Battle/TtlHudFader.h"
#include "Game/Sprite/Sprite.h"

namespace XG {
namespace Game {
namespace Battle {

// The countdown of a pursuit attack: a frame that opens and closes, and the
// seconds that are left with two decimals (vtable 0x14111e430). GUESS: all
// names but that of the class.
class TtlBtlHudPursuitTimer {
public:
    TtlBtlHudPursuitTimer();           // 0x14088d870
    virtual ~TtlBtlHudPursuitTimer();  // 0x14088d970

    void Draw();                                  // 0x14088da80
    int IsOver() const;                           // 0x14088dbd0
    void Hide(int at_once);                       // 0x14088dbf0
    void Reset();                                 // 0x14088dcc0
    void Setup(void* provider, void* auxiliary);  // 0x14088dce0
    void Show(float seconds);                     // 0x14088dde0
    void Start();                                 // 0x14088de90
    void Update(float seconds);                   // 0x14088dea0

private:
    enum State { STATE_HIDDEN, STATE_OPEN, STATE_SHOWN, STATE_CLOSE };
    enum Part { PART_FRAME, PART_POINT, PART_SECONDS, PART_TENTHS, PART_HUNDREDTHS, PART_COUNT };

    void Release();
    void ChangeState(int state);
    void SetState(int state);         // 0x14088e000
    void SetSeconds(float seconds);   // 0x14088e130

    int m_setup08;
    float m_frame0c;
    int m_state10;
    Sprite::Sprite* m_sprites18[PART_COUNT];
    int m_nodes40[PART_COUNT];
    TtlHudFader m_fader58;
    float m_seconds68;                // left
    float m_digits6c[PART_COUNT];     // the frame of each part; -1 for its own
    int m_runs80;
    int m_paused84;                   // GUESS: only cleared in this unit
};
static_assert(sizeof(TtlBtlHudPursuitTimer) == 0x88, "element size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
