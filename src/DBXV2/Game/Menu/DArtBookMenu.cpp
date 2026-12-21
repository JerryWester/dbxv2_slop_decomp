#include "XG/Heap.h"
#include "Game/Menu/DArtBookMenu.h"
#include "Job/Helper.h"

namespace XG { namespace Game { namespace Menu {
void sub_14066d830(OggyBase* self, int first, int second);
void sub_1402c8390(OggyBase* self);

// Opaque client helpers. The shared background body stays unread.
void sub_1404c2070(ArtBookBg* background);
void sub_1402c83f0(OggyBase* self, int first, int second);
struct DArtBookDataPrefix;
extern DArtBookDataPrefix* dat_141587dd8;
// Loads the art book message file, by its callees; implementation unread.
void sub_1404c1dc0(DArtBookDataPrefix* data);

DArtBookMenu::DArtBookMenu()
    : OggyBaseSe(0, 0),
      m_child238(nullptr),
      m_child240(nullptr),
      m_child248(nullptr),
      m_child250(nullptr),
      m_child258(nullptr),
      m_child260(nullptr),
      m_value268(0) {
    Common::OggyBase::vf03();
    OggyBase::vf05();
    sub_14066d830(this, 4, 0);
    sub_14066d830(this, 2, 0);
    sub_1402c8390(this);
    m_child240 = new (nullptr, -1, nullptr) ArtBookBg();
    m_child248 = new (nullptr, -1, nullptr) DArtBookMainUI(0);
    SetState(&DArtBookMenu::StateStart);
}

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

void DArtBookMenu::StateStart() {
    if (GetPrevCount() == 0) {
        m_value268 = 0;
        static_cast<DArtBookMainUI*>(m_child248)->SetValue66D850(0);
        sub_1404c2070(static_cast<ArtBookBg*>(m_child240));
    }
    if ((m_ui40 || OggyBase::vf07()) && m_child248->vf07()) {
        sub_1404c1dc0(dat_141587dd8);
        sub_1402c83f0(this, 1, 0);
        SetState(&DArtBookMenu::StateAfterStart);
    }
}
}}}  // namespace XG::Game::Menu
