#pragma once
#include "Eva/EmMath.h"
#include "Game/Battle/HudText.h"
#include "Game/Sprite/Sprite.h"

namespace XG {
namespace Eva {
class EmDrawContext;
}
namespace Game {
namespace Battle {

// The display of the Spirit Bomb minigame of a figure battle ("genki" attack,
// vtable 0x14111d488): how large the ball of each team is, in percent.
// GUESS: all names but that of the class.
class TtlBtlHudGenkiAtk {
public:
    enum { TEAM_COUNT = 2 };
    enum State {
        STATE_OFF,
        STATE_TITLE,
        STATE_GROW,
        STATE_FULL,       // only for a team with 100 percent
        STATE_CLOSE,
        STATE_THROW,      // of a team with 100 percent
        STATE_THROW_END,
        STATE_RESULT,
    };

    TtlBtlHudGenkiAtk();           // 0x14087db00
    virtual ~TtlBtlHudGenkiAtk();  // 0x14087e120

    void DrawTexts(Eva::EmDrawContext* context);  // 0x14087e240
    void Draw();                                  // 0x14087e2a0
    char GetPercent(int team);                    // 0x14087e490
    int IsReady();                                // 0x14087e510, the animation of the state is over
    void Reset();                                 // 0x14087e7c0
    void SetSize(int team, float size);           // 0x14087f110, 0 to 1 or negative for none
    void Setup(void* provider, void* auxiliary);  // 0x14087f280
    void SetState(int state, int force);          // 0x14087f410, unless forced only when IsReady
    void Update(float seconds);                   // 0x14087f560
    void SetIsFirstSide(int is_first_side);       // folded: 0x140365150

private:
    enum { TEXT_COUNT = 2, FULL_PERCENT = 100 };
    enum PartIndex {
        PART_TITLE = 0,
        PART_BALL_OPEN_0 = 1,
        PART_BALL_0,
        PART_BALL_FULL_0,
        PART_BALL_CLOSE_0,
        PART_BALL_OPEN_1,
        PART_BALL_1,
        PART_BALL_FULL_1,
        PART_BALL_CLOSE_1,
        PART_ONES_0,
        PART_TENS_0,
        PART_HUNDREDS_0,
        PART_ONES_1 = 13,
        PART_TENS_1,
        PART_HUNDREDS_1,
        PART_PLACE_FULL_0 = 17,
        PART_PLACE_0,
        PART_PLACE_FULL_1,
        PART_PLACE_1,
        PART_NAME_0,
        PART_NAME_1,
        PART_FLASH_0 = 25,
        PART_FLASH_1,
        PART_THROW_0,
        PART_THROW_1,
        PART_WINDOW,
        PART_LINE,
        PART_COUNT = 32,
    };

    // A sprite that plays from one frame to another.
    struct Part {
        Part() : m_sprite00(nullptr), m_node08(0), m_start0c(0.0f), m_end10(0.0f), m_team14(-1), m_value18(-1.0f) {}

        Sprite::Sprite* m_sprite00;
        int m_node08;
        float m_start0c;
        float m_end10;    // negative for no end
        int m_team14;     // it moves with the ball of this team, -1 for none
        float m_value18;  // the digit or the variant that it shows
    };
    static const int s_teams[TEAM_COUNT];           // 0x14111d380
    static const int s_team_parts[TEAM_COUNT][6];   // 0x14111d388

    void ClearTexts();                                   // 0x14087e1e0
    void Release();                                      // 0x14087e3f0
    int IsActive(int team);                              // 0x14087e4d0
    void ShowTeamParts(int team, float start, float end);       // 0x14087e5c0
    void ShowPart(unsigned int index, float start, float end);  // 0x14087e740
    void ChangeState(unsigned int state);                // 0x14087e850
    void HidePart(unsigned int index);                   // 0x14087f510
    void UpdatePositions();                              // 0x14087f8d0

    int m_setup10;
    unsigned int m_state14;
    unsigned int m_step18;
    float m_frame1c;
    char m_percents20[TEAM_COUNT];
    int m_is_first_side24;
    Part m_parts28[PART_COUNT];
    Eva::EmVector m_positions430[TEAM_COUNT];
    HudText m_texts450[TEXT_COUNT];
};
static_assert(sizeof(TtlBtlHudGenkiAtk) == 0x530, "member size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
