#pragma once
#include "Eva/EmMath.h"
#include "Game/Sprite/Sprite.h"

namespace XG {
namespace Eva {
class EmDrawContext;
}
namespace Game {
namespace Battle {

// The announcements in the middle of the screen in a figure battle (vtable
// 0x14111c8e8). GUESS: all names but that of the class.
class TtlHudAnnounce {
public:
    enum { SPRITE_COUNT = 6, RESOURCE_COUNT = 4 };

    enum Text {
        TEXT_TURN = 1,  // with the number of the turn
        TEXT_TEAM = 3   // at the place of one of the teams
    };

    // The sprite files and what belongs to them.
    struct Resources {
        void* providers00[RESOURCE_COUNT];
        void* auxiliaries20[RESOURCE_COUNT];
    };

    TtlHudAnnounce();           // 0x140873a20
    virtual ~TtlHudAnnounce();  // 0x140873ae0

    void Draw(Eva::EmDrawContext* context);  // 0x140873bf0
    int IsBusy();                            // 0x140873cf0
    void Show(int text, int team);           // 0x140873d60
    void Clear();                            // 0x140873f50
    void Reset();                            // 0x140873fd0
    void Setup(const Resources* resources);  // 0x140874000
    void Update();                           // 0x1408740e0

private:
    void Release();

    int m_setup10;
    Sprite::Sprite* m_sprites18[SPRITE_COUNT];
    int m_nodes48[SPRITE_COUNT];
    float m_numbers60[SPRITE_COUNT];
    Eva::EmVector m_position80;
};
static_assert(sizeof(TtlHudAnnounce) == 0x90, "element size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
