#include "XG/Heap.h"
#include "Game/Menu/TtlFigureCustomMix.h"

#include <cstring>

#include "Game/Menu/CmnDialog.h"
#include "Game/Menu/Main.h"
#include "Game/Menu/TtlFigureCustomStatus.h"
#include "Game/Menu/TtlMenuCommonTitle.h"

void sub_140855af0();  // not read

namespace XG {
namespace Game {
namespace Menu {

extern Main* g_1415681d0;  // the menu service

namespace {

enum { TITLE_VALUE = 11, TITLE_ID = 31 };
enum { SLOT_COMMAND = 0x13 };
enum { COMMAND_NONE = 0, COMMAND_MIX = 2 };

const char* s_files[2] = {"data/ui/iggy/ttl/CUSTOM_MIX.iggy", "data/ui/iggy/ttl/CUSTOM_MIX.iggytex"};

}  // namespace

TtlFigureCustomMix::TtlFigureCustomMix(int figure, const std::vector<int>& materials, FesReceptionState* pictures,
                                       ButtonGuide* guide)
    : OggyBaseSe(2, 0x14),
      m_state(kStateStart),
      m_unk200(pictures),
      m_unk208(guide),
      m_dialog(nullptr),
      m_status(nullptr),
      m_figure(figure),
      m_materials(materials),
      m_unk244(false) {
    for (int i = 0; i < 2; ++i) {
        SetSourceCharacterFile(i, s_files[i], 1, 0);
    }
    SetFileIndices(0, 1);
    OggyBase::vf05();
    m_status = new (nullptr, -1, nullptr) TtlFigureCustomStatus();
    std::memset(m_members1f0, 0, sizeof(m_members1f0));
    std::memset(m_unk240, 0, sizeof(m_unk240));
    m_procs[kStateStart] = &TtlFigureCustomMix::ProcStart;
    m_procs[kStateMain] = &TtlFigureCustomMix::ProcMain;
    m_procs[kStateMix] = &TtlFigureCustomMix::ProcMix;
    m_procs[kStateDialog] = &TtlFigureCustomMix::ProcDialog;
    m_procs[kStateClose] = &TtlFigureCustomMix::ProcClose;
    m_procs[kStateWait] = &TtlFigureCustomMix::ProcWait;
    m_state = kStateStart;
    TtlMenuCommonTitle* title = g_1415681d0->GetTtlTitle();
    if (title != nullptr) {
        title->SetValueAndTitle(TITLE_VALUE, TITLE_ID);
    }
}

inline TtlFigureCustomMix::~TtlFigureCustomMix() {
    sub_140855af0();
    if (m_dialog != nullptr) {
        delete m_dialog;
        m_dialog = nullptr;
    }
    if (m_status != nullptr) {
        delete m_status;
        m_status = nullptr;
    }
    Common::OggyBase::vf04();
}

void TtlFigureCustomMix::vf11(Eva::EmDrawContext* ctx) {
    if (m_status != nullptr) {
        m_status->vf11(ctx);
    }
    OggyBase::vf11(ctx);
    if (m_dialog != nullptr && !m_dialog->IsSuspended()) {
        m_dialog->vf11(ctx);
    }
}

void TtlFigureCustomMix::vf09(float elapsed) {
    if ((this->*m_procs[m_state])(elapsed) == 0) {
        if (m_status != nullptr) {
            m_status->vf09(elapsed);
        }
        OggyBase::vf09(elapsed);
    }
}

int TtlFigureCustomMix::ProcMain(float elapsed) {
    if (m_dialog != nullptr) {
        m_dialog->vf09(elapsed);
        if (m_dialog->IsSuspended()) {
            if (m_dialog != nullptr) {
                delete m_dialog;
                m_dialog = nullptr;
            }
            SetIntegerSlotValue(SLOT_COMMAND, COMMAND_NONE);
        }
    }
    return 0;
}

int TtlFigureCustomMix::ProcDialog(float elapsed) {
    if (m_dialog != nullptr) {
        m_dialog->vf09(elapsed);
        if (m_dialog->IsSuspended()) {
            if (m_dialog->GetMenuFlag2()) {
                SetIntegerSlotValue(SLOT_COMMAND, COMMAND_MIX);
                m_state = kStateClose;
            } else {
                SetIntegerSlotValue(SLOT_COMMAND, COMMAND_NONE);
                m_state = kStateMain;
            }
            if (m_dialog != nullptr) {
                delete m_dialog;
                m_dialog = nullptr;
            }
        }
    }
    return 0;
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
