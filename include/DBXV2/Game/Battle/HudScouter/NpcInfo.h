#pragma once
#include "Game/Battle/HudScouter/ObjectInfo.h"
#include "Game/Sprite/Sprite.h"

namespace XG { namespace Game { namespace Battle { namespace HudScouter {
// Observed caller ABI only. RTTI puts ObjectInfo at +0; no native allocation
// extent or original semantic API is asserted. Shared deleting slot is unlisted.
class NpcInfo : public ObjectInfo {
public:
    NpcInfo();
    void vf01() override;
    void vf02(const XG::Game::Sprite::Sprite* sprite) override;
    void vf03(void* provider, void* auxiliary) override;
    void vf04() override;
    void vf05() override;
    void vf06() override;

    XG::Game::Sprite::Sprite* m_sprites150[4]; // observed null/create/update/delete receivers
    int m_indices170[4];                     // observed signed draw indices
    int m_word180;                           // observed signed decimal decomposition
    int m_word184;                           // observed conditional gate, initialized to one
};
static_assert(offsetof(NpcInfo, m_sprites150) == 0x150, "observed sprite callers");
static_assert(offsetof(NpcInfo, m_indices170) == 0x170, "observed index callers");
static_assert(offsetof(NpcInfo, m_word180) == 0x180, "observed decimal word");
static_assert(offsetof(NpcInfo, m_word184) == 0x184, "observed gate word");
static_assert(sizeof(NpcInfo) >= 0x188, "minimum accessed source view, not allocation proof");
}}}}
