#pragma once
#include "Game/Sprite/Sprite.h"

namespace XG {
namespace Eva {
class EmDrawContext;
}
namespace Game {
namespace Battle {

// The sign that shows the skill of a figure while it takes effect (vtable
// 0x14111e958). GUESS: all names but that of the class.
class TtlBtlHudSkill {
public:
    TtlBtlHudSkill();           // 0x140890d80
    virtual ~TtlBtlHudSkill();  // 0x140890f10

    void Draw(Eva::EmDrawContext* context);       // 0x140891010
    int IsFinished();                             // 0x140891160
    void Close();                                 // 0x140891170
    void Setup(void* provider, void* auxiliary);  // 0x140891250

    // Shows the sign for the time in seconds, or four if there is none.
    void Start(int type, int team, float time);  // 0x140891320
    void Update(float seconds);                  // 0x140891400

private:
    enum { PART_BACK, PART_SIGN, PART_COUNT, TYPE_COUNT = 2, TEAM_COUNT = 2 };

    enum State { STATE_OFF, STATE_OPEN, STATE_STAY, STATE_CLOSE };

    // The nodes and the frames of one sign.
    struct Record {
        int back_node00;
        int open_node04;
        int stay_node08;
        int close_node0c;
        float icon10;
        float stay_frame14;  // of the back
        float close_frame18;
        float end_frame1c;
        float open_time20;
        float stay_time24;
        float close_time28;
    };

    static const Record s_records[TEAM_COUNT][TYPE_COUNT];

    void Release();
    void ShowState(int state);
    void ChangeState(int state);      // 0x140891490
    void UpdateState(float seconds);  // 0x1408915d0

    int m_setup08;
    int m_unk0c;
    int m_state10;
    Sprite::Sprite* m_sprites18[PART_COUNT];
    int m_nodes28[PART_COUNT];
    int m_type30;
    const Record* m_record38;
    int m_time_over40;
    float m_stay_time44;
    float m_time_limit48;
    float m_input_wait4c;
    float m_time50;
    int m_input_ready54;
};
static_assert(sizeof(TtlBtlHudSkill) == 0x58, "member size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
