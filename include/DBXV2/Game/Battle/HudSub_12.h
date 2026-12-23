#pragma once
#include "Eva/EmMath.h"
#include "Game/Sprite/Sprite.h"

namespace XG { namespace Game { namespace Battle {

// A row of up to seven marks that light up one by one, a member of HudCockpit
// (+0x1a720). No RTTI. GUESS: method and member names.
class HudSub_12 {
public:
    enum { kMarks = 7 };

    HudSub_12();   // 0x1401ca000
    ~HudSub_12();  // 0x1401ca210

    void Draw();                   // 0x1401ca260
    void Reset();                  // 0x1401ca3b0
    void SetCount(int count);      // 0x1401ca440, the number of marks in the row
    void SetShown(int is_shown);   // 0x1401ca4b0
    void SetMark(int index, int value, int is_lit);  // 0x1401ca4c0
    void SetSprite(int index, void* provider, void* auxiliary, int part);  // 0x1401ca6a0
    void Update();                 // 0x1401ca760

private:
    enum {
        kSpriteRow = 0,
        kSpriteMark = 1,
        kSpriteLight = kSpriteMark + kMarks,
        kSpriteFrame = 15,
        kSpriteExtra = 16,
        kSpritePlaces = 17,  // not drawn; its nodes give the places
        kSprites = 18
    };

    void Release();

    int m_is_closing00;  // play the end of the movement when it is hidden
    int m_is_shown04;
    int m_is_extra08;
    int m_count0c;
    Sprite::Sprite* m_sprites10[kSprites];
    int m_partsa0[kSprites];
    int m_is_lite8[kMarks];
    int m_values104[kMarks];
    Eva::EmVector m_position120;
    float m_alpha130;
    Eva::EmVector m_offsets140[kMarks];  // of the lights
};
static_assert(sizeof(HudSub_12) == 0x1b0, "member of the cockpit");
}}}
