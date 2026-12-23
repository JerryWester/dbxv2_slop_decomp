#include "XG/Heap.h"
#include "Game/Battle/TtlHudCommandSkip.h"

#include "Game/Event/TtlBattleCommon.h"
#include "Game/Sprite/System.h"
#include "Game/TtlMessageData.h"
#include "Drv/Drv.h"
#include "Game/Common/InputMgr.h"
#include "Log/Manager.h"

namespace XG {
namespace Game {
namespace Battle {

extern Common::InputMgr* g_141568158;
void* sub_140698980();
unsigned int sub_140698b10(void* icons);  // the kind of the pad

static const unsigned int s_sprites[] = {0, 1, 2, 3, 4, 5};

TtlHudCommandSkip::TtlHudCommandSkip()
    : m_setup(0), m_state(STATE_HIDDEN), m_unk1c(-1), m_positions(), m_frame(0.0f), m_texts_set(0) {
    for (Sprite::Sprite*& sprite : m_sprites) sprite = nullptr;
    Release();
    Reset();
}

TtlHudCommandSkip::~TtlHudCommandSkip() {
    Release();
}

void TtlHudCommandSkip::DrawTexts(Eva::EmDrawContext* context) {
    if (m_state == STATE_HIDDEN) return;
    for (HudText& text : m_texts) {
        if (text.IsReady()) text.Draw(context);
    }
}

// The first and the fourth sprite show the button and the word for the device
// in use.
void TtlHudCommandSkip::Draw() {
    if (m_state == STATE_HIDDEN) return;
    unsigned int pad = sub_140698b10(sub_140698980());
    for (int i = 0; i < kSpriteCount; ++i) {
        if (i == 2) continue;
        Sprite::Sprite* sprite = m_sprites[i];
        if (sprite == nullptr) continue;
        int index = i;
        if (i == 0) {
            if (g_141568158->IsCurrentType4or5()) {
                index = 8;
            } else if (g_141568158->IsCurrentKind0()) {
                index = 6;
            } else if (g_141568158->IsCurrentKind1()) {
                index = 10;
            } else if (pad == 2) {
                index = 12;
            } else if (pad == 3) {
                index = 13;
            } else if (pad == 5) {
                index = 14;
            }
        } else if (i == 3) {
            if (g_141568158->IsCurrentType4or5()) {
                index = 9;
            } else if (g_141568158->IsCurrentKind0()) {
                index = 7;
            } else if (g_141568158->IsCurrentKind1()) {
                index = 11;
            } else if (pad == 2) {
                index = 15;
            } else if (pad == 3) {
                index = 16;
            } else if (pad == 4) {
                index = 17;
            } else if (pad == 5) {
                index = 18;
            } else if (pad == 6) {
                index = 19;
            }
        }
        sprite->DrawSimple(index, -1.0f, &Eva::EmMathConst::vZero.x, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, nullptr, -1.0f,
                           -1.0f, -1.0f, nullptr, 0);
    }
}

void TtlHudCommandSkip::Release() {
    for (int i = 0; i < sizeof(m_sprites) / sizeof(m_sprites[0]); ++i) {
        if (m_sprites[i] != nullptr) {
            delete m_sprites[i];
            m_sprites[i] = nullptr;
        }
    }
    for (HudText& text : m_texts) {
        if (text.IsReady()) text.Release();
    }
    m_setup = 0;
}

void TtlHudCommandSkip::Reset() {
    m_unk14 = 0;
    m_state = STATE_HIDDEN;
    m_unk1c = -1;
    m_frame = 0.0f;
}

void TtlHudCommandSkip::Setup(void* provider, void* auxiliary) {
    if (m_setup) return;
    for (int i = 0; i < sizeof(m_sprites) / sizeof(m_sprites[0]); ++i) {
        if (m_sprites[i] == nullptr) {
            Sprite::Sprite* sprite = new (nullptr, -1, nullptr) Sprite::Sprite();
            sprite->Bind(provider, auxiliary);
            sprite->SetFrame(0.0f);
            sprite->SetPaused(1);
            sprite->SetVisible(0);
            m_sprites[i] = sprite;
        }
    }
    for (HudText& text : m_texts) {
        text.Init(L"", 1, 0, 2, 640.0f, 100.0f, 1, 1, 0);
        text.SetVisible(1);
    }
    m_setup = 1;
    Log::OutputString("[TTL]", "TtlHudCommandSkip::Setup()\n");
}

void TtlHudCommandSkip::Show() {
    if (m_state >= STATE_CLOSE) {
        SetState(STATE_OPEN);
        Log::OutputString("[TTL]", "TtlHudCommandSkip::Start()\n");
    }
}

void TtlHudCommandSkip::Hide() {
    if (m_state == STATE_OPEN || m_state == STATE_SHOWN) {
        SetState(STATE_CLOSE);
        Log::OutputString("[TTL]", "TtlHudCommandSkip::Stop()\n");
    }
}

void TtlHudCommandSkip::Update(float seconds) {
    UpdateState(seconds);
}

void TtlHudCommandSkip::SetState(unsigned int state) {
    if (state == m_state) return;
    m_state = state;
    switch (state) {
        case STATE_OPEN: {
            if (!m_texts_set) {
                int ready = 1;
                for (HudText& text : m_texts) {
                    if (!text.IsReady()) {
                        ready = 0;
                        break;
                    }
                }
                if (ready) {
                    const wchar_t* names[] = {L"TB_SET_PAR_009", L"TB_SET_PAR_011"};
                    for (int i = 0; i < kTextCount; ++i) {
                        TtlMessageData* data = Event::g_141581440->GetMessageData();
                        const wchar_t* text = data->GetTextW(4, names[i]);
                        m_texts[i].SetText(text, 1);
                    }
                }
                m_texts_set = 1;
            }
            for (unsigned int i : s_sprites) {
                if (Sprite::Sprite* sprite = m_sprites[i]) {
                    sprite->SetFrame(0.0f);
                    sprite->SetPaused(0);
                    sprite->SetVisible(1);
                }
            }
            m_frame = 0.0f;
            break;
        }
        case STATE_SHOWN:
            m_frame = 50.0f;
            break;
        case STATE_CLOSE:
            m_frame = 100.0f;
            break;
        case STATE_HIDDEN:
            for (unsigned int i : s_sprites) {
                if (Sprite::Sprite* sprite = m_sprites[i]) {
                    sprite->SetPaused(1);
                    sprite->SetVisible(0);
                }
            }
            m_frame = 150.0f;
            break;
    }
    UpdatePositions();
}

// Reads the places of the texts from the nodes of two sprites.
void TtlHudCommandSkip::UpdatePositions() {
    int nodes[] = {2, 5};
    for (int i = 0; i < kTextCount; ++i) {
        int node = nodes[i];
        if (Sprite::Sprite* sprite = m_sprites[node]) {
            Sprite::sub_140365d00(&m_positions[i].m_value, nullptr, nullptr, nullptr, sprite, node, m_frame, 0.0f, 0.0f, 0);
        }
    }
}

void TtlHudCommandSkip::UpdateState(float seconds) {
    if (m_state == STATE_HIDDEN) return;
    UpdatePositions();
    for (Sprite::Sprite* sprite : m_sprites) {
        if (sprite != nullptr) {
            sprite->SetFrame(m_frame);
            sprite->UpdateFrame();
        }
    }
    int nodes[] = {1, 4};
    for (int i = 0; i < kTextCount; ++i) {
        int node = nodes[i];
        if (Sprite::Sprite* sprite = m_sprites[node]) {
            Eva::EmVector offset = Eva::EmMathConst::vZero;
            Sprite::sub_140365d00(&offset, nullptr, nullptr, nullptr, sprite, node, m_frame, 0.0f, 0.0f, 0);
            Eva::EmVector position = m_positions[i].m_value;
            m_texts[i].Place(sprite, node, position, 1.0f, Eva::EmMathConst::vOne, 1);
        }
    }
    switch (m_state) {
        case STATE_OPEN:
            m_frame += seconds * 60.0f;
            if (m_frame > 5.0f) SetState(STATE_SHOWN);
            break;
        case STATE_CLOSE:
            m_frame += seconds * 60.0f;
            if (m_frame > 105.0f) SetState(STATE_HIDDEN);
            break;
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
