#include "Game/Quest/QuestPlayerInfomation.h"
#include "XG/Heap.h"

#include <string>

// The local chara entry releases its name through the shared out-of-line
// std::string destructor (sub_140041a50), as in Lobby/CMain.cpp.
namespace std {
extern template basic_string<char>::~basic_string();
}

namespace XG {
namespace Game {
namespace Quest {

int sub_1402900c0(int chara_id);  // nonzero for created (avatar) characters

namespace {

// 0xe0-byte entry of the dat_141568240 character table; the same type as
// Lobby/CMain.cpp's LobbyCharaEntry. GUESS: field meaning.
struct QuestCharaEntry {
    QuestCharaEntry() : m_unk7c(0), m_unk80(0), m_unk84(0) { Clear(); }

    void Clear();                                               // sub_1402040f0
    QuestCharaEntry& operator=(const QuestCharaEntry& other);  // sub_1405e1fd0

    int m_chara00;                 // +0x00
    unsigned char m_pad04[0x1e];   // +0x04
    short m_value22;               // +0x22
    unsigned char m_pad24[0x4];    // +0x24
    short m_stats28[5];            // +0x28
    unsigned char m_pad32[0x42];   // +0x32
    unsigned short m_value74;      // +0x74
    unsigned short m_parts76[3];   // +0x76
    int m_unk7c;                   // +0x7c
    int m_unk80;                   // +0x80
    int m_unk84;                   // +0x84
    unsigned char m_pad88[0x8];    // +0x88
    int m_id90;                    // +0x90
    unsigned short m_colors94[9];  // +0x94
    unsigned char m_pad_a6[0xa];   // +0xa6
    std::string m_name;            // +0xb0
    unsigned char m_pad_d0[0x10];  // +0xd0
};

struct QuestCharaTable {
    QuestCharaEntry* AddEntry();                               // sub_140279e60
    void Remove(int id);                                       // sub_140279f00
    void Get(QuestCharaEntry* out, int id);                    // sub_14027a150
    void Set(const QuestCharaEntry* entry, int id);            // sub_14027a660
};

}  // namespace

extern QuestCharaTable* g_141568240;

inline void QuestPlayerInfomation::Release() {
    if (m_index08 >= 0) {
        g_141568240->Remove(m_index08 + 100);
    }
    m_index08 = -1;
    m_setup0c.Init();
}

QuestPlayerInfomation::QuestPlayerInfomation() : m_index08(-1) {
    m_setup0c.Init();
}

void QuestPlayerInfomation::Store(QuestPlayerParty* party, int index) {
    if (index < 0 || index >= GetPlayerCount()) {
        return;
    }
    Release();
    QuestPlayerSetup* setup = &party->m_players64[index];
    QuestCharaEntry entry;
    QuestCharaTable* table = g_141568240;
    table->Get(&entry, index);
    int chara = entry.m_chara00;
    int id = index + 100;
    table->Remove(id);
    QuestCharaEntry* parked = table->AddEntry();
    *parked = entry;
    parked->m_id90 = id;
    table->Set(parked, id);
    setup->m_chara00 = setup->m_chara00 >= 0 ? setup->m_chara00 : chara;
    setup->m_value20 = entry.m_value74;
    if (sub_1402900c0(setup->m_chara00)) {
        setup->m_parts24[0] = entry.m_parts76[0];
        setup->m_parts24[1] = entry.m_parts76[1];
        setup->m_parts24[2] = static_cast<short>(entry.m_unk7c >> 16);
        setup->m_parts24[3] = static_cast<short>(entry.m_unk80 >> 16);
        setup->m_parts24[4] = static_cast<short>(entry.m_unk84 >> 16);
        setup->m_parts24[5] = entry.m_parts76[2];
        for (int i = 0; i < 9; ++i) {
            setup->m_colors34[i] = entry.m_colors94[i];
        }
        for (int i = 0; i < 5; ++i) {
            setup->m_stats_a0[i] = entry.m_stats28[i];
        }
        setup->m_value_b4 = entry.m_value22;
    }
    m_setup0c = *setup;
    m_index08 = index;
}

int QuestPlayerInfomation::Restore(QuestPlayerSetup* setup, int slot, int index) {
    int current = m_index08;
    if (current < 0) {
        return 0;
    }
    if (index != current) {
        return 0;
    }
    int chara = m_setup0c.m_chara00;
    setup->m_chara00 = chara;
    setup->m_value20 = m_setup0c.m_value20;
    if (sub_1402900c0(chara)) {
        for (int i = 0; i < 6; ++i) {
            setup->m_parts24[i] = m_setup0c.m_parts24[i];
        }
        for (int i = 0; i < 9; ++i) {
            setup->m_colors34[i] = m_setup0c.m_colors34[i];
        }
        for (int i = 0; i < 5; ++i) {
            setup->m_stats_a0[i] = m_setup0c.m_stats_a0[i];
        }
        setup->m_value_c0 = m_setup0c.m_value_c0;
        setup->m_value_b4 = m_setup0c.m_value_b4;
    }
    QuestCharaTable* table = g_141568240;
    QuestCharaEntry entry;
    table->Get(&entry, index + 100);
    table->Remove(slot);
    QuestCharaEntry* restored = table->AddEntry();
    *restored = entry;
    restored->m_id90 = slot;
    table->Set(restored, slot);
    return 1;
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
