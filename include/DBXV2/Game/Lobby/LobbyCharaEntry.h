#pragma once
#include <string>

namespace XG { namespace Game { namespace Lobby {

// 0xe0-byte entry of the dat_141568240 table (stride 0xe0 in sub_14027a330).
// Field layout follows Clear (0x1402040f0) and the inline copy assignment in
// NeAvater::vf06; meanings are unknown. Game/Lobby/CMain.cpp still has its own
// prefix-only copy of this definition; it should include this header when
// that unit is next claimed. The copy assignment in NeAvater::vf06 moves
// +0x00..+0x74, +0x74..+0x8c and +0xd0..+0xe0 as blocks but the remaining
// fields one by one, so the blocks are nested trivially copyable members
// (one 0x8c-byte member copies differently).
struct LobbyCharaBlock00 {
    int m_unknown00[3];        // +0x00, -1
    int m_unknown0c[5];        // +0x0c, 0
    int m_unknown20[20];       // +0x20, -1
    short m_unknown70;         // +0x70, -1
};
struct LobbyCharaBlock74 {
    LobbyCharaBlock74() : m_unk7c(0), m_unk80(0), m_unk84(0) {}
    int m_unknown74;           // +0x74, 0
    int m_unknown78;           // +0x78, 0
    int m_unk7c;               // +0x7c
    int m_unk80;               // +0x80
    int m_unk84;               // +0x84
    int m_unknown88;           // +0x88, 0
};
struct LobbyCharaBlockD0 {
    long long m_unknown00;     // +0xd0, 0
    long long m_unknown08;     // +0xd8, 0
};

struct LobbyCharaEntry {
    LobbyCharaEntry() { Clear(); }

    void Clear();  // sub_1402040f0

    LobbyCharaBlock00 m_block00;  // +0x00
    LobbyCharaBlock74 m_block74;  // +0x74
    int m_unknown8c;              // +0x8c, 0
    int m_id;                     // +0x90, -1
    short m_unknown94;            // +0x94..+0xa4, -1
    short m_unknown96;
    short m_unknown98;
    short m_unknown9a;
    short m_unknown9c;
    short m_unknown9e;
    short m_unknowna0;
    short m_unknowna2;
    short m_unknowna4;
    int m_unknowna8;              // +0xa8, 0
    std::string m_name;           // +0xb0
    LobbyCharaBlockD0 m_blockd0;  // +0xd0
};

struct LobbyCharaTable {
    LobbyCharaEntry* AddEntry();                       // sub_140279e60
    void Register(int id);                             // sub_140279f00
    LobbyCharaEntry* Find(int id);                     // sub_14027a330
    void Set(const LobbyCharaEntry* entry, int arg);   // sub_14027a660
    void Get(LobbyCharaEntry* entry, int id);          // sub_14027a150
};

static_assert(sizeof(LobbyCharaEntry) == 0xe0, "table stride");

}}}
