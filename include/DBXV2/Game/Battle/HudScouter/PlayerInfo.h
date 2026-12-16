#pragma once
#include "Game/Battle/HudScouter/NpcInfo.h"

namespace XG { namespace Game { namespace Battle { namespace HudScouter {
// Minimum observed caller ABI. Own RTTI proves NpcInfo at +0; original
// allocation extent, field names/access and complete API remain unknown.
class PlayerInfo : public NpcInfo {
public:
    PlayerInfo();
    void vf01() override;
    void vf02(const XG::Game::Sprite::Sprite* sprite) override;
    void vf03(void* provider, void* auxiliary) override;
    void vf04() override;
    void vf05() override;
    void vf06() override;

    XG::Game::Sprite::Sprite* m_sprites190[12];
    int m_indices1f0[12];
    unsigned int m_word220;
    unsigned int m_word224;
    unsigned int m_word228;
    float m_value22c;
    float m_value230;
    unsigned int m_word234;
    Eva::EmVector m_position240;
    Eva::EmVector m_scale250;
    Eva::EmVector m_position260;
    Eva::EmVector m_scale270;
};
static_assert(offsetof(PlayerInfo, m_sprites190) == 0x190, "observed Sprite receivers");
static_assert(offsetof(PlayerInfo, m_indices1f0) == 0x1f0, "observed signed draw indices");
static_assert(offsetof(PlayerInfo, m_word220) == 0x220, "observed raw state words");
static_assert(offsetof(PlayerInfo, m_value22c) == 0x22c, "observed float-to-digit value");
static_assert(offsetof(PlayerInfo, m_value230) == 0x230, "observed second float-to-digit value");
static_assert(offsetof(PlayerInfo, m_position240) == 0x240, "observed first position");
static_assert(offsetof(PlayerInfo, m_scale270) == 0x270, "observed second scale");
static_assert(sizeof(PlayerInfo) >= 0x280, "minimum touched extent, not allocation proof");
}}}}
