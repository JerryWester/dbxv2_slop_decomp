#include "Game/Quest/CastConductor.h"

namespace XG {
namespace Game {
namespace Quest {

CastConductor::CastConductor()
    : m_unk020(nullptr),
      m_vec028(30),
      m_vec040(12),
      m_vec058(12),
      m_vec070(12),
      m_vec088(12),
      m_vec0a0(12),
      m_unk0b8(nullptr),
      m_vec0c0(12),
      m_vec0d8(12),
      m_vec0f0(15),
      m_vec108(15),
      m_vec120(15),
      m_vec138(15),
      m_vec1c0(8),
      m_vec1d8(8),
      m_unk1f0(nullptr),
      m_unk1f8(nullptr),
      m_unk200(nullptr),
      m_unk308(nullptr),
      m_monitor(0) {
    for (int i = 0; i < 14; ++i) {
        m_unk150[i] = nullptr;
        m_unk298[i] = nullptr;
    }
    Finalize();
}

CastConductor::~CastConductor() {
    Finalize();
    ClearVec8(m_vec028);
    ClearVec16(m_vec040);
    ClearVec16(m_vec058);
    std::vector<CastElem070>().swap(m_vec070);
    ClearVec8(m_vec088);
    ClearVec8(m_vec0a0);
    ClearVec8(m_vec0c0);
    ClearVec8(m_vec0d8);
    ClearVec8(m_vec0f0);
    ClearVec8(m_vec108);
    ClearVec8(m_vec120);
    ClearVec8(m_vec138);
    ClearVec8(m_vec1c0);
    ClearVec8(m_vec1d8);
    std::vector<CastSub208*>().swap(m_vec208);
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
