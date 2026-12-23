#include <string.h>

#include "XG/HeapManager.h"
#include "Eva/EmMath.h"
#include "Eva/EmSprite.h"
#include "Game/Battle/HudSub_09.h"

namespace XG {
namespace Game {
namespace Battle {

const int HudSub_09::kNodes[SPRITE_NUM] = {4, 10, 12, 14, 16, 8, 5, 6, 7};  // 0x140f87548, 36 bytes

HudSub_09::HudSub_09()
    : m_kind(0), m_state(0), m_style(0), m_frame(0.0f), m_units(0), m_tens(0), m_hundreds(0),
      m_other_units(0), m_other_tens(0), m_other_hundreds(0), m_alpha(1.0f) {
    memset(m_sprites, 0, sizeof(m_sprites));
    memset(m_nodes, 0, sizeof(m_nodes));
    ReleaseSprites();
    Reset();
    for (unsigned char i = 0; i < SPRITE_NUM; ++i) {
        m_active[i] = 0;
        m_nodes[i] = -1;
    }
}

HudSub_09::~HudSub_09() { ReleaseSprites(); }

void HudSub_09::Draw() {
    if (m_flags & FLAG_HIDDEN) return;
    for (int i = 0; i < SPRITE_NUM; ++i) {
        const int node = m_nodes[i];
        if (node < 0) continue;
        Eva::EmVector position = Eva::EmMathConst::vZero;
        Eva::EmColor32 fade(0);
        const float channel = m_frame;
        const float alpha = m_alpha;
        float frame = -1.0f;
        switch (i) {
        case 1: frame = static_cast<float>(m_units); break;
        case 2:
            if (m_tens == 0) continue;
            frame = static_cast<float>(m_tens);
            break;
        case 3: frame = static_cast<float>(m_other_units); break;
        case 4:
            if (m_other_tens == 0) continue;
            frame = static_cast<float>(m_other_tens);
            break;
        case 6: frame = static_cast<float>(static_cast<unsigned int>(m_units) + static_cast<unsigned int>(m_style) * 10); break;
        case 7:
            if (m_hundreds == 0 && m_tens == 0) continue;
            frame = static_cast<float>(static_cast<unsigned int>(m_tens) + static_cast<unsigned int>(m_style) * 10);
            break;
        case 8:
            if (m_hundreds == 0) continue;
            frame = static_cast<float>(static_cast<unsigned int>(m_hundreds) + static_cast<unsigned int>(m_style) * 10);
            break;
        }
        m_sprites[i]->DrawSimple(node, -1.0f, &position.x, alpha, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f,
                                 nullptr, frame, channel, channel, &fade, 0);
    }
}

void HudSub_09::Hide(int animate) {
    if (animate) {
        if (m_state == 2) return;
        m_state = 2;
        m_frame = 50.0f;
        return;
    }
    m_flags |= FLAG_HIDDEN;
    for (int i = 0; i < SPRITE_NUM; ++i) m_sprites[i]->SetVisible(0);
}

void HudSub_09::Reset() {
    m_flags = FLAG_HIDDEN;
    m_units = 0;
    m_tens = 0;
    m_hundreds = 0;
    m_other_units = 0;
    m_other_tens = 0;
    m_other_hundreds = 0;
    m_comparison = 0;
    m_alpha = 1.0f;
}

void HudSub_09::SetCount(int count) {
    const int value = count < 999 ? count : 999;
    m_hundreds = value / 100;
    m_tens = (value % 100) / 10;
    m_units = value % 10;
    const int other = m_comparison < 999 ? m_comparison : 999;
    m_other_hundreds = other / 100;
    m_other_tens = (other % 100) / 10;
    m_other_units = other % 10;
    if (count <= 4) m_style = 0;
    else if (count <= 8) m_style = 1;
    else if (count <= 12) m_style = 2;
    else m_style = 3;
}

void HudSub_09::Bind(int slot, void* provider, void* auxiliary, int node) {
    if (m_sprites[slot] || node < 0) return;
    Sprite::Sprite* sprite = XG_NEW Sprite::Sprite;
    sprite->Bind(provider, auxiliary);
    sprite->SetFrame(0.0f);
    sprite->SetPaused(1);
    sprite->SetVisible(0);
    m_sprites[slot] = sprite;
    m_nodes[slot] = node;
}

void HudSub_09::Show(int kind, int comparison) {
    int begin = 0;
    int end = 0;
    if (kind == 0) end = 5;
    else if (kind == 1) { begin = 5; end = SPRITE_NUM; }
    for (int i = 0; i < SPRITE_NUM; ++i) {
        if (kNodes[i] < 0) continue;
        Sprite::Sprite* sprite = m_sprites[i];
        int visible = 0;
        int paused = 1;
        if (i >= begin && i < end) { visible = 1; paused = 0; }
        sprite->SetFrame(0.0f);
        sprite->SetPaused(paused);
        sprite->SetVisible(visible);
        m_active[i] = 0;
    }
    m_flags &= ~FLAG_HIDDEN;
    m_comparison = comparison;
    m_kind = kind;
    m_state = 0;
    m_frame = 0.0f;
}

void HudSub_09::Update(float seconds) {
    if (m_flags & FLAG_HIDDEN) return;
    m_frame += seconds * 60.0f;
    switch (m_state) {
    case 0:
        if (m_frame > 19.0f) { m_frame = 19.0f; m_state = 1; }
        break;
    case 1:
        if (m_frame > 49.0f) m_frame = 49.0f;
        break;
    case 2:
        if (m_frame > 69.0f) { m_frame = 69.0f; m_flags |= FLAG_HIDDEN; }
        break;
    }
    for (int i = 0; i < SPRITE_NUM; ++i) {
        if (kNodes[i] < 0 || !m_sprites[i]) continue;
        Sprite::Sprite* sprite = m_sprites[i];
        sprite->SetFrame(m_frame);
        sprite->UpdateFrame();
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
