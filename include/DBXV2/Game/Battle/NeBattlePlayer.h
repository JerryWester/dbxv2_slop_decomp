#pragma once

namespace XG { namespace Game { namespace Battle {

// Borrowed field prefix already used by network-event callers. The complete
// object and its original nominal type are not recovered by this view.
struct NeBattlePlayer {
    unsigned char m_unknown00[0x44];
    unsigned int m_index44;
};

}}}
