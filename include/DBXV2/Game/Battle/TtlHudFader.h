#pragma once

namespace XG {
namespace Game {
namespace Battle {

// Blends the parts of a battle display in and out (vtable 0x14111d120).
// GUESS: all names but that of the class.
class TtlHudFader {
public:
    enum State { STATE_HIDDEN, STATE_FADE_IN, STATE_SHOWN, STATE_FADE_OUT };

    TtlHudFader();                // 0x1408795e0
    virtual ~TtlHudFader();       // 0x140879600
    void Reset();                 // 0x140879650
    void Update(float seconds);   // 0x140879660

    void FadeIn() {
        if (m_state08 == STATE_HIDDEN || m_state08 == STATE_FADE_OUT) m_state08 = STATE_FADE_IN;
    }
    void FadeOut() {
        if (m_state08 == STATE_FADE_IN || m_state08 == STATE_SHOWN) m_state08 = STATE_FADE_OUT;
    }
    int IsHidden() const { return m_state08 == STATE_HIDDEN; }
    float GetAlpha() const { return m_alpha0c; }

private:
    int m_state08;
    float m_alpha0c;
};
static_assert(sizeof(TtlHudFader) == 0x10, "member size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
