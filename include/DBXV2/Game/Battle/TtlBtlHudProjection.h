#pragma once
#include "Game/Sprite/Sprite.h"

namespace XG {
namespace Eva {
class EmDrawContext;
}
namespace Game {
namespace Battle {

// The projection behind the data of a figure in a figure battle (vtable
// 0x14111e348). Three panels, each with an animation for opening, for staying
// open and for closing. GUESS: all names but that of the class.
class TtlBtlHudProjection {
public:
    enum Panel { PANEL_0, PANEL_LOW, PANEL_HIGH, PANEL_COUNT };

    TtlBtlHudProjection();           // 0x14088ba00
    virtual ~TtlBtlHudProjection();  // 0x14088bb40

    void Draw(Eva::EmDrawContext* context);       // 0x14088bc60
    int IsOpen(int panel);                        // 0x14088bd40
    void ClosePanel(int panel, int immediately);  // 0x14088bd60
    void Close(int immediately);                  // 0x14088be20
    void Reset();                                 // 0x14088be40
    void Setup(void* provider, void* auxiliary);  // 0x14088bec0
    void OpenPanel(int panel);                    // 0x14088bfa0
    // The values up to 2 use one panel, all others the second one.
    void Show(unsigned int value);                // 0x14088c0b0
    void Update(float seconds);                   // 0x14088c220

private:
    enum State { STATE_CLOSED, STATE_OPENING, STATE_OPEN, STATE_CLOSING };

    struct Animation {
        int node00;
        float start04;
        float end08;
    };

    struct Item {
        float frame00;
        int state04;
        Sprite::Sprite* sprite08;
        int node10;
        const Animation* animation18;
        int unk20;

        Item() : frame00(0.0f), state04(STATE_CLOSED), sprite08(nullptr), node10(-1), animation18(nullptr), unk20(0) {}
    };

    static const Animation s_animations[PANEL_COUNT][3];

    void Release();
    void CloseAll();
    void ChangeState(int panel, int state);
    void SetState(int panel, int state);  // 0x14088c3b0
    void Open(int panel);

    int m_setup08;
    Item m_items10[PANEL_COUNT];
    int m_value88;
};
static_assert(sizeof(TtlBtlHudProjection) == 0x90, "element size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
