#include "XG/Heap.h"
#include "Game/Battle/HudSub_12.h"
#include "Game/Sprite/System.h"
#include <string.h>

namespace XG { namespace Game {
namespace Sound {
int CreateAndPlayCue(int bank, int cue, int tag, void* source, void* velocity, void* listener, void* forward,
                     float volume, int block, int unk9, int unk10);
}
namespace Battle {

inline void HudSub_12::Release() {
    for (int i = 0; i < kSprites; ++i) {
        if (m_sprites10[i] != nullptr) {
            delete m_sprites10[i];
            m_sprites10[i] = nullptr;
        }
    }
}

HudSub_12::HudSub_12()
    : m_is_closing00(0), m_is_shown04(0), m_is_extra08(0), m_count0c(0), m_position120(Eva::EmMathConst::vZero),
      m_alpha130(1.0f) {
    memset(m_sprites10, 0, sizeof(m_sprites10));
    memset(m_partsa0, 0, sizeof(m_partsa0));
    memset(m_is_lite8, 0, sizeof(m_is_lite8));
    memset(m_values104, 0, sizeof(m_values104));
    memset(m_offsets140, 0, sizeof(m_offsets140));
    Release();
    Reset();
    memset(m_partsa0, -1, sizeof(m_partsa0));
}

HudSub_12::~HudSub_12() {
    Release();
}

void HudSub_12::Draw() {
    for (__int64 i = 0; i < kSprites; ++i) {
        if (m_sprites10[i] == nullptr) continue;
        Eva::EmVector position = m_position120;
        float frame = -1.0f;
        if (static_cast<unsigned __int64>(i - kSpriteMark) <= kMarks - 1) {
            frame = static_cast<float>(m_values104[i - kSpriteMark]);
        } else if (static_cast<unsigned __int64>(i - kSpriteLight) <= kMarks - 1) {
            if (!m_is_lite8[i - kSpriteLight]) continue;
            position = position + m_offsets140[i - kSpriteLight];
        } else if (i == kSpriteExtra) {
            if (!m_is_extra08) continue;
        }
        m_sprites10[i]->DrawSimple(m_partsa0[i], -1.0f, &position.x, m_alpha130, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, nullptr,
                                   frame, -1.0f, -1.0f, nullptr, 0);
    }
}

void HudSub_12::Reset() {
    m_is_closing00 = 0;
    m_is_shown04 = 0;
    m_is_extra08 = 0;
    m_count0c = 0;
    memset(m_is_lite8, 0, sizeof(m_is_lite8));
    memset(m_values104, 0, sizeof(m_values104));
    for (unsigned char i = 0; i < kMarks; ++i) m_offsets140[i] = Eva::EmMathConst::vZero;
    m_position120 = Eva::EmMathConst::vZero;
    m_alpha130 = 1.0f;
}

void HudSub_12::SetCount(int count) {
    m_count0c = count;
    Sprite::Sprite* sprite = m_sprites10[kSpriteRow];
    if (sprite == nullptr) return;
    sprite->SetPaused(1);
    if (m_count0c <= 0) {
        sprite->SetVisible(0);
    } else {
        sprite->SetVisible(1);
        sprite->SetFrame(static_cast<float>(m_count0c - 1));
    }
}

void HudSub_12::SetShown(int is_shown) {
    m_is_shown04 = is_shown;
}

void HudSub_12::SetMark(int index, int value, int is_lit) {
    if (static_cast<unsigned int>(index) > kMarks - 1) return;
    Sprite::Sprite* mark = m_sprites10[kSpriteMark + index];
    if (mark == nullptr) return;
    Sprite::Sprite* light = m_sprites10[kSpriteLight + index];
    if (light == nullptr) return;
    if (m_count0c <= index) {
        mark->SetPaused(1);
        mark->SetVisible(0);
        mark->SetFrame(0.0f);
        return;
    }
    m_values104[index] = value;
    if (!is_lit) {
        if (m_is_lite8[index]) {
            mark->SetPaused(1);
            mark->SetVisible(0);
            mark->SetFrame(0.0f);
            light->SetPaused(1);
            light->SetVisible(0);
            light->SetFrame(0.0f);
            m_is_lite8[index] = 0;
        }
        return;
    }
    mark->SetVisible(1);
    light->SetVisible(1);
    if (m_is_lite8[index]) return;
    m_is_lite8[index] = 1;
    mark->SetPaused(0);
    light->SetPaused(0);
    if (m_sprites10[kSpritePlaces] != nullptr) {
        Sprite::sub_140365d00(&m_offsets140[index], nullptr, nullptr, nullptr, m_sprites10[kSpritePlaces], 16,
                              static_cast<float>(index), 0.0f, 0.0f, 0);
    }
    Sound::CreateAndPlayCue(0x13e, 1, 0, nullptr, nullptr, nullptr, nullptr, -1.0f, 0, 0, 0);
}

void HudSub_12::SetSprite(int index, void* provider, void* auxiliary, int part) {
    if (m_sprites10[index] != nullptr) return;
    Sprite::Sprite* sprite = new (nullptr, -1, nullptr) Sprite::Sprite();
    sprite->Bind(provider, auxiliary);
    sprite->SetFrame(0.0f);
    sprite->SetPaused(1);
    sprite->SetVisible(1);
    m_sprites10[index] = sprite;
    m_partsa0[index] = part;
}

void HudSub_12::Update() {
    for (int i = 0; i < kSprites; ++i) {
        if (m_sprites10[i] != nullptr) m_sprites10[i]->UpdateFrame();
    }
    Sprite::Sprite* sprite = m_sprites10[kSpriteFrame];
    int is_visible = 0;
    if (sprite != nullptr) {
        const float frame = sprite->GetFrameFloat();
        {
            Eva::EmColor color;
            Sprite::sub_140365d00(&m_position120, &color, nullptr, nullptr, sprite, m_partsa0[kSpriteFrame], frame,
                                  frame, 0.0f, 0);
            m_alpha130 = color.a;
        }
        if (m_is_shown04) {
            is_visible = 1;
            if (frame < 5.0f) {
                sprite->SetPaused(0);
            } else {
                sprite->SetPaused(1);
                sprite->SetFrame(99.0f);
            }
        } else if (m_is_closing00 && frame != 0.0f) {
            if (frame > 105.0f) {
                sprite->SetPaused(1);
                sprite->SetFrame(0.0f);
            } else {
                sprite->SetPaused(0);
                if (frame < 100.0f) sprite->SetFrame(100.0f);
                is_visible = 1;
            }
        }
        {
            Eva::EmVector offset;
            Sprite::sub_140365d00(&offset, nullptr, nullptr, nullptr, m_sprites10[kSpritePlaces], 17,
                                  static_cast<float>(m_count0c - 1), 0.0f, 0.0f, 0);
            m_position120 = m_position120 + offset;
        }
    }
    for (int i = 0; i < kSprites; ++i) {
        if (m_sprites10[i] != nullptr) m_sprites10[i]->SetVisible(is_visible);
    }
}
}}}  // namespace XG::Game::Battle
