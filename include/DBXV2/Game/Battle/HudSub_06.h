#pragma once
#include "Eva/EmMath.h"
#include "Game/Sprite/Sprite.h"

namespace XG { namespace Game { namespace Battle {

// A gauge of five sprites that opens and then follows a value from 0 to 100, a
// member of HudCockpit (+0x199f0). No RTTI. GUESS: method and member names.
class HudSub_06 {
public:
    HudSub_06();   // 0x1401cc9e0
    ~HudSub_06();  // 0x1401ae080, folded with another member of the cockpit

    void Draw();                   // 0x1401ccae0
    void Hide();                   // 0x1401ccc30
    void Reset();                  // 0x1401ccc70
    void SetValue(float value);    // 0x1401cccb0
    void SetSprite(int index, void* provider, void* auxiliary, int part);  // 0x1401ccdc0
    int Show();                    // 0x1401cce80, returns the new flags; the cockpit does not use them
    void Update(float elapsed);    // 0x1401ccf30

private:
    enum { kOpening = 0, kGauge = 1, kLow = 2, kTip = 3, kTipNode = 4, kSprites = 5 };
    enum { kFlagShown = 1, kFlagHidden = 2 };

    void Release();

    static const int kUsed[kSprites];  // 0x140f871b8

    int m_flags00;
    Sprite::Sprite* m_sprites08[kSprites];
    float m_frames30[kSprites];  // time of the opening, value of the gauge
    int m_parts44[kSprites];
    Eva::EmVector m_tip60;       // end of the gauge
    Eva::EmVector m_position70;
    float m_alpha80;
};
static_assert(sizeof(HudSub_06) == 0x90, "member of the cockpit");
}}}
