#pragma once
#include "Game/Battle/HudScouter/ObjectInfo.h"
#include "Game/Sprite/Sprite.h"

namespace XG { namespace Game { namespace Battle { namespace HudScouter {
// Caller-ABI view of the RTTI-proven public ObjectInfo subclass. The allocation
// extent, original field names, access and complete behavioral API are unknown.
class GateInfo : public ObjectInfo {
public:
    GateInfo();
    void vf01() override;
    // C161: minimum caller argument views, not recovered original types/constness.
    void vf02(const XG::Game::Sprite::Sprite* sprite) override;
    void vf03(void* provider, void* auxiliary) override;
    void vf04() override;
    void vf05() override;
    void vf06() override;

    XG::Game::Sprite::Sprite* m_sprites150[1];
    int m_indices158[1];
    int m_word15c;
    Eva::EmVector m_position160;
};
static_assert(offsetof(GateInfo, m_sprites150) == 0x150, "observed Sprite receiver slot");
static_assert(offsetof(GateInfo, m_indices158) == 0x158, "observed DrawSimple index");
static_assert(offsetof(GateInfo, m_word15c) == 0x15c, "observed pause/visible word");
static_assert(offsetof(GateInfo, m_position160) == 0x160, "observed vector receiver");
static_assert(sizeof(GateInfo) >= 0x170, "minimum touched source view, not allocation proof");
}}}}
