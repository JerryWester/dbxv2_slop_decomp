#pragma once
#include <cstdint>
#include <vector>

#include "Game/Menu/OggyBaseSe.h"

namespace XG {
namespace Game {
namespace Menu {
class ButtonGuide;
class CmnDialog;
class FesReceptionState;
class TtlFigureCustomStatus;

// Screen on which the player mixes figures (vtable 0x141122368). The functions
// that use the save data are declared and not read: 0x1408b0010 (reached by
// slot 17), 0x1408b02f0, 0x1408b0750, 0x1408b0990. GUESS: all names but the
// class.
class TtlFigureCustomMix : public OggyBaseSe {
public:
    TtlFigureCustomMix(int figure, const std::vector<int>& materials, FesReceptionState* pictures,
                       ButtonGuide* guide);            // 0x1408afcd0
    ~TtlFigureCustomMix() override;                    // expanded in ??_G 0x1408afee0
    void vf09(float elapsed) override;                 // 0x1408b0280
    void vf11(Eva::EmDrawContext* ctx) override;       // 0x1408affb0
    void vf17(const OggyEventPrefix* event) override;  // 0x1408aff90, not read

private:
    enum State {
        kStateStart,
        kStateMain,
        kStateMix,
        kStateDialog,
        kStateClose,
        kStateWait,
        kStateCount
    };
    typedef int (TtlFigureCustomMix::*StateProc)(float elapsed);

    int ProcStart(float elapsed);   // 0x1408b02f0, not read
    int ProcMain(float elapsed);    // 0x1408b0920
    int ProcMix(float elapsed);     // 0x1408b0990, not read
    int ProcDialog(float elapsed);  // 0x1408b0d40
    int ProcClose(float elapsed);   // 0x1408ad190, folded with TtlFigureCustomLevel
    int ProcWait(float elapsed);    // folded: 0x14001f590, returns 0

    std::uintptr_t m_members1f0[1];   // +0x1f0 function of the movie
    int m_state;                      // +0x1f8
    FesReceptionState* m_unk200;      // +0x200 GUESS: type, not owned
    ButtonGuide* m_unk208;            // +0x208 GUESS: type, not owned
    CmnDialog* m_dialog;              // +0x210, owned
    TtlFigureCustomStatus* m_status;  // +0x218, owned
    int m_figure;                     // +0x220 GUESS
    std::vector<int> m_materials;     // +0x228 GUESS: name; the elements have 4 bytes
    unsigned char m_unk240[4];        // GUESS: type, cleared with memset
    bool m_unk244;
    StateProc m_procs[kStateCount];   // +0x248
};
static_assert(sizeof(TtlFigureCustomMix) == 0x2b0, "end of the known members, 16-aligned");

}  // namespace Menu
}  // namespace Game
}  // namespace XG
