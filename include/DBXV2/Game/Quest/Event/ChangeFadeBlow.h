#pragma once
#include "Game/Quest/Event/ChangeFade.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Event {

// GUESS: name and contents. A 0x80-byte entry the constructor zeroes.
struct ChangeBlowEntry {
    unsigned char m_data[0x80];
};

// RTTI ChangeFadeBlow (vtable dat_14110b650; base ChangeFade, built by
// AreaChange; its messages say "AreaChangeBlow"). A fade that, instead of
// renaming the player, moves it to the map object named by m_name18.
class ChangeFadeBlow : public ChangeFade {
public:
    ChangeFadeBlow();  // 0x1407c8880
    ~ChangeFadeBlow() override {}

    void ApplyName() override {}                    // [15] ICF 0x14001f580
    void ApplySkills(ChangeChara* chara) override;  // [16] 0x1407c8b80: move to the object

protected:
    int m_value30;                      // +0x30, -1 for none
    ChangeBlowEntry m_entries34[10];    // +0x34
};

}  // namespace Event
}  // namespace Quest
}  // namespace Game
}  // namespace XG
