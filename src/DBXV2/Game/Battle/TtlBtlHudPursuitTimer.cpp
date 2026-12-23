#include "XG/Heap.h"
#include "Game/Battle/TtlBtlHudPursuitTimer.h"

#include "Eva/EmMath.h"
#include "Eva/EmSprite.h"

namespace XG {
namespace Game {
namespace Battle {

inline void TtlBtlHudPursuitTimer::Release() {
    m_setup08 = 0;
    for (Sprite::Sprite*& sprite : m_sprites18) {
        if (sprite != nullptr) {
            delete sprite;
            sprite = nullptr;
        }
    }
}

TtlBtlHudPursuitTimer::TtlBtlHudPursuitTimer()
    : m_setup08(0),
      m_frame0c(0.0f),
      m_state10(STATE_HIDDEN),
      m_sprites18(),
      m_nodes40(),
      m_seconds68(0.0f),
      m_digits6c(),
      m_runs80(0),
      m_paused84(0) {
    for (Sprite::Sprite*& sprite : m_sprites18) sprite = nullptr;
    for (float& digit : m_digits6c) digit = -1.0f;
    Release();
    Reset();
}

TtlBtlHudPursuitTimer::~TtlBtlHudPursuitTimer() {
    Release();
}

// 0x14088e000 when it is called. Only the first sprite is hidden with the frame; the fader hides the digits.
__forceinline void TtlBtlHudPursuitTimer::ChangeState(int state) {
    if (state == m_state10) return;
    m_state10 = state;
    int paused = 1;
    int visible = 0;
    float frame = 0.0f;
    switch (state) {
        case STATE_HIDDEN:
            frame = 0.0f;
            paused = 1;
            visible = 0;
            break;
        case STATE_OPEN:
            paused = 0;
            visible = 1;
            break;
        case STATE_SHOWN:
            frame = 20.0f;
            visible = 1;
            break;
        case STATE_CLOSE:
            frame = 100.0f;
            paused = 0;
            visible = 1;
            break;
    }
    if (state == STATE_HIDDEN) {
        if (Sprite::Sprite* sprite = m_sprites18[PART_FRAME]) {
            sprite->SetFrame(frame);
            sprite->SetPaused(paused);
            sprite->SetVisible(visible);
        }
    } else {
        for (Sprite::Sprite*& sprite : m_sprites18) {
            sprite->SetFrame(frame);
            sprite->SetPaused(paused);
            sprite->SetVisible(visible);
        }
    }
    m_frame0c = frame;
}

void TtlBtlHudPursuitTimer::Draw() {
    if (m_fader58.IsHidden()) return;
    for (int i = 0; i < PART_COUNT; ++i) {
        Sprite::Sprite* sprite = m_sprites18[i];
        if (sprite == nullptr) continue;
        const float alpha = i == PART_FRAME ? 1.0f : m_fader58.GetAlpha();
        const int node = m_nodes40[i];
        if (node < 0) continue;
        Eva::EmVector position = Eva::EmMathConst::vZero;
        Eva::EmColor32 fade(0);
        float digit = -1.0f;
        if (i >= PART_POINT && i <= PART_HUNDREDTHS) digit = m_digits6c[i];
        sprite->Draw(node, -1.0f, digit, -1.0f, -1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, alpha, nullptr, &position.x, &fade,
                     0, nullptr);
    }
}

int TtlBtlHudPursuitTimer::IsOver() const {
    return m_seconds68 == 0.0f;
}

void TtlBtlHudPursuitTimer::Hide(int at_once) {
    if (at_once) {
        m_fader58.Reset();
        SetState(STATE_HIDDEN);
    } else {
        m_fader58.FadeOut();
        ChangeState(STATE_CLOSE);
    }
}

void TtlBtlHudPursuitTimer::Reset() {
    m_fader58.Reset();
    m_seconds68 = 0.0f;
}

void TtlBtlHudPursuitTimer::Setup(void* provider, void* auxiliary) {
    if (m_setup08) return;
    for (int i = 0; i < PART_COUNT; ++i) {
        if (m_sprites18[i] == nullptr) {
            Sprite::Sprite* sprite = new (nullptr, -1, nullptr) Sprite::Sprite();
            sprite->Bind(provider, auxiliary);
            sprite->SetFrame(0.0f);
            sprite->SetPaused(1);
            sprite->SetVisible(0);
            m_sprites18[i] = sprite;
        }
    }
    m_nodes40[PART_FRAME] = 12;
    m_nodes40[PART_POINT] = 8;
    m_nodes40[PART_SECONDS] = 9;
    m_nodes40[PART_TENTHS] = 10;
    m_nodes40[PART_HUNDREDTHS] = 11;
    m_setup08 = 1;
}

void TtlBtlHudPursuitTimer::Show(float seconds) {
    m_fader58.FadeIn();
    SetSeconds(seconds);
    ChangeState(STATE_OPEN);
}

void TtlBtlHudPursuitTimer::Start() {
    m_runs80 = 1;
}

void TtlBtlHudPursuitTimer::Update(float seconds) {
    m_fader58.Update(seconds);
    const float frames = seconds * 60.0f;
    switch (m_state10) {
        case STATE_OPEN:
            m_frame0c += frames;
            if (m_frame0c >= 20.0f) ChangeState(STATE_SHOWN);
            break;
        case STATE_CLOSE:
            m_frame0c += frames;
            if (m_frame0c >= 110.0f) SetState(STATE_HIDDEN);
            break;
    }
    if (m_fader58.IsHidden() && m_state10 == STATE_HIDDEN) return;
    if (m_runs80 && !m_paused84) SetSeconds(m_seconds68 - seconds);
    for (Sprite::Sprite* sprite : m_sprites18) {
        if (sprite != nullptr) sprite->UpdateFrame();
    }
}

void TtlBtlHudPursuitTimer::SetState(int state) {
    ChangeState(state);
}

void TtlBtlHudPursuitTimer::SetSeconds(float seconds) {
    if (seconds < 0.0f) {
        seconds = 0.0f;
    } else {
        seconds = seconds < 9.99f ? seconds : 9.99f;
    }
    m_seconds68 = seconds;
    m_digits6c[PART_POINT] = 0.0f;
    const float whole = static_cast<float>(static_cast<int>(seconds));
    m_digits6c[PART_SECONDS] = whole;
    float rest = (seconds - whole) * 10.0f;
    const float tenths = static_cast<float>(static_cast<int>(rest));
    m_digits6c[PART_TENTHS] = tenths;
    rest = (rest - tenths) * 10.0f;
    m_digits6c[PART_HUNDREDTHS] = static_cast<float>(static_cast<int>(rest));
    if (Sprite::Sprite* sprite = m_sprites18[PART_SECONDS]) {
        sprite->SetFrame(0.0f);
        sprite->SetPaused(1);
        sprite->SetVisible(1);
    }
    if (Sprite::Sprite* sprite = m_sprites18[PART_TENTHS]) {
        sprite->SetFrame(0.0f);
        sprite->SetPaused(1);
        sprite->SetVisible(1);
    }
    if (Sprite::Sprite* sprite = m_sprites18[PART_HUNDREDTHS]) {
        sprite->SetFrame(0.0f);
        sprite->SetPaused(1);
        sprite->SetVisible(1);
    }
    if (Sprite::Sprite* sprite = m_sprites18[PART_POINT]) {
        sprite->SetPaused(1);
        sprite->SetVisible(1);
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
