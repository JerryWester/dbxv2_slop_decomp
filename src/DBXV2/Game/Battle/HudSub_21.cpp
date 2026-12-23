#include "XG/Heap.h"
#include "Game/Battle/HudSub_21.h"
#include "Eva/EmSprite.h"
#include "Eva/IEmSpriteSystem.h"
#include "Game/Sprite/System.h"
#include <math.h>
#include <string.h>

namespace XG { namespace Game { namespace Battle {

static const float kPi = 3.1415927f;

inline void HudSub_21::Release() {
    for (int i = 0; i < kSprites; ++i) {
        if (m_sprites00[i] != nullptr) {
            delete m_sprites00[i];
            m_sprites00[i] = nullptr;
        }
    }
}

HudSub_21::HudSub_21() : m_flags18(0), m_angle1c(0.0f) {
    memset(m_sprites00, 0, sizeof(m_sprites00));
    memset(m_parts10, 0, sizeof(m_parts10));
    Release();
    Reset();
    memset(m_parts10, -1, sizeof(m_parts10));
}

HudSub_21::~HudSub_21() {
    Release();
}

void HudSub_21::Draw() {
    if (m_flags18 & kFlagHidden) return;
    for (int i = 0; i < kSprites; ++i) {
        const int part = m_parts10[i];
        if (part >= 0 && i == kSpriteLine) {
            Eva::EmVector position = m_position20;
            Eva::EmColor32 fade(0);
            m_sprites00[i]->DrawSimple(part, -1.0f, &position.x, 1.0f, m_angle1c, 1.0f, 1.0f, 1.0f, 1.0f, nullptr, -1.0f,
                                       -1.0f, -1.0f, &fade, 0);
        }
    }
}

void HudSub_21::Hide() {
    m_flags18 |= kFlagHidden;
    for (int i = 0; i < kSprites; ++i) {
        if (m_sprites00[i] != nullptr) {
            m_sprites00[i]->SetVisible(0);
        }
    }
}

void HudSub_21::Show(float angle) {
    Eva::EmSpriteScreen screen;
    Eva::IEmSpriteSystem::GetInstance()->GetScreen(&screen);
    const float radian = angle * (kPi / 180.0f);
    const float x = sinf(radian) * (screen.width * 0.5f);
    const float y = cosf(radian) * (screen.height * 0.5f);
    m_angle1c = (atan2f(x, y) - kPi) * (180.0f / kPi) - 180.0f;
    if (m_flags18 & kFlagHidden) {
        for (int i = 0; i < kSprites; ++i) {
            if (m_parts10[i] < 0 || m_sprites00[i] == nullptr) continue;
            Sprite::Sprite* sprite = m_sprites00[i];
            sprite->SetFrame(0.0f);
            sprite->SetPaused(0);
            sprite->SetVisible(1);
        }
    }
    m_flags18 &= ~kFlagHidden;
}

void HudSub_21::Reset() {
    m_flags18 = kFlagHidden;
    m_angle1c = 0.0f;
}

void HudSub_21::SetSprite(int index, void* provider, void* auxiliary, int part) {
    if (m_sprites00[index] != nullptr || part < 0) return;
    Sprite::Sprite* sprite = new (nullptr, -1, nullptr) Sprite::Sprite();
    sprite->Bind(provider, auxiliary);
    sprite->SetFrame(0.0f);
    sprite->SetPaused(1);
    sprite->SetVisible(0);
    m_sprites00[index] = sprite;
    m_parts10[index] = part;
}

void HudSub_21::Update() {
    if (m_flags18 & kFlagHidden) return;
    for (int i = 0; i < kSprites; ++i) {
        if (m_parts10[i] < 0 || m_sprites00[i] == nullptr) continue;
        Sprite::Sprite* sprite = m_sprites00[i];
        if (i == kSpriteMove) {
            Sprite::sub_140365d00(&m_position20, nullptr, nullptr, nullptr, sprite, m_parts10[i], 0.0f, 0.0f, 0.0f, 0);
        }
        sprite->UpdateFrame();
    }
}
}}}  // namespace XG::Game::Battle
