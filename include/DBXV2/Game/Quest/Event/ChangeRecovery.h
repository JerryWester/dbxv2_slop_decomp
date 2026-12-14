#pragma once
#include "Game/Quest/ChangeEvent.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Event {

// RTTI ChangeRecovery (vtable dat_14110b948; base ChangeEvent, built by
// AreaChange). The same layout and slots as ChangeFade, whose bodies the
// linker folded with these, except that starting the event (vf10) also
// restores the player's health and ki and resets the battle camera, and the
// default fade times differ. GUESS: slot names.
class ChangeRecovery : public ChangeEvent {
public:
    ChangeRecovery();            // 0x1407c9cf0
    ~ChangeRecovery() override;  // ICF with ChangeFade's 0x1407c8d00

    int vf01(ChangeChara* chara) override;  // ICF 0x1407c8dc0
    int vf02(ChangeChara* chara, int target) override;  // ICF 0x1407c8e20
    int vf03(ChangeChara* chara) override { return m_player08; }
    void vf04(ChangeChara* chara) override;  // ICF 0x1407c8fc0
    int vf05(ChangeChara* chara) override;  // ICF 0x1407c8f00
    int vf07() override { return 1; }
    int vf08() override { return 2; }
    void vf09() override;                   // ICF 0x1407c8d60
    void vf10(ChangeChara* chara) override;  // 0x1407c9da0: start
    int vf11(ChangeChara* chara) override;  // ICF 0x1407c8e70
    void vf12() override;                   // ICF 0x1407c9100
    virtual void Setup(int player, int value, const char* name, int type, float fade_out,
                       float fade_in, int skill, int motion);  // [14] 0x1407c9e90
    virtual void ApplyName();                      // [15] ICF 0x1407c9110
    virtual void ApplySkills(ChangeChara* chara);  // [16] ICF 0x1407c8d80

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
