#include "XG/Heap.h"
#include "Game/Menu/TtlFigureCustomSkill.h"

#include "Game/Common/InputMgr.h"
#include "Game/Menu/TtlMenuDetailWindow.h"
#include "Game/Menu/Tutorial.h"
#include "XG/OggyDataValues.h"

extern XG::Game::Common::InputMgr* g_141568158;

namespace XG {
namespace Game {
namespace Menu {

void TtlFigureCustomSkill::vf11(Eva::EmDrawContext* ctx) {
    OggyBase::vf11(ctx);
    if (m_detail != nullptr && !m_detail->IsSuspended()) {
        m_detail->vf11(ctx);
    }
    if (m_list != nullptr && !m_list->IsSuspended()) {
        m_list->vf11(ctx);
    }
    if (m_tutorial != nullptr) {
        m_tutorial->vf11(ctx);
    }
}

// Tells the movie whether the keyboard is used as the controller.
void TtlFigureCustomSkill::vf09(float elapsed) {
    if (m_ui40 != nullptr) {
        OggyDataValues values(1);
        values.SetInt(0, g_141568158->IsCurrentKind2());
        m_ui40->interface->set_member(m_ui40, m_members1f0[IS_KEYBOARD_CONTROLLER_ACTIVE], nullptr,
                                      values.GetCount(), values.GetData());
    }
    if ((this->*m_procs[m_state])(elapsed) == 0) {
        OggyBase::vf09(elapsed);
        if (m_detail != nullptr && !m_detail->IsSuspended()) {
            m_detail->vf09(elapsed);
        }
        if (m_list != nullptr) {
            m_list->vf09(elapsed);
        }
    }
}

int TtlFigureCustomSkill::ProcClose(float) {
    SetMenuFlagMask(1, 1);
    m_state = kStateEnd;
    return 0;
}

int TtlFigureCustomSkill::ProcTutorial(float elapsed) {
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
