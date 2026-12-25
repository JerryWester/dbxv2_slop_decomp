#include "XG/Heap.h"
#include "XG/OggyDataValues.h"
#include "Game/Menu/TtlFigureCustomLimitAnim.h"

#include "Game/Menu/FesReceptionState.h"
#include "Game/Menu/TtlMenuCommonTitle.h"
#include "Game/Menu/Tutorial.h"

namespace XG { namespace Game { namespace Menu {
int sub_1401db030(FesReceptionState* pictures);        // whether all pictures are loaded
TtlMenuCommonTitle* sub_140668cd0(void* service);
extern void* g_1415681d0;                              // dat_1415681d0
extern const char* g_ttl_figure_custom_limit_anim_functions[3];  // dat_1414c4098, "SetFigureBeforeImage", ...

// The part of the window for the selection that is used here.
class TtlFigureCustomLimit : public OggyBaseSe {
public:
    ~TtlFigureCustomLimit() override;
    int Func8ADF20();  // 0x1408adf20, the figure after the change, 0 for none
    int Func8ADF80();  // 0x1408adf80, a number for the movie
};

namespace {
enum { PICTURES_FIGURE = 13 };  // kind of the picture files
enum { NAME_FIGURE = 10 };      // kind of the names
enum { SLOT_COMMAND = 0, SLOT_NUMBER = 1 };
enum { COMMAND_PLAY = 1, COMMAND_CLOSE = 3 };
enum { GUIDE_CLOSE = 0xb, GUIDE_SELECT = 0x68 };
}  // namespace

// Not inline: without the constructor in this file cl would leave the deleting
// destructor out.
TtlFigureCustomLimitAnim::~TtlFigureCustomLimitAnim() {
    if (m_pictures218) {
        delete m_pictures218;
        m_pictures218 = nullptr;
    }
    if (m_limit220) {
        delete m_limit220;
        m_limit220 = nullptr;
    }
    if (m_tutorial250) {
        delete m_tutorial250;
        m_tutorial250 = nullptr;
    }
    OggyBase::vf04();
    std::memset(m_functions1f0, 0, sizeof(m_functions1f0));
}

void TtlFigureCustomLimitAnim::vf11(Eva::EmDrawContext* ctx) {
    OggyBase::vf11(ctx);
    if (m_limit220 && !m_limit220->IsSuspended()) m_limit220->vf11(ctx);
    if (m_tutorial250) m_tutorial250->vf11(ctx);
}

void TtlFigureCustomLimitAnim::vf09(float elapsed) {
    if ((this->*m_states268[m_state208])(elapsed) == 0) {
        if (m_limit220) m_limit220->vf09(elapsed);
        OggyBase::vf09(elapsed);
    }
}

int TtlFigureCustomLimitAnim::StateSelect(float elapsed) {
    if (m_limit220 && m_limit220->IsSuspended()) {
        if (m_limit220->GetMenuFlag2()) {
            int figure = m_limit220->Func8ADF20();
            int number = m_limit220->Func8ADF80();
            if (figure > 0) {
                m_pictures218->RequestTextures(PICTURES_FIGURE, figure);
                SetIntegerSlotValue(SLOT_COMMAND, COMMAND_PLAY);
                SetIntegerSlotValue(SLOT_NUMBER, number);
                m_guide210->SetGuide(0, 0, 0);
                if (TtlMenuCommonTitle* title = sub_140668cd0(g_1415681d0)) title->SetTitleEnd();
                m_state208 = STATE_WAIT_PICTURES;
            }
        } else {
            SetIntegerSlotValue(SLOT_COMMAND, COMMAND_CLOSE);
            m_state208 = STATE_CLOSE;
            return 0;
        }
    }
    return 0;
}

int TtlFigureCustomLimitAnim::StateClose(float elapsed) {
    if (m_limit220 && m_limit220->IsSuspended() && IsSuspended()) m_state208 = STATE_TUTORIAL;
    return 0;
}

int TtlFigureCustomLimitAnim::StatePlay(float elapsed) {
    if (GetMenuFlag2()) {
        m_guide210->SetGuide(GUIDE_CLOSE, 0, 0);
        m_state208 = STATE_CLOSE;
    }
    return 0;
}

int TtlFigureCustomLimitAnim::StateWaitPictures(float elapsed) {
    if (!sub_1401db030(m_pictures218)) return 1;
    m_pictures218->ReplaceFigure(PICTURES_FIGURE);
    SetFigureImages();
    m_state208 = STATE_PLAY;
    return 0;
}

int TtlFigureCustomLimitAnim::StateLoad(float elapsed) {
    if (!OggyBase::vf07() || !sub_1401db030(m_pictures218)) return 1;
    OggyBase::vf08(0, -1, PICTURES_FIGURE);
    const char** name = g_ttl_figure_custom_limit_anim_functions;
    std::uintptr_t* function = m_functions1f0;
    for (int i = 0; i < FUNCTION_NUM; ++i) {
        *function++ = m_ui40->interface->lookup(m_ui40, *name++);
    }
    m_pictures218->Register(PICTURES_FIGURE, nullptr);
    m_pictures218->GetTextureName(&m_picture230, NAME_FIGURE, -1, nullptr, 0, nullptr);
    int is_mix = m_is_mix260;
    SetFigureBeforeImage();
    if (is_mix) {
        SetFigureMixImages();
        m_state208 = STATE_SHOW_MIX;
    } else {
        m_state208 = m_guide210 ? STATE_SELECT : STATE_SHOW;
    }
    if (m_guide210) m_guide210->SetGuide(GUIDE_SELECT, 0, 0);
    return 0;
}

int TtlFigureCustomLimitAnim::StateShowMix(float elapsed) {
    if (m_can_close25c) {
        SetIntegerSlotValue(SLOT_COMMAND, COMMAND_CLOSE);
        m_state208 = STATE_CLOSE;
        return 0;
    }
    if (GetMenuFlag2()) m_state208 = STATE_CLOSE;
    return 0;
}

void TtlFigureCustomLimitAnim::SetFigureBeforeImage() {
    if (!m_ui40) return;
    OggyDataValues values(1);
    if (!m_picture230.empty()) {
        values.SetWideString(0, m_picture230.c_str());
    } else {
        values.SetWideString(0, nullptr);
    }
    m_ui40->interface->set_member(m_ui40, m_functions1f0[SET_FIGURE_BEFORE_IMAGE], nullptr, values.GetCount(),
                                  values.GetData());
}

void TtlFigureCustomLimitAnim::SetFigureImages() {
    if (!m_ui40) return;
    OggyDataValues values(2);
    if (!m_picture230.empty()) {
        values.SetWideString(0, m_picture230.c_str());
    } else {
        values.SetWideString(0, nullptr);
    }
    std::wstring after;
    m_pictures218->GetTextureName(&after, NAME_FIGURE, 0, nullptr, 0, nullptr);
    if (!after.empty()) {
        values.SetWideString(1, after.c_str());
    } else {
        values.SetWideString(1, nullptr);
    }
    m_ui40->interface->set_member(m_ui40, m_functions1f0[SET_FIGURE_IMAGES], nullptr, values.GetCount(),
                                  values.GetData());
}

void TtlFigureCustomLimitAnim::SetFigureMixImages() {
    if (!m_ui40) return;
    OggyDataValues values(2);
    if (!m_picture230.empty()) {
        values.SetWideString(0, m_picture230.c_str());
    } else {
        values.SetWideString(0, nullptr);
    }
    std::wstring after;
    m_pictures218->GetTextureName(&after, NAME_FIGURE, 0, nullptr, 0, nullptr);
    if (!after.empty()) {
        values.SetWideString(1, after.c_str());
    } else {
        values.SetWideString(1, nullptr);
    }
    m_ui40->interface->set_member(m_ui40, m_functions1f0[SET_FIGURE_MIX_IMAGES], nullptr, values.GetCount(),
                                  values.GetData());
}

int TtlFigureCustomLimitAnim::StateShow(float elapsed) {
    if (m_can_close25c) {
        SetIntegerSlotValue(SLOT_COMMAND, COMMAND_CLOSE);
        m_state208 = STATE_CLOSE;
    }
    return 0;
}

int TtlFigureCustomLimitAnim::StateTutorial(float elapsed) {
    if (!m_tutorial250) return 1;
    if (m_tutorial250->IsSuspended()) {
        if (m_tutorial250) {
            delete m_tutorial250;
            m_tutorial250 = nullptr;
        }
        m_state208 = STATE_LOAD;
        return 1;
    }
    m_tutorial250->vf18(elapsed, 0);
    return 1;
}
}}}  // namespace XG::Game::Menu
