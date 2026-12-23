#pragma once
#include <vector>
#include "Eva/EmMath.h"
#include "Game/Sprite/Sprite.h"

namespace XG {
namespace Eva {
class EmDrawContext;
}
namespace Game {
namespace Battle {

// One gauge of the energy mini game: a bar with a number of three digits and an
// end that shows the team (vtable 0x14111e210). GUESS: all names but that of
// the class.
class TtlBtlHudMiniGamePanel {
public:
    enum { TEAM_COUNT = 2, PLACE_COUNT = 6, PLACE_FULL = 4, PLACE_FINISHED = 5 };

    TtlBtlHudMiniGamePanel();           // 0x140889430
    virtual ~TtlBtlHudMiniGamePanel();  // 0x140889670

    void Draw(Eva::EmDrawContext* context);
    void Finish();
    void Reset();
    void SetPlace(int place, int team);  // 0x14088a100
    void SetNumber(int number);          // 0x14088a230, a number below 0 hides the gauge
    void SetUnknown();
    void SetTime(int frame, int frame_count);
    void Setup(void* provider, void* auxiliary);
    void Update(float seconds);  // 0x14088ab40

    int IsShown() const { return m_shownb4; }
    int IsCharging() const { return m_chargingbc; }
    void SetHidden(int hidden) { m_hiddenb8 = hidden; }

private:
    enum Part {
        PART_FRAME,
        PART_BAR,
        PART_DIGITS,  // three
        PART_TEAM = 5,
        PART_COUNT,
        DIGIT_COUNT = 3
    };

    static const int s_nodes[TEAM_COUNT][PLACE_COUNT][PART_COUNT];

    void Release();
    void ChangePlace(int place, int team);

    int m_setup10;
    float m_frame14;
    int m_place18;
    Sprite::Sprite* m_sprites20[PART_COUNT];
    int m_nodes50[PART_COUNT];
    short m_number68;
    int m_digit_count6c;
    std::vector<unsigned char> m_digits70;  // the lowest one first
    unsigned char m_team_icon88;
    Eva::EmVector m_position90;
    int m_time_nowa0;
    int m_time_enda4;
    int m_unka8;
    int m_teamac;
    int m_unkb0;
    int m_shownb4;
    int m_hiddenb8;
    int m_chargingbc;
    int m_finishedc0;
};
static_assert(sizeof(TtlBtlHudMiniGamePanel) == 0xd0, "element size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
