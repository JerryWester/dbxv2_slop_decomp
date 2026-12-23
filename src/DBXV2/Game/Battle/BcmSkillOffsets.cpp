#include "Game/Battle/Command.h"

namespace XG {
namespace Game {
namespace Battle {

// The actions of a skill are numbered from the start of its own file. Moves the
// action indices of an entry to where the file of the skill begins.
void PatchBcmSkillOffsets(BcmEntry* entry, int base) {
    entry->m_bacId20 += base;
    if (entry->m_chargedBacId22 > 0) entry->m_chargedBacId22 += base;
    if (entry->m_bacId24 > 0) entry->m_bacId24 += base;
    if (entry->m_bacId26 > 0) entry->m_bacId26 += base;
    if (entry->m_bacId28 > 0) entry->m_bacId28 += base;
    if (entry->m_bacId2a >= 0) entry->m_bacId2a += base;
    if (entry->m_bacId2c >= 0) entry->m_bacId2c += base;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
