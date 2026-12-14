#pragma once
#include "Game/Quest/ChangeEvent.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Event {

// RTTI ChangeFade (vtable dat_14110b780; base ChangeEvent, subclass
// ChangeFadeBlow; AreaChange holds one). Fades the screen out and in around
// a quest scene change and can rename or re-skill the affected player.
// Several slots are ICF-shared with ChangeRecovery. GUESS: slot names.
class ChangeFade : public ChangeEvent {
public:
    ChangeFade();            // 0x1407c8ca0
    ~ChangeFade() override;  // 0x1407c8d00

    int vf01(ChangeChara* chara) override;  // 0x1407c8dc0: is this the event's player
    int vf02(ChangeChara* chara, int target) override;  // 0x1407c8e20: is the character in the current area
    int vf03(ChangeChara* chara) override { return m_player08; }  // ICF 0x1400431a0
    void vf04(ChangeChara* chara) override;  // 0x1407c8fc0: fade in
    int vf05(ChangeChara* chara) override;  // 0x1407c8f00
    int vf07() override { return 1; }  // ICF 0x14001fa10
    int vf08() override { return 2; }  // ICF 0x140088800
    void vf09() override;              // 0x1407c8d60
    void vf10(ChangeChara* chara) override;   // 0x1407c8f20: start (fade out)
    int vf11(ChangeChara* chara) override;  // 0x1407c8e70
    void vf12() override;              // 0x1407c9100: reset the target
    virtual void Setup(int player, int value, const char* name, int type, float fade_out,
                       float fade_in, int skill, int motion);  // [14] 0x1407c9010
    virtual void ApplyName();                // [15] 0x1407c9110
    virtual void ApplySkills(ChangeChara* chara);  // [16] 0x1407c8d80

protected:
    int m_player08;        // +0x08: player slot, -1 for none
    int m_value0c;         // +0x0c
    int m_type10;          // +0x10: fade kind 0..3 (1 and 3 fade from black)
    const char* m_name18;  // +0x18
    float m_fadeOut20;     // +0x20, in frames
    float m_fadeIn24;      // +0x24, in frames
    int m_skill28;         // +0x28, -1 for none
    int m_motion2c;        // +0x2c, -1 for none
};

}  // namespace Event
}  // namespace Quest
}  // namespace Game
}  // namespace XG
