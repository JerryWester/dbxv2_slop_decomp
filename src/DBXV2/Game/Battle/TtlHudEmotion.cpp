#include "XG/Heap.h"
#include "Game/Battle/TtlHudEmotion.h"

#include "Game/Battle/NeTTLEmotion.h"
#include "Game/Common/InputMgr.h"
#include "Game/Common/Pad/CSystem.h"
#include "Game/Common/TtlSoundUtil.h"
#include "Game/Event/TtlBattleCommon.h"
#include "Game/Sprite/System.h"
#include "Game/TtlMessageData.h"
#include "Log/Manager.h"

namespace XG {
namespace Game {
namespace Menu {
void sub_1402ab5d0(wchar_t* output, size_t count, const wchar_t* format, ...);  // swprintf
}
namespace Battle {

// The parts of the battle system that this unit uses.
struct EmotionHud {
    unsigned char m_unknown00000[0x23af0];
    int m_command23af0;  // a TtlHudCommand
};
struct EmotionBattleSystem {
    unsigned char m_unknown0000[0x4a58];
    EmotionHud* m_hud4a58;
};
extern EmotionBattleSystem* g_1415681c0;
extern Common::InputMgr* g_141568158;
extern NeTTLEmotion* g_1415819b0;
extern int g_14158f224;  // GUESS: the player whose emotion it is

void sub_140874da0(void* command);
void sub_140874e10(void* command);
int sub_1402ed9c0(unsigned int key);  // whether a key is held
int sub_1402ed9e0(unsigned int key);  // whether a key was pressed
void Func14089ea50(int kind, int emotion, int received);

namespace {
enum { BUTTON_UP = 0x1000, BUTTON_RIGHT = 0x2000, BUTTON_DOWN = 0x4000, BUTTON_LEFT = 0x8000, BUTTON_MENU = 0x200000 };
enum { KEY_UP = 0xc8, KEY_LEFT = 0xcb, KEY_RIGHT = 0xcd, KEY_DOWN = 0xd0, KEY_PAGE_DOWN = 0xd1 };
}

static const unsigned int s_menu_sprites[] = {0, 1, 2, 3, 4, 5, 6, 7};

inline void TtlHudEmotion::UpdatePosition() {
    if (Sprite::Sprite* sprite = m_sprites20[PART_PLACE]) {
        Sprite::sub_140365d00(&m_positionb0, nullptr, nullptr, nullptr, sprite, PART_PLACE, m_framec0, 0.0f, 0.0f, 0);
    }
}

__forceinline void TtlHudEmotion::ChangeState(unsigned int state) {
    if (state == m_state18) return;
    m_state18 = state;
    switch (state) {
        case STATE_OPEN:
            if (!m_texts_set288) {
                unsigned int index = 0;
                for (HudText& text : m_textsc8) {
                    if (text.IsReady()) {
                        unsigned int messages[] = {5, 0, 65, 34};
                        wchar_t name[16] = {};
                        Menu::sub_1402ab5d0(name, 16, L"EMO_ACT_00_%03d", messages[index]);
                        TtlMessageData* data = Event::g_141581440->GetMessageData();
                        const wchar_t* message = data->GetTextW(2, name);
                        text.SetText(message, 1);
                        ++index;
                    }
                }
                m_texts_set288 = 1;
            }
            for (unsigned int i : s_menu_sprites) {
                if (Sprite::Sprite* sprite = m_sprites20[i]) {
                    sprite->SetFrame(0.0f);
                    sprite->SetPaused(0);
                    sprite->SetVisible(1);
                }
            }
            m_framec0 = 0.0f;
            break;
        case STATE_SHOWN:
            m_framec0 = 50.0f;
            break;
        case STATE_CLOSE:
            m_framec0 = 100.0f;
            break;
        case STATE_HIDDEN:
            for (unsigned int i : s_menu_sprites) {
                if (Sprite::Sprite* sprite = m_sprites20[i]) {
                    sprite->SetPaused(1);
                    sprite->SetVisible(0);
                }
            }
            m_framec0 = 150.0f;
            break;
    }
    UpdatePosition();
}

TtlHudEmotion::TtlHudEmotion()
    : m_setup10(0), m_state18(STATE_HIDDEN), m_chosen1c(-1), m_positionb0(), m_framec0(0.0f), m_texts_set288(0) {
    for (Sprite::Sprite*& sprite : m_sprites20) sprite = nullptr;
    Release();
    Reset();
}

TtlHudEmotion::~TtlHudEmotion() {
    Release();
}

void TtlHudEmotion::DrawTexts(Eva::EmDrawContext* context) {
    if (m_state18 == STATE_HIDDEN) return;
    for (HudText& text : m_textsc8) {
        if (text.IsReady()) text.Draw(context);
    }
}

// The first eight sprites have a picture for each kind of input device.
void TtlHudEmotion::Draw() {
    if (m_state18 == STATE_HIDDEN) return;
    for (unsigned int i = 0; i < kSpriteCount; ++i) {
        if (i == PART_PLACE) continue;
        float icon = -1.0f;
        if (i <= PART_LAST_ICON) {
            if (g_141568158->IsCurrentType4or5() || g_141568158->IsCurrentKind0()) {
                icon = 0.0f;
            } else if (g_141568158->IsCurrentKind1()) {
                icon = 1.0f;
            } else if (g_141568158->IsCurrentKind2()) {
                icon = 2.0f;
            }
        }
        if (Sprite::Sprite* sprite = m_sprites20[i]) {
            sprite->DrawSimple(i, -1.0f, &m_positionb0.x, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, nullptr, icon, -1.0f, -1.0f,
                               nullptr, 0);
        }
    }
}

void TtlHudEmotion::Release() {
    for (int i = 0; i < sizeof(m_sprites20) / sizeof(m_sprites20[0]); ++i) {
        if (m_sprites20[i] != nullptr) {
            delete m_sprites20[i];
            m_sprites20[i] = nullptr;
        }
    }
    for (HudText& text : m_textsc8) {
        if (text.IsReady()) text.Release();
    }
    m_setup10 = 0;
}

int TtlHudEmotion::IsShown() const {
    return m_state18 < STATE_CLOSE;
}

void TtlHudEmotion::Reset() {
    m_input14 = INPUT_OFF;
    m_state18 = STATE_HIDDEN;
    m_chosen1c = -1;
    m_framec0 = 0.0f;
}

void TtlHudEmotion::SetState(unsigned int state) {
    ChangeState(state);
}

// A chosen emotion still ends by itself.
void TtlHudEmotion::SetEnabled(int enabled) {
    int input = m_input14;
    if (enabled) {
        if (input == INPUT_OFF) m_input14 = INPUT_CLOSED;
    } else if (input != INPUT_OFF) {
        m_input14 = INPUT_OFF;
        if (input != INPUT_CHOSEN) Hide();
    }
}

void TtlHudEmotion::Setup(void* provider, void* auxiliary) {
    if (m_setup10) return;
    for (int i = 0; i < sizeof(m_sprites20) / sizeof(m_sprites20[0]); ++i) {
        if (m_sprites20[i] == nullptr) {
            Sprite::Sprite* sprite = new (nullptr, -1, nullptr) Sprite::Sprite();
            sprite->Bind(provider, auxiliary);
            sprite->SetFrame(0.0f);
            sprite->SetPaused(1);
            sprite->SetVisible(0);
            m_sprites20[i] = sprite;
        }
    }
    for (HudText& text : m_textsc8) {
        text.Init(L"", 1, 2, 2, 640.0f, 100.0f, 1, 1, 0);
        text.SetVisible(1);
    }
    m_setup10 = 1;
    Log::OutputString("[TTL]", "TtlHudEmotion::Setup()\n");
}

void TtlHudEmotion::Hide() {
    if (m_state18 == STATE_OPEN || m_state18 == STATE_SHOWN) {
        ChangeState(STATE_CLOSE);
        if (m_input14 != INPUT_OFF) {
            if (EmotionHud* hud = g_1415681c0->m_hud4a58) sub_140874e10(&hud->m_command23af0);
        }
        Log::OutputString("[TTL]", "TtlHudEmotion::Stop()\n");
    }
}

void TtlHudEmotion::Update(float seconds) {
    if (m_input14 != INPUT_OFF) UpdateInput();
    if (m_chosen1c >= 0) {
        Sprite::Sprite* sprite = m_sprites20[PART_CHOSEN + m_chosen1c];
        if (sprite != nullptr && sprite->IsVisible() && sprite->GetFrameFloat() >= 15.0f) {
            if (m_state18 == STATE_OPEN || m_state18 == STATE_SHOWN) Hide();
            if (m_input14 != INPUT_OFF) m_input14 = INPUT_CLOSED;
            sprite->SetPaused(1);
            sprite->SetVisible(0);
        }
    }
    UpdateState(seconds);
}

// The first text gives the base line; the others keep their distance to it.
void TtlHudEmotion::UpdateState(float seconds) {
    if (m_state18 == STATE_HIDDEN) return;
    UpdatePosition();
    for (Sprite::Sprite* sprite : m_sprites20) {
        if (sprite != nullptr) sprite->UpdateFrame();
    }
    Eva::EmVector base = Eva::EmMathConst::vZero;
    for (unsigned int i = 0; i < kTextCount; ++i) {
        Sprite::Sprite* sprite = m_sprites20[PART_TEXT + i];
        if (sprite == nullptr) continue;
        Eva::EmVector offset = Eva::EmMathConst::vZero;
        Sprite::sub_140365d00(&offset, nullptr, nullptr, nullptr, sprite, PART_TEXT + i, m_framec0, 0.0f, 0.0f, 0);
        Eva::EmVector position = m_positionb0;
        position.x += offset.x;
        if (i == 0) {
            base.y = offset.y;
        } else {
            position.y += offset.y - base.y;
        }
        m_textsc8[i].Place(sprite, PART_TEXT, position, 1.0f, Eva::EmMathConst::vOne, 1);
    }
    switch (m_state18) {
        case STATE_OPEN:
            m_framec0 += seconds * 60.0f;
            if (m_framec0 > 5.0f) ChangeState(STATE_SHOWN);
            break;
        case STATE_CLOSE:
            m_framec0 += seconds * 60.0f;
            if (m_framec0 > 105.0f) ChangeState(STATE_HIDDEN);
            break;
    }
}

void TtlHudEmotion::UpdateInput() {
    switch (m_input14) {
        case INPUT_CLOSED:
            if (Common::Pad::IsHeld(BUTTON_MENU) || sub_1402ed9c0(KEY_PAGE_DOWN)) {
                int* command = &g_1415681c0->m_hud4a58->m_command23af0;
                if (m_state18 >= STATE_CLOSE) {
                    sub_140874da0(command);
                    if (m_state18 >= STATE_CLOSE) {
                        SetState(STATE_OPEN);
                        Common::PlaySoundCue(0, 0);
                        Log::OutputString("[TTL]", "TtlHudEmotion::Start()\n");
                    }
                    m_input14 = INPUT_OPENED;
                }
            }
            break;
        case INPUT_OPENED: {
            if (!Common::Pad::IsHeld(BUTTON_MENU) && !sub_1402ed9c0(KEY_PAGE_DOWN)) {
                m_input14 = INPUT_CLOSED;
                if (m_state18 == STATE_OPEN || m_state18 == STATE_SHOWN) Hide();
                break;
            }
            unsigned int index;
            if (Common::Pad::IsPressed(BUTTON_UP) || sub_1402ed9e0(KEY_UP)) {
                index = 0;
            } else if (Common::Pad::IsPressed(BUTTON_RIGHT) || sub_1402ed9e0(KEY_DOWN)) {
                index = 1;
            } else if (Common::Pad::IsPressed(BUTTON_DOWN) || sub_1402ed9e0(KEY_LEFT)) {
                index = 3;
            } else if (Common::Pad::IsPressed(BUTTON_LEFT) || sub_1402ed9e0(KEY_RIGHT)) {
                index = 2;
            } else {
                break;
            }
            if (g_1415681c0->m_hud4a58) {
                int emotions[] = {2, 1, 4, 3};
                int emotion = emotions[index];
                Func14089ea50(g_14158f224, emotion, 1);
                m_chosen1c = index;
                if (Sprite::Sprite* sprite = (m_sprites20 + PART_CHOSEN)[index]) {
                    sprite->SetFrame(0.0f);
                    sprite->SetPaused(0);
                    sprite->SetVisible(1);
                }
                unsigned int others[] = {4, 5, 6, 7};
                for (unsigned int i : others) {
                    if (i == PART_EMOTION + index) continue;
                    if (Sprite::Sprite* sprite = m_sprites20[i]) {
                        sprite->SetPaused(1);
                        sprite->SetVisible(0);
                    }
                }
                g_1415819b0->Request(emotion);
            }
            m_input14 = INPUT_CHOSEN;
            break;
        }
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
