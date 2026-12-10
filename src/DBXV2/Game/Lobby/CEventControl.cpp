#include "Game/Lobby/CEventControl.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Lobby {

extern void* g_141568168;
extern void sub_1402c8d60(void* mgr, int a, int b);

CEventControl::~CEventControl() {
    if (m_unk670 != nullptr) {
        m_unk670->vf05();
        m_unk670 = nullptr;
    }
    if (m_unk678 != nullptr) {
        m_unk678->vf05();
        m_unk678 = nullptr;
    }
    if (m_unk668 != nullptr) {
        delete m_unk668;
        m_unk668 = nullptr;
    }
    sub_1402c8d60(g_141568168, 0, 0);
    if (m_unk680 != nullptr) {
        delete m_unk680;
        m_unk680 = nullptr;
    }
    std::vector<EventVecElem16>().swap(m_vec70);
    if (m_unk68 != nullptr) {
        delete m_unk68;
        m_unk68 = nullptr;
    }
    if (m_unk650 != nullptr) {
        delete m_unk650;
        m_unk650 = nullptr;
    }
    if (m_unk658 != nullptr) {
        delete m_unk658;
        m_unk658 = nullptr;
    }
    if (m_unk640 == 0 && m_unk638 != nullptr) {
        delete m_unk638;
        m_unk638 = nullptr;
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
