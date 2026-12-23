#include "Game/Battle/HudSub_07.h"
#include "Eva/EmSprite.h"
#include "XG/Heap.h"
#include <string.h>

namespace XG { namespace Game { namespace Battle {

// Every sprite is in use.
const int HudSub_07::kUsed[kSprites] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21};

inline void HudSub_07::Release() {
    for (int i = 0; i < kSprites; ++i) {
        if (m_sprites08[i] != nullptr) {
            delete m_sprites08[i];
            m_sprites08[i] = nullptr;
        }
    }
}

HudSub_07::HudSub_07()
    : m_restart168(0),
      m_position170(Eva::EmMathConst::vZero),
      m_alpha180(1.0f),
      m_damage184(0),
      m_total188(0),
      m_bestTotal18c(0),
      m_hits190(0),
      m_bestHits194(0),
      m_hitsOver198(0),
      m_bestHitsOver19c(0) {
    memset(m_sprites08, 0, sizeof(m_sprites08));
    memset(m_parts110, 0, sizeof(m_parts110));
    Release();
    Reset();
    for (unsigned char i = 0; i < kSprites; ++i) {
        m_digitsb8[i] = 0.0f;
        m_parts110[i] = -1;
    }
}

HudSub_07::~HudSub_07() {
    Release();
}

void HudSub_07::Restart() {
    m_restart168 = 1;
}

void HudSub_07::Draw() {
    if (m_flags00 & kFlagHidden) return;
    for (int i = 0; i < kSprites; ++i) {
        const int part = m_parts110[i];
        if (part < 0) continue;
        Eva::EmVector position = m_position170;
        const float alpha = m_alpha180;
        float digit = -1.0f;
        Eva::EmColor32 fade(0);
        switch (i) {
        case kDamage: case kDamage + 1: case kDamage + 2: case kDamage + 3: case kDamage + 4:
        case kTotal: case kTotal + 1: case kTotal + 2: case kTotal + 3: case kTotal + 4:
        case kBestTotal: case kBestTotal + 1: case kBestTotal + 2: case kBestTotal + 3: case kBestTotal + 4:
            digit = m_digitsb8[i];
            if (digit < 0.0f) continue;
            break;
        case kHits: case kHits + 1:
            if (m_hitsOver198 != 0) continue;
            digit = m_digitsb8[i];
            if (digit < 0.0f) continue;
            break;
        case kBestHits: case kBestHits + 1:
            if (m_bestHitsOver19c != 0) continue;
            digit = m_digitsb8[i];
            if (digit < 0.0f) continue;
            break;
        case kHitsOver:
            if (m_hitsOver198 == 0) continue;
            break;
        case kBestHitsOver:
            if (m_bestHitsOver19c == 0) continue;
            break;
        }
        m_sprites08[i]->DrawSimple(part, -1.0f, &position.x, alpha, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, nullptr, digit, -1.0f,
                                   -1.0f, &fade, 0);
    }
}

void HudSub_07::Reset() {
    m_flags00 = kFlagHidden;
    m_restart168 = 1;
    m_hits190 = 0;
    m_bestHits194 = 0;
    m_damage184 = 0;
    m_total188 = 0;
    m_bestTotal18c = 0;
    m_hitsOver198 = 0;
    m_bestHitsOver19c = 0;
    m_position170 = Eva::EmMathConst::vZero;
    m_alpha180 = 1.0f;
}

void HudSub_07::Add(int damage, int hits) {
    if (m_restart168) {
        m_damage184 = 0;
        m_total188 = 0;
        m_restart168 = 0;
    }
    if (damage > 0) {
        m_damage184 = damage;
        m_total188 += damage;
        if (m_total188 >= kMaxDamage) m_total188 = kMaxDamage;
        if (m_total188 > m_bestTotal18c) m_bestTotal18c = m_total188;
    }
    m_hits190 = hits;
    m_hitsOver198 = hits > kMaxHits;
    if (hits > m_bestHits194) {
        m_bestHits194 = hits;
        m_bestHitsOver19c = m_hitsOver198;
    }
}

void HudSub_07::SetSprite(int index, void* provider, void* auxiliary, int part) {
    if (m_sprites08[index] != nullptr || part < 0) return;
    Sprite::Sprite* sprite = new (nullptr, -1, nullptr) Sprite::Sprite();
    sprite->Bind(provider, auxiliary);
    sprite->SetFrame(0.0f);
    sprite->SetPaused(1);
    sprite->SetVisible(0);
    m_sprites08[index] = sprite;
    m_parts110[index] = part;
}

int HudSub_07::Show() {
    for (int i = 0; i < kSprites; ++i) {
        if (kUsed[i] < 0) continue;
        Sprite::Sprite* sprite = m_sprites08[i];
        sprite->SetFrame(0.0f);
        sprite->SetPaused(0);
        sprite->SetVisible(1);
        m_digitsb8[i] = 0.0f;
    }
    m_flags00 &= ~kFlagHidden;
    m_flags00 |= kFlagShown;
    return m_flags00;
}

void HudSub_07::Update() {
    if (m_flags00 & kFlagHidden) return;
    for (int i = 0; i < kSprites; ++i) {
        if (kUsed[i] < 0) continue;
        Sprite::Sprite* sprite = m_sprites08[i];
        if (sprite == nullptr) continue;
        switch (i) {
        case kDamage:
            m_digitsb8[i] = static_cast<float>(m_damage184 % 10);
            break;
        case kDamage + 1:
            m_digitsb8[i] = static_cast<float>(m_damage184 < 10 ? -1 : m_damage184 % 100 / 10);
            break;
        case kDamage + 2:
            m_digitsb8[i] = static_cast<float>(m_damage184 < 100 ? -1 : m_damage184 % 1000 / 100);
            break;
        case kDamage + 3:
            m_digitsb8[i] = static_cast<float>(m_damage184 < 1000 ? -1 : m_damage184 % 10000 / 1000);
            break;
        case kDamage + 4:
            m_digitsb8[i] = static_cast<float>(m_damage184 < 10000 ? -1 : m_damage184 / 10000);
            break;
        case kTotal:
            m_digitsb8[i] = static_cast<float>(m_total188 % 10);
            break;
        case kTotal + 1:
            m_digitsb8[i] = static_cast<float>(m_total188 < 10 ? -1 : m_total188 % 100 / 10);
            break;
        case kTotal + 2:
            m_digitsb8[i] = static_cast<float>(m_total188 < 100 ? -1 : m_total188 % 1000 / 100);
            break;
        case kTotal + 3:
            m_digitsb8[i] = static_cast<float>(m_total188 < 1000 ? -1 : m_total188 % 10000 / 1000);
            break;
        case kTotal + 4:
            m_digitsb8[i] = static_cast<float>(m_total188 < 10000 ? -1 : m_total188 / 10000);
            break;
        case kBestTotal:
            m_digitsb8[i] = static_cast<float>(m_bestTotal18c % 10);
            break;
        case kBestTotal + 1:
            m_digitsb8[i] = static_cast<float>(m_bestTotal18c < 10 ? -1 : m_bestTotal18c % 100 / 10);
            break;
        case kBestTotal + 2:
            m_digitsb8[i] = static_cast<float>(m_bestTotal18c < 100 ? -1 : m_bestTotal18c % 1000 / 100);
            break;
        case kBestTotal + 3:
            m_digitsb8[i] = static_cast<float>(m_bestTotal18c < 1000 ? -1 : m_bestTotal18c % 10000 / 1000);
            break;
        case kBestTotal + 4:
            m_digitsb8[i] = static_cast<float>(m_bestTotal18c < 10000 ? -1 : m_bestTotal18c / 10000);
            break;
        case kHits:
            m_digitsb8[i] = static_cast<float>(m_hits190 % 10);
            break;
        case kHits + 1:
            m_digitsb8[i] = static_cast<float>(m_hits190 < 10 ? -1 : m_hits190 / 10);
            break;
        case kBestHits:
            m_digitsb8[i] = static_cast<float>(m_bestHits194 % 10);
            break;
        case kBestHits + 1:
            m_digitsb8[i] = static_cast<float>(m_bestHits194 < 10 ? -1 : m_bestHits194 / 10);
            break;
        }
        sprite->UpdateFrame();
    }
}
}}}  // namespace XG::Game::Battle
