#pragma once
#include "Game/Sprite/Sprite.h"

namespace XG {
namespace Eva {
class EmDrawContext;
}
namespace Game {
namespace Battle {

// The cut-in of a figure in a figure battle (vtable 0x14111ccf8). GUESS: all
// names but that of the class.
class TtlHudCutIn {
public:
    enum { SPRITE_COUNT = 4 };

    TtlHudCutIn();           // 0x140875ae0
    virtual ~TtlHudCutIn();  // 0x140875b90

    void Draw(Eva::EmDrawContext* context);       // 0x140875ca0
    void Reset();                                 // 0x140875d90
    void Setup(void* provider, void* auxiliary);  // 0x140875db0
    // Returns nonzero if there is something to show for the figure.
    int Show(int kind, int mob);                  // 0x140875e80
    void Update();                                // 0x140875fb0

private:
    void Release();

    int m_setup08;
    int m_mob0c;
    Sprite::Sprite* m_sprites10[SPRITE_COUNT];
    int m_nodes30[SPRITE_COUNT];
};
static_assert(sizeof(TtlHudCutIn) == 0x40, "element size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
