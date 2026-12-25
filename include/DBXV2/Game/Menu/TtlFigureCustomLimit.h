#pragma once
#include <cstdint>

#include "Game/Menu/OggyBaseSe.h"

namespace XG {
namespace Game {
namespace Menu {
class FesReceptionState;
class TtlMenuDetailCompWindow;
struct TtlMenuTexts;

// Screen on which the player raises the limit of a figure (GENKAI.iggy, vtable
// 0x141121e80). The functions that use the save data are declared and not
// read: 0x1408add10, 0x1408ae0d0, 0x1408ae1b0, 0x1408ae700. GUESS: all names
// but the class and the function of the movie.
class TtlFigureCustomLimit : public OggyBaseSe {
public:
    TtlFigureCustomLimit(int unknown, FesReceptionState* pictures);  // 0x1408ada30
    ~TtlFigureCustomLimit() override;                 // expanded in ??_G 0x1408adc30
    void vf09(float elapsed) override;                // 0x1408adfe0
    void vf11(Eva::EmDrawContext* ctx) override;      // 0x1408adee0
    void vf17(const OggyEventPrefix* event) override; // 0x1408add10, not read

    int Func8ADF20();  // 0x1408adf20, picture of the selected figure, -1 for none
    int Func8ADF80();  // 0x1408adf80, rank of the selected figure, -1 for none

private:
    enum State {
        kStateStart,
        kStateOpen,
        kStateDecide,
        kStateWait,
        kStateClose,
        kStateEnd,
        kStateCount
    };
    enum { FIGURE_NUM = 2 };
    typedef int (TtlFigureCustomLimit::*StateProc)(float elapsed);

    int ProcStart(float elapsed);   // 0x1408ae1b0, not read
    int ProcOpen(float elapsed);    // 0x1408ae050
    int ProcDecide(float elapsed);  // 0x1408ae0d0, not read
    int ProcWait(float elapsed);    // folded: 0x14001f590, returns 0
    int ProcClose(float elapsed);   // 0x1408ae0a0
    int ProcEnd(float elapsed);     // folded: 0x14001fa10, returns 1

    void SetFigureImage();          // 0x1408aecc0

    std::uintptr_t m_members1f0[1];     // +0x1f0 "SetFigureImage"
    int m_state;                        // +0x1f8
    FesReceptionState* m_pictures;      // +0x200, not owned
    TtlMenuDetailCompWindow* m_window;  // +0x208, owned
    int m_selected;                     // +0x210 0 or 1
    int m_unk214;
    int m_figures[FIGURE_NUM];          // +0x218 the low half is the id
    TtlMenuTexts* m_texts;              // +0x220, owned
    StateProc m_procs[kStateCount];     // +0x228
};
static_assert(sizeof(TtlFigureCustomLimit) == 0x290, "end of the known members, 16-aligned");

}  // namespace Menu
}  // namespace Game
}  // namespace XG
