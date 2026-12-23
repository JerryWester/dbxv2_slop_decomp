#include "XG/Heap.h"
#include "Game/Battle/TtlBtlHudPursuit.h"

#include "Game/Common/InputMgr.h"
#include "Game/Common/TtlSoundUtil.h"
#include "Game/Sprite/System.h"

extern XG::Game::Common::InputMgr* g_141568158;

namespace XG {
namespace Game {
namespace Battle {

namespace {
enum { BUTTON_80000 = 0x80000 };
enum { CUE_SHOW = 0x46, CUE_HIT, CUE_MISS, CUE_COUNT };
}

inline void TtlBtlHudPursuit::Release() {
    m_setup10 = 0;
    for (Sprite::Sprite*& sprite : m_sprites20) {
        if (sprite != nullptr) {
            delete sprite;
            sprite = nullptr;
        }
    }
}

__forceinline void TtlBtlHudPursuit::SetParts(float frame, int paused, int visible) {
    for (int i = 0; i < OPEN_PARTS; ++i) {
        Sprite::Sprite* sprite = m_sprites20[i];
        sprite->SetFrame(frame);
        sprite->SetPaused(paused);
        sprite->SetVisible(visible);
    }
}

__forceinline void TtlBtlHudPursuit::ChangeState(int state) {
    if (state == m_state1c) return;
    m_state1c = state;
    float frame = 0.0f;
    switch (state) {
        case STATE_HIDDEN:
            SetParts(frame, 1, 0);
            for (Button& button : m_buttonsc0) button.Set(frame, -1, BUTTON_NONE);
            break;
        case STATE_OPEN:
            SetParts(frame, 0, 1);
            for (Button& button : m_buttonsc0) button.Set(frame, 7, BUTTON_APPEAR);
            break;
        case STATE_SHOWN:
            frame = 20.0f;
            SetParts(frame, 1, 1);
            for (Button& button : m_buttonsc0) button.Set(frame, 7, BUTTON_WAIT);
            break;
        case STATE_FINISH:
            frame = 20.0f;
            SetParts(frame, 1, 1);
            for (Button& button : m_buttonsc0) {
                button.node1c = button.hit20 ? 12 : 13;
                button.frame14 = 0.0f;
                button.state18 = BUTTON_LEAVE;
            }
            break;
        case STATE_FINISHED:
            frame = 20.0f;
            SetParts(frame, 1, 1);
            for (Button& button : m_buttonsc0) button.Set(frame, -1, BUTTON_NONE);
            break;
        case STATE_CLOSE:
            frame = 100.0f;
            SetParts(frame, 0, 1);
            for (Button& button : m_buttonsc0) button.Set(frame, -1, BUTTON_NONE);
            break;
    }
    m_frame18 = frame;
}

TtlBtlHudPursuit::TtlBtlHudPursuit()
    : m_setup10(0),
      m_hides_buttons14(0),
      m_frame18(0.0f),
      m_state1c(STATE_HIDDEN),
      m_sprites20(),
      m_nodes88(),
      m_current250(-1) {
    for (Sprite::Sprite*& sprite : m_sprites20) sprite = nullptr;
    Release();
    Reset();
    for (int& node : m_nodes88) node = -1;
}

TtlBtlHudPursuit::~TtlBtlHudPursuit() {
    Release();
}

void TtlBtlHudPursuit::Draw() {
    if (m_state1c == STATE_HIDDEN) return;
    for (int i = 0; i < PART_COUNT; ++i) {
        Eva::EmVector position = Eva::EmMathConst::vZero;
        float icon = -1.0f;
        Sprite::Sprite* sprite = m_sprites20[i];
        int node = m_nodes88[i];
        float frame = m_frame18;
        int visible = 1;
        if (i >= PART_BUTTON && i <= PART_LAST_BUTTON) {
            const Button& button = m_buttonsc0[i - PART_BUTTON];
            if (button.state18 == BUTTON_NONE) {
                visible = 0;
            } else {
                position = button.position;
                frame = button.frame14;
                icon = button.icon10;
                node = button.node1c;
            }
            visible = m_hides_buttons14 == 0 ? visible : 0;
        } else if (i >= PART_FLASH && i <= PART_LAST_FLASH) {
            const Flash& flash = m_flashes1b0[i - PART_FLASH];
            position = flash.position;
            frame = flash.frame10;
            visible = m_hides_buttons14 == 0;
        } else if (i == PART_COUNTDOWN) {
            frame = -1.0f;
        }
        if (sprite != nullptr && node >= 0 && visible) {
            sprite->DrawSimple(node, frame, &position.x, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, nullptr, icon, -1.0f, -1.0f,
                               nullptr, 0);
        }
    }
}

int TtlBtlHudPursuit::IsNotFinishing() const {
    return m_state1c != STATE_FINISH;
}

int TtlBtlHudPursuit::IsHidden() const {
    return m_state1c == STATE_HIDDEN;
}

int TtlBtlHudPursuit::IsCountOver() const {
    Sprite::Sprite* sprite = m_sprites20[PART_COUNTDOWN];
    if (sprite != nullptr && sprite->GetFrameFloat() >= 100.0f) return 1;
    return 0;
}

int TtlBtlHudPursuit::IsCurrentJudged() const {
    if (m_current250 < 0 || m_current250 >= BUTTON_COUNT) return 1;
    return m_buttonsc0[m_current250].state18 == BUTTON_JUDGED;
}

int TtlBtlHudPursuit::IsShown() const {
    return m_state1c == STATE_SHOWN;
}

void TtlBtlHudPursuit::Finish() {
    ChangeState(STATE_FINISH);
}

void TtlBtlHudPursuit::Hide(int at_once) {
    if (m_state1c == STATE_HIDDEN || m_state1c == STATE_CLOSE) return;
    if (at_once) {
        ChangeState(STATE_HIDDEN);
    } else {
        ChangeState(STATE_CLOSE);
    }
}

void TtlBtlHudPursuit::Reset() {
    for (Button& button : m_buttonsc0) button.Reset();
    for (Flash& flash : m_flashes1b0) flash.Reset();
    m_current250 = -1;
    ChangeState(STATE_HIDDEN);
    m_hides_buttons14 = 0;
}

void TtlBtlHudPursuit::SetCurrent(int index) {
    if (m_current250 == index) return;
    Button& button = m_buttonsc0[index];
    button.state18 = BUTTON_DUE;
    button.node1c = 8;
    button.frame14 = 0.0f;
    m_current250 = index;
}

// A miss also ends the buttons that were still to come.
void TtlBtlHudPursuit::Judge(int index, int hit) {
    JudgeButton(index, hit);
    if (hit) {
        Menu::sub_1408a4a70(CUE_HIT);
        return;
    }
    Menu::sub_1408a4a70(CUE_MISS);
    for (int i = index + 1; i < BUTTON_COUNT; ++i) m_buttonsc0[i].Judge(0);
}

void TtlBtlHudPursuit::Setup(void* provider, void* auxiliary) {
    if (m_setup10) return;
    for (int i = 0; i < PART_COUNT; ++i) {
        if (m_sprites20[i] == nullptr) {
            Sprite::Sprite* sprite = new (nullptr, -1, nullptr) Sprite::Sprite();
            sprite->Bind(provider, auxiliary);
            sprite->SetFrame(0.0f);
            sprite->SetPaused(1);
            sprite->SetVisible(0);
            m_sprites20[i] = sprite;
        }
    }
    for (int i = 0; i < sizeof(m_buttonsc0) / sizeof(m_buttonsc0[0]); ++i) {
        Sprite::sub_140365d00(&m_buttonsc0[i].position, nullptr, nullptr, nullptr, m_sprites20[PART_PLACES], i + 2, 0.0f, 0.0f,
                              0.0f, 0);
        m_flashes1b0[i].position = m_buttonsc0[i].position;
    }
    m_nodes88[0] = 1;
    m_nodes88[PART_BUTTON] = 7;
    m_nodes88[PART_BUTTON + 1] = 7;
    m_nodes88[PART_BUTTON + 2] = 7;
    m_nodes88[PART_BUTTON + 3] = 7;
    m_nodes88[PART_BUTTON + 4] = 7;
    m_nodes88[PART_FLASH] = 10;
    m_nodes88[PART_FLASH + 1] = 10;
    m_nodes88[PART_FLASH + 2] = 10;
    m_nodes88[PART_FLASH + 3] = 10;
    m_nodes88[PART_FLASH + 4] = 10;
    m_nodes88[PART_PLACES] = 2;
    m_nodes88[PART_COUNTDOWN] = 14;
    m_setup10 = 1;
}

// There are two buttons, each with a picture for four kinds of input device.
void TtlBtlHudPursuit::Show(const unsigned int (*buttons)[BUTTON_COUNT]) {
    if (buttons == nullptr) return;
    if (m_state1c != STATE_HIDDEN) return;
    int index = 0;
    for (unsigned int kind : *buttons) {
        Button& button = m_buttonsc0[index];
        button.hit20 = 0;
        Common::InputMgr* input = g_141568158;
        if (kind == BUTTON_80000) {
            if (input->IsCurrentKind0()) {
                button.icon10 = 0.0f;
            } else if (input->IsCurrentKind2()) {
                button.icon10 = 2.0f;
            } else if (input->IsCurrentType4or5()) {
                button.icon10 = 6.0f;
            } else {
                button.icon10 = 4.0f;
            }
        } else {
            if (input->IsCurrentKind0()) {
                button.icon10 = 1.0f;
            } else if (input->IsCurrentKind2()) {
                button.icon10 = 3.0f;
            } else if (input->IsCurrentType4or5()) {
                button.icon10 = 7.0f;
            } else {
                button.icon10 = 5.0f;
            }
        }
        ++index;
    }
    m_current250 = -1;
    ChangeState(STATE_OPEN);
    Menu::sub_1408a4a70(CUE_SHOW);
}

void TtlBtlHudPursuit::StartCount() {
    if (Sprite::Sprite* sprite = m_sprites20[PART_COUNTDOWN]) {
        sprite->SetFrame(0.0f);
        sprite->SetPaused(0);
        sprite->SetVisible(1);
    }
    Menu::sub_1408a4a70(CUE_COUNT);
}

void TtlBtlHudPursuit::Update(float seconds) {
    UpdateState(seconds);
    const float frames = seconds * 60.0f;
    for (Button& button : m_buttonsc0) {
        switch (button.state18) {
            case BUTTON_APPEAR:
                button.frame14 += frames;
                if (button.frame14 >= 20.0f) button.state18 = BUTTON_WAIT;
                break;
            case BUTTON_DUE:
                button.frame14 += frames;
                if (button.frame14 >= 50.0f) button.frame14 -= 50.0f;
                break;
            case BUTTON_JUDGE:
                button.frame14 += frames;
                if (button.frame14 >= 50.0f) {
                    button.state18 = BUTTON_JUDGED;
                    button.frame14 = 0.0f;
                    button.node1c = button.hit20 ? 12 : 13;
                }
                break;
            case BUTTON_LEAVE:
                button.frame14 += frames;
                if (button.frame14 >= 20.0f) button.state18 = BUTTON_NONE;
                break;
        }
    }
    for (int i = 0; i < BUTTON_COUNT; ++i) {
        Sprite::Sprite* sprite = m_sprites20[PART_FLASH + i];
        if (sprite != nullptr && sprite->IsVisible()) {
            m_flashes1b0[i].frame10 += frames;
            if (m_flashes1b0[i].frame10 >= 20.0f && m_buttonsc0[i].state18 != BUTTON_JUDGE) sprite->SetVisible(0);
        }
    }
    Sprite::Sprite* countdown = m_sprites20[PART_COUNTDOWN];
    if (countdown->IsFinished(m_nodes88[PART_COUNTDOWN], -1.0f)) {
        countdown->SetPaused(1);
        countdown->SetVisible(0);
    } else if (countdown->IsRunning()) {
        countdown->SetFrame(countdown->GetFrameFloat() + frames);
    }
    for (int i = 0; i < PART_COUNT; ++i) m_sprites20[i]->UpdateFrame();
}

void TtlBtlHudPursuit::JudgeButton(int index, int hit) {
    m_buttonsc0[index].Judge(hit);
    if (hit) {
        m_flashes1b0[index].Reset();
        m_sprites20[PART_FLASH + index]->SetVisible(1);
    }
}

void TtlBtlHudPursuit::UpdateState(float seconds) {
    const float frames = seconds * 60.0f;
    switch (m_state1c) {
        case STATE_OPEN:
            m_frame18 += frames;
            if (m_frame18 >= 20.0f) ChangeState(STATE_SHOWN);
            break;
        case STATE_FINISH:
            for (Button& button : m_buttonsc0) {
                if (button.state18 == BUTTON_NONE) ChangeState(STATE_FINISHED);
            }
            break;
        case STATE_CLOSE:
            m_frame18 += frames;
            if (m_frame18 >= 120.0f) ChangeState(STATE_HIDDEN);
            break;
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
