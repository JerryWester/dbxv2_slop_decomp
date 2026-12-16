#pragma once
#include <cstddef>
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Battle {

// Minimum observed state/lifetime view; allocation extent and original virtual
// parameter contracts remain unknown. Uncalled slots are declaration-only.
class BattleEventKey_Base {
public:
    virtual ~BattleEventKey_Base();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();

    // Only equality with 2 and a 32-bit store are observed; signedness and the
    // original state names are unrecovered.
    unsigned int m_state08;
};

static_assert(offsetof(BattleEventKey_Base, m_state08) == 8, "observed state word");
static_assert(sizeof(BattleEventKey_Base) == 0x10, "minimum source view");

}}}
