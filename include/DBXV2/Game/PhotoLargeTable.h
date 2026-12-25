#pragma once

namespace XG { namespace Game { namespace Battle {

// The table of what is large in the photo mode: a costume or part, alone or
// during an action. The caller, Battle/CameraPhoto, keeps a view of its own.
// GUESS: all names.
struct PhotoLargeEntry {
    enum { AVATAR_FIRST = 100, AVATAR_NUM = 8, PLACE_NUM = 2 };

    short GetChara() const;                                        // 0x140861b40
    short GetSlot() const;                                         // 0x140861b50
    int HasChara() const;                                          // 0x140861b80
    int HasPart() const;                                           // 0x140861b90
    int HasSlot() const;                                           // 0x140861ba0
    int IsAction(unsigned short action, unsigned int time) const;  // 0x140861c20
    int IsNotMaster() const;                                       // 0x140861c60
    int IsPlace(int place) const;                                  // 0x140861cd0
    int IsNotAvatar() const;

    short m_part00;              // -1: any
    short m_slot02;              // 0: slot 6, 1: slot 7
    char m_code04[4];            // of the character, empty: any
    short m_place08;             // 0: battle, 1: lobby, else: both
    short m_action0a;            // negative: always
    short m_firstFrame0c;        // negative: no limit
    short m_lastFrame0e;
};
static_assert(sizeof(PhotoLargeEntry) == 0x10, "step of the caller's loop");

struct PhotoLargeTable {
    const PhotoLargeEntry* GetEntries() const;                     // 0x140861b70

    unsigned char unk00[8];
    int m_count08;
    int m_offset0c;              // of the entries, from the start of the table
};

}}}  // namespace XG::Game::Battle
