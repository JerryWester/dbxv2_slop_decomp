#pragma once
#include <cstdint>

#include "Game/Menu/OggyBaseSe.h"

namespace XG {
namespace Game {
namespace Menu {
class TtlMenuDetailWindow;
class Tutorial;

// Screen on which the player gives skills to a figure (SKILL.iggy, vtable
// 0x1411225b0). The other functions use or reach the save data and are not
// read: 0x1408b0de0 (constructor), 0x1408b10e0 (??_G), 0x1408b1240,
// 0x1408b15b0, 0x1408b1990, 0x1408b1ac0 and 0x1408b1bf0. GUESS: all names but
// the class.
class TtlFigureCustomSkill : public OggyBaseSe {
public:
    ~TtlFigureCustomSkill() override;                  // in ??_G 0x1408b10e0, not read
    void vf09(float elapsed) override;                 // 0x1408b1460
    void vf11(Eva::EmDrawContext* ctx) override;       // 0x1408b13e0
    void vf17(const OggyEventPrefix* event) override;  // 0x1408b1240, not read

private:
    enum State {
        kStateStart,
        kStateMain,
        kStateList,
        kStateClose,
        kStateEnd,
        kStateTutorial,
        kStateCount
    };
    // Functions of the movie, dat_1414c40d8.
    enum Member { SET_FIGURE_IMAGE, IS_KEYBOARD_CONTROLLER_ACTIVE, MEMBER_NUM };
    typedef int (TtlFigureCustomSkill::*StateProc)(float elapsed);

    int ProcClose(float elapsed);     // [3] 0x1408b1580
    int ProcTutorial(float elapsed);  // [5] 0x1408b1cc0

    std::uintptr_t m_members1f0[MEMBER_NUM];  // +0x1f0
    int m_state;                              // +0x200
    unsigned char m_unk204[0xc];
    TtlMenuDetailWindow* m_detail;            // +0x210, owned
    OggyBaseSe* m_list;                       // +0x218 GUESS: a TtlItemList with the skills
    unsigned char m_unk220[0x10];
    Tutorial* m_tutorial;                     // +0x230, owned
    unsigned char m_unk238[8];
    StateProc m_procs[kStateCount];           // +0x240
};
static_assert(sizeof(TtlFigureCustomSkill) == 0x2a0, "end of the known members");

}  // namespace Menu
}  // namespace Game
}  // namespace XG
