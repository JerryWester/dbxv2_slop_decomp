#include "XG/Heap.h"
#include "Game/Menu/CheFriendshipMain.h"
#include "Job/Helper.h"

// Constructor unwind calls the unsigned vector's public destructor wrapper;
// normal teardown inlines that wrapper and calls its external cleanup provider.
// The original SDK's _Tidy has that observed body and throwing declaration;
// retain its external instantiation without replacing any SDK implementation.
namespace std {
extern template void vector<unsigned int>::_Tidy();
}

namespace XG { namespace Game { namespace Menu {
void sub_140363bf0(void* resource);
CheFriendshipMain::~CheFriendshipMain() {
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
    if (m_child2d8 != nullptr) {
        delete m_child2d8;
        m_child2d8 = nullptr;
    }
    if (m_child2e0 != nullptr) {
        delete m_child2e0;
        m_child2e0 = nullptr;
    }
    if (m_child300 != nullptr) {
        delete m_child300;
        m_child300 = nullptr;
    }
    m_values258.clear();
    m_values270.clear();
    m_values288.clear();
    m_values2a0.clear();
    m_values2b8.clear();
    m_translucence310.Reset();
    sub_140363bf0(m_resource2f0);
}

void CheFriendshipMain::vf11(Eva::EmDrawContext* context) {
    if (m_child238 != nullptr) m_child238->vf11(context);
    if (m_draw_guide254 != 0 && m_child248 != nullptr)
        m_child248->vf11(context);
    if (m_child2d8 != nullptr) m_child2d8->vf11(context);
    if (m_child2e0 != nullptr) m_child2e0->vf11(context);
    if (m_child300 != nullptr) m_child300->vf11(context);
    if (m_child240 != nullptr) m_child240->vf11(context);
}

void CheFriendshipMain::vf09(float elapsed) {
    Common::Procedure::SingleBase::Update();
    if (m_child238 != nullptr) m_child238->vf09(elapsed);
    if (m_child240 != nullptr) m_child240->vf09(elapsed);
    if (m_child248 != nullptr) m_child248->vf09(elapsed);
    if (m_child2d8 != nullptr) m_child2d8->vf09(elapsed);
    if (m_child2e0 != nullptr) m_child2e0->vf09(elapsed);
    if (m_child300 != nullptr) m_child300->vf09(elapsed);
    m_translucence310.Update(elapsed);
}
}}}  // namespace XG::Game::Menu
