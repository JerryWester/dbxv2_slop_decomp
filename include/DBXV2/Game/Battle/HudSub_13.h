#pragma once
#include <string>
#include "Game/Battle/HudText.h"
#include "Game/Sprite/Sprite.h"

namespace XG {
namespace Game {
namespace Battle {

// Member of HudCockpit without RTTI: two counts that are compared, each with a
// bar, a number and a time, and the marks that light up for a share of a full
// count. GUESS: all names.
class HudSub_13 {
public:
    enum { SIDE_NUM = 2, SPRITE_NUM = 25 };
    enum { COUNT_FULL = 2, COUNT_NUM = 3 };  // the first two are those of the sides

    HudSub_13();   // 0x1401d9700
    ~HudSub_13();  // 0x1401d9a50

    void DrawTexts(Eva::EmDrawContext* context);            // 0x1401d9ab0
    void DrawSprites();                                     // 0x1401d9b00
    void Reset();                                           // 0x1401d9e30
    void Bind(int index, void* provider, void* auxiliary);  // 0x1401da000
    void Update();                                          // 0x1401da030

private:
    enum State { WAITING, STARTED, FIRST, SECOND, THIRD, REACHED, ENDING };

    // How a sprite is played.
    struct Play {
        float frame = -1.0f;
        int node = 0;
    };
    struct Time {
        float full = 0.0f;
        float left = 0.0f;
        void Clear() {
            full = 0.0f;
            left = 0.0f;
        }
    };
    // What a sprite shows. The first ones show a count, the others a time.
    struct Source {
        int value;
        int text;   // the count that is written at the sprite
        int align;
    };
    struct Written {
        std::wstring items[COUNT_NUM];
    };
    // Retail clears the texts before it constructs them, which cl does for the
    // implicit constructor of a struct.
    struct Texts {
        HudText items[COUNT_NUM];
    };
    static const Source kSources[SPRITE_NUM];  // 0x140f878c0
    static const int kNodes[SPRITE_NUM];       // 0x140f879f0

    void Release();              // 0x1401d9be0
    void Init();                 // 0x1401d9c80
    void UpdateTimes();          // 0x1401da080
    void UpdateState(int side);  // 0x1401da450
    void UpdateCounts();         // 0x1401da780
    static void SetShown(Sprite::Sprite* sprite, int is_shown) {
        if (sprite) {
            sprite->SetPaused(!is_shown);
            sprite->SetVisible(is_shown);
        }
    }

    Sprite::Sprite* m_sprites[SPRITE_NUM];  // +0x000
    Play m_plays[SPRITE_NUM];               // +0x0c8
    Texts m_texts;                          // +0x190
    Written m_written;                      // +0x2e0, what the texts show
    int m_counts[COUNT_NUM];                // +0x340
    Time m_times[SIDE_NUM];                 // +0x34c
    int m_states[SIDE_NUM];                 // +0x35c
};
static_assert(sizeof(HudSub_13) == 0x368, "HudSub_13");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
