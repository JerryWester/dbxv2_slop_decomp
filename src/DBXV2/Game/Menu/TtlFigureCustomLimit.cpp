#include "XG/Heap.h"
#include "Game/Menu/TtlFigureCustomLimit.h"

#include <cstring>

#include "Game/Event/TtlBattleCommon.h"
#include "Game/Menu/FesReceptionState.h"
#include "Game/Menu/TtlMenuDetailCompWindow.h"
#include "XG/OggyDataValues.h"

void sub_140855af0();  // not read

namespace XG {
namespace Game {
namespace Menu {

// The record of a figure. GUESS: names; only the used members are known.
struct TtlFigureEntry {
    short m_id;
    short m_picture;
    unsigned char m_unk04;
    unsigned char m_rank;  // GUESS
};
const TtlFigureEntry* sub_1408a6c30(const void* table, unsigned short id);

namespace {

enum { PICTURE_NAME_FIGURE = 8 };

const char* s_files[2] = {"data/ui/iggy/ttl/GENKAI.iggy", "data/ui/iggy/ttl/GENKAI.iggytex"};

}  // namespace

TtlFigureCustomLimit::TtlFigureCustomLimit(int unknown, FesReceptionState* pictures)
    : OggyBaseSe(2, 0x2c),
      m_state(kStateStart),
      m_pictures(pictures),
      m_window(nullptr),
      m_selected(0),
      m_unk214(unknown),
      m_texts(nullptr) {
    for (int i = 0; i < 2; ++i) {
        SetSourceCharacterFile(i, s_files[i], 1, 1);
    }
    SetFileIndices(0, 1);
    OggyBase::vf05();
    m_window = new (nullptr, -1, nullptr) TtlMenuDetailCompWindow();
    std::memset(m_members1f0, 0, sizeof(m_members1f0));
    m_procs[kStateStart] = &TtlFigureCustomLimit::ProcStart;
    m_procs[kStateOpen] = &TtlFigureCustomLimit::ProcOpen;
    m_procs[kStateDecide] = &TtlFigureCustomLimit::ProcDecide;
    m_procs[kStateWait] = &TtlFigureCustomLimit::ProcWait;
    m_procs[kStateClose] = &TtlFigureCustomLimit::ProcClose;
    m_procs[kStateEnd] = &TtlFigureCustomLimit::ProcEnd;
    m_texts = new (nullptr, -1, nullptr) TtlMenuTexts(0x20, 4, 1.0f, 0);
    m_state = kStateStart;
}

inline TtlFigureCustomLimit::~TtlFigureCustomLimit() {
    sub_140855af0();
    if (m_window != nullptr) {
        delete m_window;
        m_window = nullptr;
    }
    if (m_texts != nullptr) {
        delete m_texts;
        m_texts = nullptr;
    }
    ReleaseUiMovie();
    std::memset(m_members1f0, 0, sizeof(m_members1f0));
    std::memset(m_figures, -1, sizeof(m_figures));
}

void TtlFigureCustomLimit::vf11(Eva::EmDrawContext* ctx) {
    OggyBase::vf11(ctx);
    if (m_window != nullptr) {
        m_window->vf11(ctx);
    }
}

int TtlFigureCustomLimit::Func8ADF20() {
    if (m_selected >= 0 && m_selected < FIGURE_NUM) {
        const void* figures = Event::g_141581440->Func918AB0()->GetTable1();
        if (figures != nullptr) {
            const TtlFigureEntry* figure =
                sub_1408a6c30(figures, static_cast<unsigned short>(m_figures[m_selected]));
            if (figure != nullptr) {
                return figure->m_picture;
            }
        }
    }
    return -1;
}

int TtlFigureCustomLimit::Func8ADF80() {
    if (m_selected >= 0 && m_selected < FIGURE_NUM) {
        const void* figures = Event::g_141581440->Func918AB0()->GetTable1();
        if (figures != nullptr) {
            const TtlFigureEntry* figure =
                sub_1408a6c30(figures, static_cast<unsigned short>(m_figures[m_selected]));
            if (figure != nullptr) {
                return figure->m_rank;
            }
        }
    }
    return -1;
}

void TtlFigureCustomLimit::vf09(float elapsed) {
    if ((this->*m_procs[m_state])(elapsed) == 0) {
        if (m_window != nullptr) {
            m_window->vf09(elapsed);
        }
        OggyBase::vf09(elapsed);
    }
}

int TtlFigureCustomLimit::ProcOpen(float) {
    if (vf07() && GetMenuFlag1()) {
        if (m_window != nullptr) {
            m_window->sub_1408aa7a0();
        }
        m_state = kStateClose;
    }
    return 0;
}

int TtlFigureCustomLimit::ProcClose(float) {
    if (IsSuspended()) {
        m_state = kStateEnd;
    }
    return 0;
}

void TtlFigureCustomLimit::SetFigureImage() {
    if (m_ui40 == nullptr) {
        return;
    }
    OggyDataValues values(2);
    std::wstring name;
    const void* figures = Event::g_141581440->Func918AB0()->GetTable1();
    if (figures != nullptr) {
        const TtlFigureEntry* figure = sub_1408a6c30(figures, static_cast<unsigned short>(m_figures[0]));
        values.SetWideString(0, nullptr);
        if (figure != nullptr) {
            m_pictures->GetTextureName(&name, PICTURE_NAME_FIGURE, figure->m_picture, nullptr, 0, nullptr);
            if (!name.empty()) {
                values.SetWideString(0, name.c_str());
            }
        }
        figure = sub_1408a6c30(figures, static_cast<unsigned short>(m_figures[1]));
        values.SetWideString(1, nullptr);
        if (figure != nullptr) {
            m_pictures->GetTextureName(&name, PICTURE_NAME_FIGURE, figure->m_picture, nullptr, 0, nullptr);
            if (!name.empty()) {
                values.SetWideString(1, name.c_str());
            }
        }
    }
    m_ui40->interface->set_member(m_ui40, m_members1f0[0], nullptr, values.GetCount(), values.GetData());
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
