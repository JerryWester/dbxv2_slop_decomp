#include "XG/Heap.h"
#include "Game/Menu/FesGeneralReception.h"
#include "Job/Helper.h"

// Constructor unwind calls the unsigned vector's public destructor wrapper;
// normal teardown inlines that wrapper and calls its external cleanup provider.
// The original SDK's _Tidy has that observed body and throwing declaration;
// retain its external instantiation without replacing any SDK implementation.
namespace std {
extern template void vector<unsigned int>::_Tidy();
}

namespace XG { namespace Game { namespace Menu {
FesGeneralReception::~FesGeneralReception() {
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
    if (m_child2a0 != nullptr) {
        delete m_child2a0;
        m_child2a0 = nullptr;
    }
    if (m_child2a8 != nullptr) {
        delete m_child2a8;
        m_child2a8 = nullptr;
    }
    if (m_child2b0 != nullptr) {
        delete m_child2b0;
        m_child2b0 = nullptr;
    }
    if (m_child368 != nullptr) {
        delete m_child368;
        m_child368 = nullptr;
    }
    m_values258.clear();
    m_values270.clear();
    m_values288.clear();
}

void FesGeneralReception::vf11(Eva::EmDrawContext* context) {
    if (m_child238 != nullptr) m_child238->vf11(context);
    if (m_child240 != nullptr) m_child240->vf11(context);
    if (m_draw_guide254 != 0 && m_child248 != nullptr)
        m_child248->vf11(context);
    if (m_child2a0 != nullptr) m_child2a0->vf11(context);
    if (m_child2a8 != nullptr) m_child2a8->vf11(context);
    if (m_child2b0 != nullptr) m_child2b0->vf11(context);
    if (m_child368 != nullptr) m_child368->vf11(context);
}

void FesGeneralReception::vf09(float elapsed) {
    Common::Procedure::SingleBase::Update();
    if (m_child238 != nullptr) m_child238->vf09(elapsed);
    if (m_child240 != nullptr) m_child240->vf09(elapsed);
    if (m_child248 != nullptr) m_child248->vf09(elapsed);
    if (m_child2a0 != nullptr) m_child2a0->vf09(elapsed);
    if (m_child2a8 != nullptr) m_child2a8->vf09(elapsed);
    if (m_child2b0 != nullptr) m_child2b0->vf09(elapsed);
    if (m_child368 != nullptr) m_child368->vf09(elapsed);
}
}}}  // namespace XG::Game::Menu
