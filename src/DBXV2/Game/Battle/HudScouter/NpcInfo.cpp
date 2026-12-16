#include "Game/Battle/HudScouter/NpcInfo.h"
#include "XG/HeapManager.h"

namespace XG { namespace Game { namespace Battle { namespace HudScouter {
NpcInfo::NpcInfo()
    : m_sprites150{}, m_indices170{-1, -1, -1, -1}, m_word180(0), m_word184(1) {}

void NpcInfo::vf01() {
    ObjectInfo::vf01();
    m_indices170[0] = -1;
    m_indices170[1] = -1;
    m_indices170[2] = -1;
    m_indices170[3] = -1;
    m_word180 = 0;
    m_word184 = 1;
}

void NpcInfo::vf02(const XG::Game::Sprite::Sprite* sprite) {
    ObjectInfo::vf02(sprite);
    if (m_word184 != 0) {
        for (int i = 0; i < 4; ++i) {
            XG::Game::Sprite::Sprite* target = m_sprites150[i];
            int value = m_word180;
            for (int j = 0; j < i; ++j)
                value /= 10;
            target->SetFrame(static_cast<float>(value % 10));
            target->SetPaused(1);
            target->SetVisible(static_cast<unsigned int>(m_opaque40 >> 32) == 0);
        }
    }
}

void NpcInfo::vf03(void* provider, void* auxiliary) {
    ObjectInfo::vf03(provider, auxiliary);
    XG::Game::Sprite::Sprite** entry = m_sprites150;
    std::size_t remaining = 4;
    do {
        if (!*entry) {
            XG::Game::Sprite::Sprite* sprite = XG_NEW XG::Game::Sprite::Sprite;
            sprite->Bind(provider, auxiliary);
            sprite->SetFrame(0.0f);
            sprite->SetPaused(1);
            sprite->SetVisible(0);
            *entry = sprite;
        }
        ++entry;
    } while (--remaining);
}

void NpcInfo::vf04() {
    unsigned __int64* entry = m_opaque08;
    std::size_t remaining = 4;
    do {
        if (*entry) {
            delete reinterpret_cast<XG::Game::Sprite::Sprite*>(*entry);
            *entry = 0;
        }
        ++entry;
    } while (--remaining);
    XG::Game::Sprite::Sprite** sprite = m_sprites150;
    remaining = 4;
    do {
        if (*sprite) {
            delete *sprite;
            *sprite = nullptr;
        }
        ++sprite;
    } while (--remaining);
}

void NpcInfo::vf05() {
    const unsigned __int64* entry = m_opaque08;
    std::size_t remaining = 4;
    do {
        if (*entry)
            reinterpret_cast<XG::Game::Sprite::Sprite*>(*entry)->UpdateFrame();
        ++entry;
    } while (--remaining);
    XG::Game::Sprite::Sprite* const* sprite = m_sprites150;
    remaining = 4;
    do {
        if (*sprite)
            (*sprite)->UpdateFrame();
        ++sprite;
    } while (--remaining);
}

void NpcInfo::vf06() {
    ObjectInfo::vf06();
    for (std::ptrdiff_t i = 0; i < 4; ++i) {
        XG::Game::Sprite::Sprite* sprite = m_sprites150[i];
        if (sprite && static_cast<unsigned int>(m_opaque38) != 0 &&
            static_cast<unsigned int>(m_opaque38 >> 32) != 0 &&
            (m_word184 != 0 || static_cast<std::size_t>(i) > 3)) {
            Eva::EmVector position(Eva::EmMathConst::vZero);
            if (static_cast<std::size_t>(i) <= 3)
                position = m_vectorA0;
            sprite->DrawSimple(m_indices170[i], -1.0f, &position.x,
                               1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f,
                               nullptr, -1.0f, -1.0f, -1.0f, nullptr, 0);
        }
    }
}
}}}}
