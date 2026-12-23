#pragma once
#include <stddef.h>
#include "Eva/EmMath.h"
#include "Game/Sprite/Sprite.h"

namespace XG {
namespace Game {
namespace Battle {

// Member of HudCockpit without RTTI: a round radar around a point of the world
// with up to eight marks. GUESS: all names.
class HudSub_11 {
public:
    enum { LAST_OTHER = 6, TARGET = 7, MARK_NUM = 8, SPRITE_NUM = 11 };  // the last mark is the target
    enum { FLAG_OPEN = 1, FLAG_WIDE = 2, FLAG_SHOWN = 4 };

    // A place on the radar in the units of the screen, from its center.
    struct Mark {
        int active;              // +0x00
        Eva::EmVector position;  // +0x10
        int sprite;              // +0x20 index in m_sprites or -1
        float frame;             // +0x24
        float angle;             // +0x28 degrees
    };

    HudSub_11();   // 0x1401de010
    ~HudSub_11();  // 0x1401de1d0

    void ToggleWide();                                  // 0x1401de220
    void Draw();                                        // 0x1401de2d0
    void Hide(int at_once);                             // 0x1401de500
    void Reset();                                       // 0x1401de520
    void SetView(int mode, float heading, float near_range, float wide_range, const Eva::EmVector* origin,
                 float yaw);                            // 0x1401de5b0
    void SetOther(int index, const Eva::EmVector* position, const Eva::EmVector* offset);  // 0x1401de720
    void SetTarget(const Eva::EmVector* position, const Eva::EmVector* offset);            // 0x1401de7a0
    // Returns whether the place is outside of the radar.
    int SetMark(int index, int sprite, const Eva::EmVector* position, const Eva::EmVector* offset, int turned,
                int drop_outside);                      // 0x1401de7d0
    void Bind(void* provider, void* auxiliary);         // 0x1401dec10
    void Show();                                        // 0x1401decf0
    void Update();                                      // 0x1401ded00

private:
    static const int kNodes[SPRITE_NUM];  // 0x140f87e28

    void ReleaseSprites() {
        for (int i = 0; i < SPRITE_NUM; ++i) {
            if (m_sprites[i]) {
                delete m_sprites[i];
                m_sprites[i] = nullptr;
            }
        }
    }

    int m_flags;                             // +0x000
    Mark m_marks[MARK_NUM];                  // +0x010
    Eva::EmVector m_center;                  // +0x190
    float m_alpha;                           // +0x1a0
    float m_heading;                         // +0x1a4
    float m_range;                           // +0x1a8
    float m_near_range;                      // +0x1ac
    float m_wide_range;                      // +0x1b0
    float m_zoom;                            // +0x1b4 0 (near) to 7 (wide)
    int m_mode;                              // +0x1b8 only stored here
    Sprite::Sprite* m_sprites[SPRITE_NUM];   // +0x1c0
    int m_nodes[SPRITE_NUM];                 // +0x218
    Eva::EmVector m_origin;                  // +0x250
    float m_yaw;                             // +0x260
    float m_beat;                            // +0x264 frame of the marks, 0 to 34
};
static_assert(offsetof(HudSub_11::Mark, position) == 0x10 && sizeof(HudSub_11::Mark) == 0x30, "HudSub_11::Mark layout");
static_assert(sizeof(HudSub_11) == 0x270, "HudSub_11 size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
