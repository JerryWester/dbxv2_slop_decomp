#pragma once
#include "Eva/EmMath.h"
#include "Game/Sprite/Sprite.h"

namespace XG { namespace Game { namespace Battle {

// Counts the hits and the damage of a combo with the digits of 22 sprites, a
// member of HudCockpit (+0x19a90). No RTTI. GUESS: method and member names.
class HudSub_07 {
public:
    HudSub_07();   // 0x1401be8a0
    ~HudSub_07();  // 0x1401be9d0

    void Restart();                      // 0x1401bea20, the next Add starts a new combo
    void Draw();                         // 0x1401bea30
    void Reset();                        // 0x1401bec30
    void Add(int damage, int hits);      // 0x1401bec80
    void SetSprite(int index, void* provider, void* auxiliary, int part);  // 0x1401bed00
    int Show();                          // 0x1401bedc0, returns the flags
    void Update();                       // 0x1401bee70

private:
    // The sprites, numbered by what they show. The digits start with the ones.
    enum {
        kBase = 0,
        kDamage = 1,       // 5 digits
        kTotal = 6,        // 5 digits
        kBestTotal = 11,   // 5 digits
        kHits = 16,        // 2 digits
        kHitsOver = 18,    // instead of the digits from 100 hits on
        kBestHits = 19,    // 2 digits
        kBestHitsOver = 21,
        kSprites = 22
    };
    enum { kFlagShown = 1, kFlagHidden = 2 };
    enum { kMaxDamage = 99999, kMaxHits = 99 };

    void Release();

    static const int kUsed[kSprites];  // 0x140f86470

    int m_flags00;
    Sprite::Sprite* m_sprites08[kSprites];
    float m_digitsb8[kSprites];  // frame of the digit, -1 = not drawn
    int m_parts110[kSprites];
    int m_restart168;
    Eva::EmVector m_position170;
    float m_alpha180;
    int m_damage184;
    int m_total188;
    int m_bestTotal18c;
    int m_hits190;
    int m_bestHits194;
    int m_hitsOver198;
    int m_bestHitsOver19c;
};
static_assert(sizeof(HudSub_07) == 0x1a0, "member of the cockpit");
}}}
