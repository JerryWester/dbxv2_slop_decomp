#include <string.h>

#include "XG/Heap.h"
#include "Game/Battle/HudMessage.h"
#include "Game/Sprite/Sprite.h"

namespace std {
extern template basic_string<wchar_t>::~basic_string();                              // 0x140049330
extern template basic_string<wchar_t>::basic_string(const basic_string<wchar_t>&);  // 0x1401cbb80
}  // namespace std

namespace XG {
namespace Game {
namespace Battle {

using Eva::EmMathConst;

extern const wchar_t* const g_1414891e0;  // the empty string

namespace {

enum { NODE_FRAME = 24, NODE_TEXT = 25 };

const float kOpenFrame = 5.0f;
const float kHoldFrame = 100.0f;
const float kCloseFrame = 101.0f;
const float kLastFrame = 108.0f;
const float kShowTime = 5.0f;

}  // namespace

HudMessage::HudMessage() : m_time(0.0f) {
    memset(m_sprites, 0, sizeof(m_sprites));
    Release();
    Clear();
}

HudMessage::~HudMessage() { Release(); }

inline void HudMessage::Release() {
    for (int i = 0; i < SPRITE_NUM; ++i) {
        if (m_sprites[i]) {
            delete m_sprites[i];
            m_sprites[i] = nullptr;
        }
    }
}

void HudMessage::DrawMessage(Eva::EmDrawContext* context) { m_text.Draw(context); }

void HudMessage::DrawSprites() {
    for (int i = 0; i < SPRITE_NUM; ++i) {
        if (m_nodes[i] >= 0 && m_sprites[i]) {
            m_sprites[i]->DrawSimple(m_nodes[i], -1.0f, nullptr, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, nullptr, -1.0f,
                                     -1.0f, -1.0f, nullptr, 0);
        }
    }
}

void HudMessage::OnRequest(HudMessageRequest& request) {
    Sprite::Sprite* sprite = m_sprites[0];
    switch (request.kind) {
        case HudMessageRequest::ASK:
            if (sprite && sprite->IsVisible()) {
                request.is_refused = 1;
                SetLeaving(1);
            } else {
                SetLeaving(0);
                Clear();
            }
            break;
        case HudMessageRequest::GRANT:
            SetWaiting(0);
            break;
    }
}

void HudMessage::Clear() {
    while (!m_messages.empty()) m_messages.pop_front();
    m_time = 0.0f;
}

void HudMessage::Add(const wchar_t* text) {
    if (!text) return;
    MonitorLock lock(m_monitor);
    std::wstring message(text);
    m_messages.push_back(message);
    SetWaiting(1);
}

void HudMessage::Bind(void* provider, void* auxiliary) {
    for (int i = 0; i < SPRITE_NUM; ++i) {
        if (!m_sprites[i]) {
            Sprite::Sprite* sprite = new (nullptr, -1, nullptr) Sprite::Sprite;
            sprite->Bind(provider, auxiliary);
            sprite->SetFrame(0.0f);
            sprite->SetPaused(1);
            sprite->SetVisible(0);
            m_sprites[i] = sprite;
        }
    }
    m_nodes[0] = NODE_FRAME;
    m_nodes[1] = NODE_TEXT;
}

void HudMessage::Update(float frames) {
    UpdateMessage(frames);
    for (int i = 0; i < SPRITE_NUM; ++i) {
        if (m_nodes[i] >= 0) m_sprites[i]->UpdateFrame();
    }
    m_text.PlaceHtml(m_sprites[1], NODE_TEXT, EmMathConst::vZero, 1.0f, EmMathConst::vOne, 1);
}

void HudMessage::UpdateMessage(float frames) {
    Sprite::Sprite* frame_sprite = m_sprites[0];
    if (!frame_sprite) return;
    Sprite::Sprite* text_sprite = m_sprites[1];
    if (!text_sprite) return;
    const float frame = frame_sprite->GetFrameFloat();
    m_time += frames;
    if (frame_sprite->IsVisible()) {
        if (frame >= kLastFrame) {
            frame_sprite->SetPaused(1);
            frame_sprite->SetVisible(0);
            text_sprite->SetPaused(1);
            m_text.SetVisible(0);
        } else if (frame < kCloseFrame) {
            if (m_time <= kShowTime && !m_is_leaving) {
                if (frame >= kOpenFrame) {
                    frame_sprite->SetPaused(1);
                    frame_sprite->SetFrame(kHoldFrame);
                    text_sprite->SetPaused(1);
                    text_sprite->SetFrame(kHoldFrame);
                }
            } else {
                frame_sprite->SetPaused(0);
                frame_sprite->SetFrame(kCloseFrame);
                text_sprite->SetPaused(0);
                text_sprite->SetFrame(kCloseFrame);
            }
        }
    } else if (!m_messages.empty() && !m_is_waiting) {
        std::wstring message = m_messages.front();
        m_messages.pop_front();
        const wchar_t* text = message.c_str();
        if (!text) text = g_1414891e0;
        frame_sprite->SetFrame(0.0f);
        frame_sprite->SetVisible(1);
        frame_sprite->SetPaused(0);
        text_sprite->SetFrame(0.0f);
        text_sprite->SetPaused(0);
        m_time = 0.0f;
        if (m_text.IsReady()) {
            m_text.SetHtmlText(text, 1);
        } else {
            m_text.InitHtml(text, 1, 1, 2, 2048.0f, 32.0f, 1, 1, 0);
        }
        m_text.SetVisible(1);
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
