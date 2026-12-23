#pragma once
#include <vector>
#include "Eva/EmMath.h"
#include "Game/Battle/TtlBtlHudMiniGamePanel.h"
#include "Game/Sprite/Sprite.h"

namespace XG {
namespace Eva {
class EmDrawContext;
}
namespace Game {
namespace Battle {

// What the energy gauge of one player shows.
struct TtlGaugeParam {
    enum { kValueCount = 5 };

    TtlGaugeParam() : m_values(), m_frame(0), m_frame_count(0), m_remote(0) {}

    short m_values[kValueCount];
    int m_frame;        // +0x0c
    int m_frame_count;  // +0x10
    int m_remote;       // +0x14 the values come from the other player
};

// The display of the energy mini game of a figure battle: the scores of both
// teams, their gauges and the winner (vtable 0x14111e220). GUESS: all names but
// that of the class.
class TtlBtlHudMiniGame {
public:
    enum { TEAM_COUNT = TtlBtlHudMiniGamePanel::TEAM_COUNT };

    TtlBtlHudMiniGame();           // 0x1408892c0
    virtual ~TtlBtlHudMiniGame();  // 0x1408895c0

    void SetScore(int team, int score);                   // 0x140889850
    void Draw(Eva::EmDrawContext* context);               // 0x140889890
    int IsFull(int team);                                 // 0x140889c80
    int IsBusy();                                         // 0x140889cb0
    int IsStopping(int team);                             // 0x140889cc0
    int IsReady();                                        // 0x140889cd0
    int IsWinnerShown();                                  // 0x140889ce0
    int IsStopped(int team);                              // 0x140889cf0
    int IsFinished();                                     // 0x140889d10
    void Start(int score0, int score1);                   // 0x140889db0
    void Close();                                         // 0x140889de0
    void Reset();                                         // 0x140889f60
    void SetGauge(int team, const TtlGaugeParam* param);  // 0x14088a340
    void SetHidden(int hidden);                           // 0x14088a660
    void Setup(void* provider, void* auxiliary);          // 0x14088a6b0
    void ShowWinner(int team);                            // 0x14088aa50
    void Update(float seconds);                           // 0x14088aac0

private:
    enum Part {
        PART_0,
        PART_1,
        PART_START,
        PART_3,
        PART_SIDE,
        PART_FINISH,
        PART_WAIT,
        PART_STOP_0,
        PART_STOP_1,
        PART_STOP_2,
        PART_STOP_3,
        PART_WINNER_0,
        PART_WINNER_1,
        PART_WINNER,
        PART_SCORE_0,  // a back and six digits
        PART_SCORE_1 = 21,
        PART_COUNT = 28,
        SCORE_PARTS = 7,
        DIGIT_COUNT = 6
    };

    enum State {
        STATE_OFF,
        STATE_OPENING,
        STATE_START,
        STATE_CHARGE,
        STATE_FINISH,
        STATE_WINNER,
        STATE_WINNER_SHOWN,
        STATE_CLOSE
    };

    struct Score {
        int value00;
        char digit_count04;
        std::vector<unsigned char> digits08;  // the lowest one first
        float position20[4];

        Score() : value00(0), digit_count04(0), digits08(), position20() {}  // 0x1408892a0
    };

    void Release();
    void ChangeDigits(int team);
    void UpdateDigits(int team);  // 0x14088ad20
    void Finish();                // 0x14088af20
    void Open();                  // 0x14088b190
    void UpdateState(float seconds);  // 0x14088b4a0

    int m_setup10;
    float m_frame14;
    int m_state18;
    Sprite::Sprite* m_sprites20[PART_COUNT];
    int m_nodes100[PART_COUNT];
    Score m_scores170[TEAM_COUNT];
    float m_winner_icons1d0[TEAM_COUNT];
    TtlBtlHudMiniGamePanel m_panels1e0[TEAM_COUNT][TtlBtlHudMiniGamePanel::PLACE_COUNT];
    int m_stoppedba0[TEAM_COUNT];
    int m_readyba8;
    int m_unkbac;
    int m_score_setbb0[TEAM_COUNT];
    int m_play_cuebb8;
    int m_hiddenbbc;
};
static_assert(sizeof(TtlBtlHudMiniGame) == 0xbc0, "element size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
