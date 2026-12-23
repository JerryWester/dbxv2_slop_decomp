#pragma once
#include "Game/Sprite/Sprite.h"

namespace XG {
namespace Game {
namespace Battle {

// Numeric display owned by HudCockpit, without RTTI. GUESS: names.
struct HudSub_09 {
    enum { SPRITE_NUM = 9, FLAG_HIDDEN = 1 };

    HudSub_09();   // 0x1401d3b60
    ~HudSub_09();  // 0x1401d3c70

    void Draw();                                      // 0x1401d3cc0
    void Hide(int animate);                           // 0x1401d3f20
    void Reset();                                     // 0x1401d3f90
    void SetCount(int count);                         // 0x1401d3fc0
    void Bind(int slot, void* provider, void* auxiliary, int node);  // 0x1401d40d0
    void Show(int kind, int comparison);               // 0x1401d4190
    void Update(float seconds);                       // 0x1401d4290

private:
    void ReleaseSprites() {
        for (int i = 0; i < SPRITE_NUM; ++i) {
            if (m_sprites[i]) {
                delete m_sprites[i];
                m_sprites[i] = nullptr;
            }
        }
    }

    static const int kNodes[SPRITE_NUM];  // 0x140f87548

    int m_kind;                         // +0x00, only stored here
    int m_flags;                        // +0x04
    int m_state;                        // +0x08
    int m_style;                        // +0x0c, selected from the count
    Sprite::Sprite* m_sprites[SPRITE_NUM];  // +0x10
    int m_active[SPRITE_NUM];            // +0x58, only cleared here
    int m_nodes[SPRITE_NUM];             // +0x7c
    float m_frame;                      // +0xa0
    int m_units;                        // +0xa4
    int m_tens;                         // +0xa8
    int m_hundreds;                     // +0xac
    int m_other_units;                  // +0xb0
    int m_other_tens;                   // +0xb4
    int m_other_hundreds;               // +0xb8
    int m_comparison;                   // +0xbc
    float m_alpha;                      // +0xc0
};
static_assert(sizeof(HudSub_09) == 0xc8, "HudSub_09 size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
