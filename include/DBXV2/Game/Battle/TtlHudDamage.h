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

// The damage numbers of the figures in a figure battle, up to six at a time
// (vtable 0x14111cea0). GUESS: all names but that of the class.
class TtlHudDamage {
public:
    enum { MAX_RECORDS = 6, DIGIT_COUNT = 5 };

    TtlHudDamage();           // 0x1408762b0
    virtual ~TtlHudDamage();  // 0x1408763b0

    // In the view of the board a number stands at the place of its figure.
    enum View { VIEW_TEAMS, VIEW_BOARD };
    void SetView(int view);  // folded: 0x140684770
    void Clear();            // folded: 0x140706c30

    // The values and percentages are kept but not drawn in this class.
    void Show(int mob, int damage, int value_from, int value_to, int percent_from, int percent_to);  // 0x140876430
    void Draw(Eva::EmDrawContext* context);       // 0x1408767d0
    void Release();                               // 0x140876900
    int IsBusy();                                 // 0x140876970
    void Reset();                                 // 0x1408769a0
    void Setup(void* provider, void* auxiliary);  // 0x1408769b0
    void Update(float seconds);                   // 0x140876a80

private:
    enum Part { PART_PLACE = 5, PART_BACK = 6, PART_COUNT = 7, SPRITE_COUNT = MAX_RECORDS * PART_COUNT };
    enum State { STATE_OVER, STATE_SHOWN, STATE_CLOSE };

    struct Record {
        int index00;
        int mob04;
        int team08;
        int state0c;
        float time10;
        int damage14;
        int digit_count18;
        unsigned char digits1c[DIGIT_COUNT];  // the lowest one first
        float value_max24;
        float value_from28;
        float value_to2c;
        float value30;
        float percent_from34;
        float percent_to38;
        float percent3c;
        Eva::EmVector position40;

        Record()
            : index00(0), mob04(0), team08(0), state0c(STATE_OVER), time10(0.0f), damage14(0), digit_count18(0), digits1c(),
              value_max24(0.0f), value_from28(0.0f), value_to2c(0.0f), value30(0.0f), percent_from34(0.0f),
              percent_to38(0.0f), percent3c(0.0f), position40(Eva::EmMathConst::vZero) {}
    };

    int FindRecord(int mob) const;
    int GetNode(int mob, int part) const;  // 0x140876e00
    void SetDigits(Record* record);        // 0x140876ef0
    void DrawPart(const Record* record, int part, float frame, float alpha, Eva::EmDrawContext* context,
                  float digit);  // 0x140877080

    int m_setup08;
    int m_view0c;
    std::vector<Record> m_records10;
    Sprite::Sprite* m_sprites28[SPRITE_COUNT];
};
static_assert(sizeof(TtlHudDamage) == 0x178, "element size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
