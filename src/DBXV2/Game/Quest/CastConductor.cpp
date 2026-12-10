#include "Game/Quest/CastConductor.h"

namespace XG {
namespace Game {
namespace Quest {

CastConductor::~CastConductor() {
    Finalize();
    ClearVec8(m_vec028);
    ClearVec16(m_vec040);
    ClearVec16(m_vec058);
    std::vector<void*>().swap(m_vec070);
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
