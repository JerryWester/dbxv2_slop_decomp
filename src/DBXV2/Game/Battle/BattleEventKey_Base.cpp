#include "Game/Battle/BattleEventKey_Base.h"

namespace XG { namespace Game { namespace Battle {

BattleEventKey_Base::~BattleEventKey_Base() {}

void BattleEventKey_Base::vf02() {
    if (m_state08 == 2)
        vf05();
    m_state08 = 2;
}

}}}
