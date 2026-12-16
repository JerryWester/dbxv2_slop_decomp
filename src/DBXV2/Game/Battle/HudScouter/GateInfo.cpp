#include "Game/Battle/HudScouter/GateInfo.h"
#include "Game/Sprite/System.h"
#include "XG/HeapManager.h"

namespace XG { namespace Game { namespace Battle { namespace HudScouter {
GateInfo::GateInfo()
    : m_sprites150{}, m_indices158{-1}, m_word15c(0),
      m_position160(Eva::EmMathConst::vZero) {}

void GateInfo::vf01() {
    ObjectInfo::vf01();
    m_indices158[0] = -1;
    m_word15c = 0;
    m_position160 = Eva::EmMathConst::vZero;
}

void GateInfo::vf02(const XG::Game::Sprite::Sprite* sprite) {
    ObjectInfo::vf02(sprite);
    // Exact scalar bit patterns were read from owned, readonly data references.
    float frame = (m_vector50.z - 0.985000014f) * 100.000099f;
    if (!(frame >= 0.0f))
        frame = 0.0f;
    else if (frame > 1.0f)
        frame = 1.0f;
    m_position160 = m_vector50;
    if (sprite) {
        Eva::EmVector position;
        XG::Game::Sprite::sub_140365d00(&position, nullptr, nullptr, nullptr,
                                      sprite, 0x2e, frame * 100.0f,
                                      0.0f, 0.0f, 0);
        m_position160 = m_position160 + position;
    }
    XG::Game::Sprite::Sprite* owned = m_sprites150[0];
    if (owned) {
        owned->SetPaused(m_word15c == 0);
        owned->SetVisible(m_word15c);
    }
}

void GateInfo::vf03(void* provider, void* auxiliary) {
    ObjectInfo::vf03(provider, auxiliary);
    if (!m_sprites150[0]) {
        XG::Game::Sprite::Sprite* sprite = XG_NEW XG::Game::Sprite::Sprite;
        sprite->Bind(provider, auxiliary);
        sprite->SetFrame(0.0f);
        sprite->SetPaused(1);
        sprite->SetVisible(0);
        m_sprites150[0] = sprite;
    }
}

void GateInfo::vf04() {
    unsigned __int64* entry = m_opaque08;
    std::size_t remaining = 4;
    do {
        // The owned call uses the existing Sprite virtual deleting slot. These
        // are caller views of raw base words; the base declaration is unchanged.
        if (*entry) {
            delete reinterpret_cast<XG::Game::Sprite::Sprite*>(*entry);
            *entry = 0;
        }
        ++entry;
    } while (--remaining);
    if (m_sprites150[0]) {
        delete m_sprites150[0];
        m_sprites150[0] = nullptr;
    }
}

void GateInfo::vf05() {
    const unsigned __int64* entry = m_opaque08;
    std::size_t remaining = 4;
    do {
        if (*entry)
            reinterpret_cast<XG::Game::Sprite::Sprite*>(*entry)->UpdateFrame();
        ++entry;
    } while (--remaining);
    if (m_sprites150[0])
        m_sprites150[0]->UpdateFrame();
}

void GateInfo::vf06() {
    ObjectInfo::vf06();
    for (std::ptrdiff_t i = 0; i < 1; ++i) {
        XG::Game::Sprite::Sprite* sprite = m_sprites150[i];
        // Two observed 32-bit checks within the unchanged raw base word.
        if (sprite && static_cast<unsigned int>(m_opaque38) != 0 &&
            static_cast<unsigned int>(m_opaque38 >> 32) != 0) {
            Eva::EmVector position(Eva::EmMathConst::vZero);
            Eva::EmVector scale(Eva::EmMathConst::vOne);
            if (i == 0)
                position = m_position160;
            sprite->DrawSimple(m_indices158[i], -1.0f, &position.x,
                               1.0f, 0.0f, scale.x, scale.y, 1.0f, 1.0f,
                               nullptr, -1.0f, -1.0f, -1.0f, nullptr, 0);
        }
    }
}
}}}}
