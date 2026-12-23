#pragma once
#include "Game/Battle/HudText.h"
#include "Game/Sprite/Sprite.h"

namespace XG { namespace Game { namespace Battle {

// The title with up to three lines that DemoResult shows, a member of
// HudCockpit (+0x1ac38). No RTTI. GUESS: method and member names.
class HudSub_14 {
public:
    enum { kLines = 3 };

    HudSub_14();   // 0x1401caad0
    ~HudSub_14();  // 0x1401cabb0

    void DrawTexts(Eva::EmDrawContext* context);  // 0x1401cac00
    void DrawSprites();                           // 0x1401cac80
    int IsFinished();                             // 0x1401cae00
    void Reset();                                 // 0x1401cae30
    void Show();                                  // 0x1401cae40
    void Hide();                                  // 0x1401caef0
    void SetLine(int index, const char* name);    // 0x1401cafa0, name of a message
    void SetSprite(int index, void* provider, void* auxiliary);  // 0x1401cb220
    void Update();                                // 0x1401cb2d0

private:
    enum {
        kSpriteTitlePlace = 0,
        kSpriteLinePlace = 1,
        kSpriteTitle = 4,
        kSpriteLine = 5,
        kSprites = 6,
        kParts = 9
    };

    void Release();     // 0x1401cad60
    void SetupTexts();  // 0x1401cb4f0

    int m_is_ending00;  // while it is 0 the sprites repeat from frame 50
    Sprite::Sprite* m_sprites08[kSprites];
    int m_parts38[kParts];  // only the first six are used
    HudText m_title60;
    HudText m_linesd0[kLines];
};
static_assert(sizeof(HudSub_14) == 0x220, "member of the cockpit");
}}}
