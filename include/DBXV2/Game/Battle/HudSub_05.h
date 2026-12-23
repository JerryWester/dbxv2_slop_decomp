#pragma once
#include <string>
#include <vector>
#include "Eva/EmMath.h"
#include "Game/Common/Message/TextDraw.h"

namespace XG {
namespace Game {
namespace Sprite {
class Sprite;
}
namespace Battle {

// Names, icons and gauges above the fighters on the battle display.
// No RTTI: the class keeps the name of its place in HudCockpit.
// GUESS: member and method names.
class HudSub_05 {
public:
    enum { FIGHTER_NUM = 8 };
    enum Mode { MODE_GAUGE, MODE_GAUGE_ONLY, MODE_ICON };

    HudSub_05();   // 0x1401dd130
    ~HudSub_05();  // 0x1401dd3c0

    // The order is the drawing order, see Update.
    void DrawName(Eva::EmDrawContext* context, unsigned int order);     // 0x1401dd430
    void DrawSprites(Eva::EmDrawContext* context, unsigned int order);  // 0x1401dd470
    Eva::EmVector GetPosition(int fighter) const;                      // 0x1401dd7e0
    void Reset();                                                      // 0x1401dd800
    void SetVisible(int fighter, int is_visible);                      // 0x1401dd8a0
    void SetFighters(int own, int partner, int fallen, int team);      // 0x1401dd8c0
    void SetFighter(int fighter, int is_name_hidden, int is_fallen, int is_always_shown, const wchar_t* name, int team,
                    int icon, float life, float life_max, float revival, float revival_max,
                    const Eva::EmVector* position, void* unused, const Eva::EmMatrix* view,
                    const Eva::EmMatrix* projection);                                 // 0x1401dd8e0
    void Bind(int sprite, void* provider, void* auxiliary, int node);  // 0x1401ddbd0
    void Update();                                                    // 0x1401ddc90

private:
    enum { SPRITE_NUM = 2 * FIGHTER_NUM };
    enum { REVIVAL_NODE = 70, ICON_TEAM_FRAMES = 7, ICON_NONE = 6 };

    struct Entry {
        Entry() : fighter(-1), is_name_hidden(0), m_unknown08(0), is_visible(0), position(Eva::EmMathConst::vZero) {}
        void Clear() {
            fighter = -1;
            is_name_hidden = 0;
            m_unknown08 = 0;
            is_visible = 0;
            position = Eva::EmMathConst::vZero;
            name = L"";
        }
        int fighter;
        int is_name_hidden;
        int m_unknown08;
        int is_visible;
        Eva::EmVector position;          // on the screen, 0 to 1; z is the depth
        Common::Message::TextDraw text;  // +0x20
        std::wstring name;               // +0x78
    };
    static_assert(sizeof(Entry) == 0xa0, "HudSub_05 entry");

    static int IsFarther(const Entry* left, const Entry* right);  // 0x1401ddcf0
    void Release();                                               // 0x1401dd760
    void UpdateGauge(int fighter, int team, float value, float whole, int is_revival);  // 0x1401ddd00
    void UpdateName(int fighter, const wchar_t* name);                                  // 0x1401dddc0

    Sprite::Sprite* m_sprites[SPRITE_NUM];  // the icons, then the gauges
    int m_nodes[SPRITE_NUM];                // +0x80
    int m_mode;                             // +0xc0
    int m_own;                              // +0xc4
    int m_partner;                          // +0xc8
    int m_fallen;                           // +0xcc
    int m_team;                             // +0xd0
    Entry m_entries[FIGHTER_NUM];           // +0xe0
    std::vector<Entry*> m_order;            // +0x5e0
};
static_assert(sizeof(HudSub_05) == 0x600, "HudSub_05");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
