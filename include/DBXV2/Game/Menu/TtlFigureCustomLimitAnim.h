#pragma once
#include <cstdint>
#include <string>

#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {
class ButtonGuide;
class FesReceptionState;
class TtlFigureCustomLimit;
class Tutorial;

// Movie that plays when the limit of a figure is raised (GENKAI.iggy). RTTI
// names OggyBaseSe as the only parent. The constructor 0x1408aeee0 is not read
// (save data); it fills the state table in the order below. GUESS: all names
// but the class and the functions of the movie.
class TtlFigureCustomLimitAnim : public OggyBaseSe {
public:
    ~TtlFigureCustomLimitAnim() override;         // inlined in ??_G 0x1408af2a0
    void vf09(float elapsed) override;            // 0x1408af410
    void vf11(Eva::EmDrawContext* ctx) override;  // 0x1408af3b0

private:
    enum State {
        STATE_LOAD,
        STATE_SELECT,
        STATE_SHOW,
        STATE_WAIT_PICTURES,
        STATE_PLAY,
        STATE_SHOW_MIX,
        STATE_CLOSE,
        STATE_TUTORIAL,
        STATE_NUM
    };
    // Functions of the movie, dat_1414c4098.
    enum Function { SET_FIGURE_BEFORE_IMAGE, SET_FIGURE_IMAGES, SET_FIGURE_MIX_IMAGES, FUNCTION_NUM };

    // They return whether the movie is not updated in this frame.
    typedef int (TtlFigureCustomLimitAnim::*StateProc)(float elapsed);
    int StateLoad(float elapsed);          // [0] 0x1408af650
    int StateSelect(float elapsed);        // [1] 0x1408af480
    int StateShow(float elapsed);          // [2] 0x1408afc20
    int StateWaitPictures(float elapsed);  // [3] 0x1408af600
    int StatePlay(float elapsed);          // [4] 0x1408af5c0
    int StateShowMix(float elapsed);       // [5] 0x1408af790
    int StateClose(float elapsed);         // [6] 0x1408af580
    int StateTutorial(float elapsed);      // [7] 0x1408afc50

    void SetFigureBeforeImage();  // 0x1408af7e0
    void SetFigureImages();       // 0x1408af8a0
    void SetFigureMixImages();    // 0x1408afa60

    std::uintptr_t m_functions1f0[FUNCTION_NUM];
    int m_state208;
    ButtonGuide* m_guide210;
    FesReceptionState* m_pictures218;
    TtlFigureCustomLimit* m_limit220;  // where the player selects the figure
    int m_unk228;
    std::wstring m_picture230;         // name of the picture before the change
    Tutorial* m_tutorial250;
    int m_unk258;
    int m_can_close25c;
    int m_is_mix260;
    StateProc m_states268[STATE_NUM];
};
}}}  // namespace XG::Game::Menu
