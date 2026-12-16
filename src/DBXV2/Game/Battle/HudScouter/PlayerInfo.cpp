#include "Game/Battle/HudScouter/PlayerInfo.h"
#include "Game/Sprite/System.h"
#include "XG/HeapManager.h"
#include <cstring>

namespace XG { namespace Game { namespace Battle { namespace HudScouter {
PlayerInfo::PlayerInfo()
    : m_word220(0), m_word224(0), m_word228(0), m_value22c(0.0f),
      m_value230(0.0f), m_word234(0), m_position240(Eva::EmMathConst::vZero),
      m_scale250(Eva::EmMathConst::vOne), m_position260(Eva::EmMathConst::vZero),
      m_scale270(Eva::EmMathConst::vOne) {
    std::memset(m_sprites190, 0, sizeof(m_sprites190));
    m_indices1f0[0] = -1;
    m_indices1f0[1] = -1;
    m_indices1f0[2] = -1;
    m_indices1f0[3] = -1;
    m_indices1f0[4] = -1;
    m_indices1f0[5] = -1;
    m_indices1f0[6] = -1;
    m_indices1f0[7] = -1;
    m_indices1f0[8] = -1;
    m_indices1f0[9] = -1;
    m_indices1f0[10] = -1;
    m_indices1f0[11] = -1;
}

void PlayerInfo::vf01() {
    ObjectInfo::vf01();
    m_indices170[0] = -1;
    m_indices170[1] = -1;
    m_indices170[2] = -1;
    m_indices170[3] = -1;
    m_word184 = 1;
    m_indices1f0[0] = -1;
    m_indices1f0[1] = -1;
    m_indices1f0[2] = -1;
    m_indices1f0[3] = -1;
    m_indices1f0[4] = -1;
    m_indices1f0[5] = -1;
    m_indices1f0[6] = -1;
    m_indices1f0[7] = -1;
    m_indices1f0[8] = -1;
    m_indices1f0[9] = -1;
    m_indices1f0[10] = -1;
    m_indices1f0[11] = -1;
    m_word220 = 0;
    m_word224 = 0;
    m_value22c = 0.0f;
    m_value230 = 0.0f;
    m_word180 = 0;
    m_word234 = 0;
    m_position240 = Eva::EmMathConst::vZero;
    m_scale250 = Eva::EmMathConst::vOne;
    m_position260 = Eva::EmMathConst::vZero;
    m_scale270 = Eva::EmMathConst::vOne;
}

void PlayerInfo::vf02(const XG::Game::Sprite::Sprite* sprite) {
    if (m_word220)
        m_opaque38 &= 0xffffffff00000000ull;
    if (static_cast<unsigned int>(m_opaque40 >> 32)) {
        m_value22c = 0.0f;
        m_value230 = 0.0f;
        m_word180 = 0;
    }
    float frame = (m_vector50.z - 0.985000014f) * 100.000099f;
    if (!(frame >= 0.0f))
        frame = 0.0f;
    else if (frame > 1.0f)
        frame = 1.0f;
    frame *= 100.0f;
    Eva::EmVector offset(Eva::EmMathConst::vZero);
    if (sprite)
        XG::Game::Sprite::sub_140365d00(&offset, nullptr, nullptr, nullptr,
                                      sprite, 0x11, frame, 0.0f, 0.0f, 0);
    ObjectInfo::vf02(sprite);
    if (m_word184) {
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
    // The caller writes three 32-bit entries in the raw base-word span,
    // repeating that row three times. No nominal base field type is inferred.
    const unsigned int index = m_word224 ? 0x19 : 0x18;
    for (std::size_t row = 0; row < 3; ++row) {
        unsigned int* entry = reinterpret_cast<unsigned int*>(&m_opaque08[4]);
        std::size_t remaining = 3;
        do { *entry++ = index; } while (--remaining);
    }
    for (int i = 0; i < 6; ++i) {
        XG::Game::Sprite::Sprite* target = m_sprites190[i];
        int value;
        if (m_word228)
            value = 10;
        else {
            value = static_cast<int>(m_value22c);
            for (int j = 0; j < i; ++j)
                value /= 10;
            value %= 10;
        }
        target->SetFrame(static_cast<float>(value));
        target->SetPaused(1);
        target->SetVisible(static_cast<unsigned int>(m_opaque40 >> 32) == 0);
    }
    int node = static_cast<unsigned int>(m_opaque40) ? 0x0d : 0x0f;
    m_position240 = m_vector50 + offset;
    m_scale250 = Eva::EmMathConst::vOne;
    if (sprite) {
        Eva::EmVector value;
        XG::Game::Sprite::sub_140365d00(&value, nullptr, nullptr, nullptr,
                                      sprite, node, 6.0f, 0.0f, 0.0f, 0);
        m_position240 = m_position240 + value;
        XG::Game::Sprite::sub_140365d00(nullptr, nullptr, &value, nullptr,
                                      sprite, node, frame, 0.0f, 0.0f, 0);
        m_scale250 = value;
    }
    for (int i = 0; i < 6; ++i) {
        XG::Game::Sprite::Sprite* target = m_sprites190[i + 6];
        int value = static_cast<int>(m_value230);
        for (int j = 0; j < i; ++j)
            value /= 10;
        target->SetFrame(static_cast<float>(value % 10));
        target->SetPaused(1);
        target->SetVisible(static_cast<unsigned int>(m_opaque40 >> 32) == 0);
    }
    node = static_cast<unsigned int>(m_opaque40) ? 0x0e : 0x10;
    m_position260 = offset + m_vector50;
    m_scale270 = Eva::EmMathConst::vOne;
    if (sprite) {
        Eva::EmVector value;
        XG::Game::Sprite::sub_140365d00(&value, nullptr, nullptr, nullptr,
                                      sprite, node, 6.0f, 0.0f, 0.0f, 0);
        m_position260 = m_position260 + value;
        XG::Game::Sprite::sub_140365d00(nullptr, nullptr, &value, nullptr,
                                      sprite, node, frame, 0.0f, 0.0f, 0);
        m_scale270 = value;
    }
}

void PlayerInfo::vf03(void* provider, void* auxiliary) {
    ObjectInfo::vf03(provider, auxiliary);
    {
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
    {
        XG::Game::Sprite::Sprite** entry = m_sprites190;
        std::size_t remaining = 12;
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
}

void PlayerInfo::vf04() {
    {
        unsigned __int64* entry = m_opaque08;
        std::size_t remaining = 4;
        do {
            if (*entry) {
                delete reinterpret_cast<XG::Game::Sprite::Sprite*>(*entry);
                *entry = 0;
            }
            ++entry;
        } while (--remaining);
    }
    {
        XG::Game::Sprite::Sprite** entry = m_sprites150;
        std::size_t remaining = 4;
        do {
            if (*entry) {
                delete *entry;
                *entry = 0;
            }
            ++entry;
        } while (--remaining);
    }
    {
        XG::Game::Sprite::Sprite** entry = m_sprites190;
        std::size_t remaining = 12;
        do {
            if (*entry) {
                delete *entry;
                *entry = 0;
            }
            ++entry;
        } while (--remaining);
    }
}

void PlayerInfo::vf05() {
    {
        const unsigned __int64* entry = m_opaque08;
        std::size_t remaining = 4;
        do {
            if (*entry) {
                (reinterpret_cast<XG::Game::Sprite::Sprite*>(*entry))->UpdateFrame();
            }
            ++entry;
        } while (--remaining);
    }
    {
        XG::Game::Sprite::Sprite* const* entry = m_sprites150;
        std::size_t remaining = 4;
        do {
            if (*entry) {
                (*entry)->UpdateFrame();
            }
            ++entry;
        } while (--remaining);
    }
    {
        XG::Game::Sprite::Sprite* const* entry = m_sprites190;
        std::size_t remaining = 12;
        do {
            if (*entry) {
                (*entry)->UpdateFrame();
            }
            ++entry;
        } while (--remaining);
    }
}

void PlayerInfo::vf06() {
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
    for (std::ptrdiff_t i = 0; i < 12; ++i) {
        XG::Game::Sprite::Sprite* sprite = m_sprites190[i];
        if (sprite && static_cast<unsigned int>(m_opaque38) != 0 &&
            static_cast<unsigned int>(m_opaque38 >> 32) != 0) {
            Eva::EmVector position(Eva::EmMathConst::vZero);
            Eva::EmVector scale(Eva::EmMathConst::vOne);
            if (static_cast<std::size_t>(i) <= 5) {
                position = m_position240;
                scale = m_scale250;
            } else if (static_cast<std::size_t>(i - 6) <= 5) {
                position = m_position260;
                scale = m_scale270;
            }
            sprite->DrawSimple(m_indices1f0[i], -1.0f, &position.x,
                               1.0f, 0.0f, scale.x, scale.y, 1.0f, 1.0f,
                               nullptr, -1.0f, -1.0f, -1.0f, nullptr, 0);
        }
    }
}
}}}}
