#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG {
namespace Game {
namespace Menu {
class CmnDialog;
class TtlFigureCustomLimitAnim;
class TtlFigureCustomStatus;
class Tutorial;

// Screen on which the player raises the level of a figure (vtable
// 0x141121cb0). The constructor 0x1408acc50, the deleting destructor
// 0x1408acf10 and the functions 0x1408acff0, 0x1408ad2c0, 0x1408ad710 and
// 0x1408ad840 are not read: they use or reach the save data. The types of the
// owned windows follow from the constructors that 0x1408acc50 calls. GUESS:
// all names but the class.
class TtlFigureCustomLevel : public OggyBaseSe {
public:
    ~TtlFigureCustomLevel() override;                  // in ??_G 0x1408acf10, not read
    void vf09(float elapsed) override;                 // 0x1408ad110
    void vf11(Eva::EmDrawContext* ctx) override;       // 0x1408ad070
    void vf17(const OggyEventPrefix* event) override;  // 0x1408acff0, not read

private:
    enum State {
        kStateStart,
        kStateMain,
        kStateDialog,
        kStateWait,
        kStateClose,
        kStateEnd,
        kStateTutorial,
        kStateCount
    };
    typedef int (TtlFigureCustomLevel::*StateProc)(float elapsed);

    int ProcMain(float elapsed);      // [1] 0x1408ad1a0
    int ProcClose(float elapsed);     // [4] 0x1408ad190
    int ProcTutorial(float elapsed);  // [6] 0x1408ad9b0

    unsigned char m_unk1f0[8];
    int m_state;                      // +0x1f8
    unsigned char m_unk200[8];
    TtlFigureCustomLimitAnim* m_anim; // +0x208, owned
    unsigned char m_unk210[8];
    CmnDialog* m_dialog;              // +0x218, owned
    Tutorial* m_tutorial;             // +0x220, owned
    TtlFigureCustomStatus* m_status;  // +0x228, owned
    unsigned char m_unk230[0x18];
    StateProc m_procs[kStateCount];   // +0x248
};
static_assert(sizeof(TtlFigureCustomLevel) == 0x2c0, "end of the known members, 16-aligned");

}  // namespace Menu
}  // namespace Game
}  // namespace XG
