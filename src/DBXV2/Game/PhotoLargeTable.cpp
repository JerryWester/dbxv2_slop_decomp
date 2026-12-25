#include "Game/PhotoLargeTable.h"
#include "Game/Common/CharaNames.h"
#include <cstring>

namespace XG { namespace Game { namespace Battle {

short PhotoLargeEntry::GetChara() const {
    return CharCodeToId(m_code04);
}

short PhotoLargeEntry::GetSlot() const {
    switch (m_slot02) {
    case 0: return 6;
    case 1: return 7;
    }
    return -1;
}

const PhotoLargeEntry* PhotoLargeTable::GetEntries() const {
    return reinterpret_cast<const PhotoLargeEntry*>(reinterpret_cast<const char*>(this) + m_offset0c);
}

int PhotoLargeEntry::HasChara() const {
    return strcmp(m_code04, "") != 0;
}

int PhotoLargeEntry::HasPart() const {
    return m_part00 != -1;
}

// The body of IsNotMaster, which retail has expanded in HasSlot. As an inline
// function with two callers the compiler would not expand it.
inline int PhotoLargeEntry::IsNotAvatar() const {
    if (strcmp(m_code04, "") == 0) return 0;
    for (int i = 0; i < AVATAR_NUM; ++i) {
        if (strcmp(m_code04, GetCharacterCode(AVATAR_FIRST + i)) == 0) return 0;
    }
    return 1;
}

int PhotoLargeEntry::HasSlot() const {
    if (IsNotAvatar() || m_slot02 == -1) return 0;
    return 1;
}

int PhotoLargeEntry::IsAction(unsigned short action, unsigned int time) const {
    if (m_action0a < 0) return 1;
    if (m_action0a != static_cast<short>(action)) return 0;
    if (m_firstFrame0c >= 0 && time < static_cast<unsigned int>(m_firstFrame0c << 16)) return 0;
    if (m_lastFrame0e >= 0 && time > static_cast<unsigned int>(m_lastFrame0e << 16)) return 0;
    return 1;
}

int PhotoLargeEntry::IsNotMaster() const {
    if (strcmp(m_code04, "") == 0) return 0;
    for (int i = 0; i < AVATAR_NUM; ++i) {
        if (strcmp(m_code04, GetCharacterCode(AVATAR_FIRST + i)) == 0) return 0;
    }
    return 1;
}

int PhotoLargeEntry::IsPlace(int place) const {
    return static_cast<unsigned short>(m_place08) >= PLACE_NUM || m_place08 == place;
}

}}}  // namespace XG::Game::Battle
