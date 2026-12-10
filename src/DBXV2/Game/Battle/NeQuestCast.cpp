#include "Game/Battle/NeQuestCast.h"

namespace XG {
namespace Game {
namespace Battle {

NeQuestCast::~NeQuestCast() {
    std::vector<NeElem88>().swap(m_vec048);
    std::vector<NeElem30>().swap(m_vec060);
    std::vector<NeElem30>().swap(m_vec078);
    std::vector<NeElem38>().swap(m_vec090);
    std::vector<NeElem38>().swap(m_vec0a8);
    std::vector<NeElem38>().swap(m_vec0c0);
    std::vector<NeElem34>().swap(m_vec0d8);
    std::vector<NeElem3C>().swap(m_vec0f0);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
