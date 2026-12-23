#include "Game/Battle/HudSub_06.h"
#include "Eva/EmSprite.h"
#include "Game/Sprite/System.h"
#include "XG/Heap.h"
#include <string.h>

namespace XG { namespace Game { namespace Battle {

namespace {
const float kFramesPerSecond = 60.0f;
const float kOpeningEnd = 55.0f;
const float kStartValue = 50.0f;
const float kLowValue = 30.0f;
const float kSpeed = 0.2f;
}  // namespace

// Every sprite is in use.
const int HudSub_06::kUsed[kSprites] = {0, 1, 2, 3, 4};

inline void HudSub_06::Release() {
    for (int i = 0; i < kSprites; ++i) {
        if (m_sprites08[i] != nullptr) {
            delete m_sprites08[i];
            m_sprites08[i] = nullptr;
        }
    }
}

HudSub_06::HudSub_06()
    : m_tip60(Eva::EmMathConst::vZero), m_position70(Eva::EmMathConst::vZero), m_alpha80(1.0f) {
    memset(m_sprites08, 0, sizeof(m_sprites08));
    memset(m_parts44, 0, sizeof(m_parts44));
    Release();
    Reset();
    for (unsigned char i = 0; i < kSprites; ++i) {
        m_frames30[i] = 0.0f;
        m_parts44[i] = -1;
    }
}

void HudSub_06::Draw() {
    if (m_flags00 & kFlagHidden) return;
    for (int i = 0; i < kSprites; ++i) {
        const int part = m_parts44[i];
        if (part < 0) continue;
        Eva::EmVector position = m_position70;
        const float alpha = m_alpha80;
        Eva::EmColor32 fade(0);
        switch (i) {
        case kTip:
            position.v = _mm_add_ps(position.v, m_tip60.v);
            break;
        case kTipNode:
            continue;
        }
        m_sprites08[i]->DrawSimple(part, -1.0f, &position.x, alpha, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, nullptr, -1.0f,
                                   -1.0f, -1.0f, &fade, 0);
    }
}

void HudSub_06::Hide() {
    m_flags00 |= kFlagHidden;
    for (int i = 0; i < kSprites; ++i) {
        m_sprites08[i]->SetVisible(0);
    }
}

void HudSub_06::Reset() {
    m_flags00 = kFlagHidden;
    m_tip60 = Eva::EmMathConst::vZero;
    m_position70 = Eva::EmMathConst::vZero;
    m_alpha80 = 1.0f;
}

void HudSub_06::SetValue(float value) {
    Sprite::Sprite* opening = m_sprites08[kOpening];
    Sprite::Sprite* gauge = m_sprites08[kGauge];
    if (m_frames30[kOpening] <= kOpeningEnd) {
        opening->SetVisible(1);
        gauge->SetVisible(0);
        m_frames30[kGauge] = kStartValue;
        return;
    }
    opening->SetVisible(0);
    gauge->SetVisible(1);
    m_frames30[kGauge] += (value - m_frames30[kGauge]) * kSpeed;
    m_sprites08[kGauge]->SetFrame(m_frames30[kGauge]);
    m_sprites08[kLow]->SetVisible(value < kLowValue);
    Sprite::Sprite* tip = m_sprites08[kTip];
    tip->SetVisible(1);
    tip->SetPaused(0);
    Sprite::sub_140365d00(&m_tip60, nullptr, nullptr, nullptr, tip, kTipNode, m_frames30[kGauge], 0.0f, 0.0f, 0);
}

void HudSub_06::SetSprite(int index, void* provider, void* auxiliary, int part) {
    if (m_sprites08[index] != nullptr || part < 0) return;
    Sprite::Sprite* sprite = new (nullptr, -1, nullptr) Sprite::Sprite;
    sprite->Bind(provider, auxiliary);
    sprite->SetFrame(0.0f);
    sprite->SetPaused(1);
    sprite->SetVisible(0);
    m_sprites08[index] = sprite;
    m_parts44[index] = part;
}

int HudSub_06::Show() {
    for (int i = 0; i < kSprites; ++i) {
        if (kUsed[i] < 0) continue;
        Sprite::Sprite* sprite = m_sprites08[i];
        sprite->SetFrame(0.0f);
        sprite->SetPaused(0);
        sprite->SetVisible(0);
        m_frames30[i] = 0.0f;
    }
    m_flags00 &= ~kFlagHidden;
    m_flags00 |= kFlagShown;
    return m_flags00;
}

void HudSub_06::Update(float elapsed) {
    if (m_flags00 & kFlagHidden) return;
    const float frames = elapsed * kFramesPerSecond;
    for (int i = 0; i < kSprites; ++i) {
        if (kUsed[i] < 0) continue;
        Sprite::Sprite* sprite = m_sprites08[i];
        if (sprite == nullptr) continue;
        switch (i) {
        case kOpening:
            m_frames30[kOpening] += frames;
            sprite->SetFrame(sprite->GetFrameFloat() + frames);
            break;
        case kLow:
        case kTip:
            sprite->SetFrame(sprite->GetFrameFloat() + frames);
            break;
        }
        sprite->UpdateFrame();
    }
}
}}}
