#include "XG/Heap.h"
#include "Game/Menu/DArtBookMenu.h"
#include "Job/Helper.h"

namespace XG { namespace Game { namespace Menu {
DArtBookMenu::~DArtBookMenu() {
    OggyBase::vf12();
    for (auto it = m_list08.begin(); it != m_list08.end();) {
        static_cast<Job::HandlePrefix*>(*it)->Detach();
        it = m_list08.erase(it);
    }
    if (m_child238 != nullptr) {
        delete m_child238;
        m_child238 = nullptr;
    }
    if (m_child240 != nullptr) {
        delete m_child240;
        m_child240 = nullptr;
    }
    if (m_child248 != nullptr) {
        delete m_child248;
        m_child248 = nullptr;
    }
    if (m_child250 != nullptr) {
        delete m_child250;
        m_child250 = nullptr;
    }
    if (m_child258 != nullptr) {
        delete m_child258;
        m_child258 = nullptr;
    }
    if (m_child260 != nullptr) {
        delete m_child260;
        m_child260 = nullptr;
    }
}

void DArtBookMenu::vf11(Eva::EmDrawContext* context) {
    if (m_child240) m_child240->vf11(context);
    if (m_child248) m_child248->vf11(context);
    if (m_child238) m_child238->vf11(context);
    if (m_child250) m_child250->vf11(context);
    if (m_child258) m_child258->vf11(context);
    if (m_child260) m_child260->vf11(context);
}

int DArtBookMenu::vf07() {
    if (OggyBase::vf07() && m_child248->vf07() && m_child240->vf07()) {
        return 1;
    }
    return 0;
}

void DArtBookMenu::vf09(float elapsed) {
    Common::Procedure::Single<DArtBookMenu>::Update();
    if (m_child240) m_child240->vf09(elapsed);
    if (m_child238) m_child238->vf09(elapsed);
    if (m_child248) m_child248->vf09(elapsed);
    if (m_child250) m_child250->vf09(elapsed);
    if (m_child258) m_child258->vf09(elapsed);
    if (m_child260) m_child260->vf09(elapsed);
}
}}}  // namespace XG::Game::Menu
