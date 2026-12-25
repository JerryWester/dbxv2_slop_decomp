#include "XG/Heap.h"
#include "Game/Menu/TtlFigureCustomLevel.h"

#include "Game/Menu/CmnDialog.h"
#include "Game/Menu/Main.h"
#include "Game/Menu/TtlFigureCustomLimitAnim.h"
#include "Game/Menu/TtlFigureCustomStatus.h"
#include "Game/Menu/Tutorial.h"

namespace XG {
namespace Game {
namespace Menu {

extern Main* g_1415681d0;  // the menu service

void TtlFigureCustomLevel::vf11(Eva::EmDrawContext* ctx) {
    if (m_anim != nullptr && !m_anim->IsSuspended()) {
        m_anim->vf11(ctx);
    }
    if (m_status != nullptr) {
        m_status->vf11(ctx);
    }
    OggyBase::vf11(ctx);
    if (m_dialog != nullptr && !m_dialog->IsSuspended()) {
        m_dialog->vf11(ctx);
    }
    if (m_tutorial != nullptr) {
        m_tutorial->vf11(ctx);
    }
}

void TtlFigureCustomLevel::vf09(float elapsed) {
    if ((this->*m_procs[m_state])(elapsed) == 0) {
        if (m_status != nullptr) {
            m_status->vf09(elapsed);
        }
        if (m_anim != nullptr) {
            m_anim->vf09(elapsed);
        }
        OggyBase::vf09(elapsed);
    }
}

int TtlFigureCustomLevel::ProcClose(float) {
    m_state = kStateEnd;
    return 0;
}

// Asks whether to go on when the player has confirmed.
int TtlFigureCustomLevel::ProcMain(float) {
    if (vf07() && GetMenuFlag1()) {
        if (GetMenuFlag2()) {
            if (m_dialog != nullptr) {
                delete m_dialog;
                m_dialog = nullptr;
            }
            m_dialog = new (nullptr, -1, nullptr) CmnDialog();
            m_dialog->Open(2, g_1415681d0->GetTtlText(L"TTL_MNU_FCUS_06_004", 0), 0, nullptr, nullptr, 1, -1, -1);
            m_state = kStateDialog;
        } else {
            m_state = kStateClose;
        }
    }
    return 0;
}

int TtlFigureCustomLevel::ProcTutorial(float elapsed) {
    if (m_tutorial == nullptr) {
        return 1;
    }
    if (m_tutorial->IsSuspended()) {
        if (m_tutorial != nullptr) {
            delete m_tutorial;
            m_tutorial = nullptr;
        }
        m_state = kStateStart;
        return 1;
    }
    m_tutorial->vf18(elapsed, 0);
    return 1;
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
