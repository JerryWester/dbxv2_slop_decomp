#pragma once
#include "Eva/EmMath.h"
#include "Game/Sprite/Sprite.h"

namespace XG { namespace Game { namespace Battle {

// The line between the two halves of a divided screen, a member of HudCockpit
// (+0x1b840). No RTTI. GUESS: method and member names.
class HudSub_21 {
public:
    HudSub_21();   // 0x1401c8f40
    ~HudSub_21();  // 0x1401c8fc0

    void Draw();             // 0x1401c9010
    void Hide();             // 0x1401c9110
    void Show(float angle);  // 0x1401c9150, starts the sprites at the angle of the line
    void Reset();            // 0x1401c92a0
    void SetSprite(int index, void* provider, void* auxiliary, int part);  // 0x1401c92b0
    void Update();           // 0x1401c9370

private:
    enum { kSpriteLine = 0, kSpriteMove = 1, kSprites = 2 };
    enum { kFlagHidden = 1 };

    void Release();

    Sprite::Sprite* m_sprites00[kSprites];
    int m_parts10[kSprites];
    int m_flags18;
    float m_angle1c;  // degrees
    Eva::EmVector m_position20;
};
static_assert(sizeof(HudSub_21) == 0x30, "member of the cockpit");
}}}
