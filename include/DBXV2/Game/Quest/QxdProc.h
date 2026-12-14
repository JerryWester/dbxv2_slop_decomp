#pragma once

namespace XG {
namespace Game {
namespace Quest {

// GUESS: one quest record of a QXD file (0x124 bytes).
struct QxdQuest {
    unsigned char m_unknown000[0x10];
    int m_id10;  // +0x10
    unsigned char m_unknown014[0xb8 - 0x14];
    int m_itemCountb8;   // +0xb8
    int m_itemOffsetbc;  // +0xbc: from this record to m_itemCountb8 8-byte items
    unsigned char m_unknown0c0[0x124 - 0xc0];

    struct Item {
        int m_unk00;
        unsigned short m_value04;
        unsigned short m_value06;
    };
    Item* GetItems();               // sub_1407fc1b0
    Item* GetItem(int index) { return &GetItems()[index]; }
    int TestFlags(int flags);       // sub_1407fc1e0 (flags at +0x10c)
};

// GUESS: a loaded QXD file of one quest type.
struct QxdFile {
    unsigned char m_unknown00[8];
    int m_questCount08;   // +0x08
    unsigned int m_questOffset0c;  // +0x0c: from the file start to the records
    unsigned char m_unknown10[0x2c - 0x10];
    unsigned int m_tableOffset2c;  // +0x2c: from the file start to the table pair

    QxdQuest* GetQuest(int index) {
        if (m_questCount08 > 0 && index < m_questCount08) {
            return reinterpret_cast<QxdQuest*>(reinterpret_cast<char*>(this) + m_questOffset0c +
                                               index * static_cast<long long>(sizeof(QxdQuest)));
        }
        return nullptr;
    }
};

// GUESS: name. The quest player defaults (character code and the like).
struct QxdPlayerState {
    void Clear();  // 0x14080a1a0

    int m_unk00;
    char m_chara04[4];
    int m_unk08;
    char m_chara0c[4];
    int m_unk10;
    float m_values14[17];
    int m_unk58;
    int m_unk5c;
    int m_unk60;
    int m_unk64;
    int m_unk68;
    int m_unk6c;
    int m_unk70;
    int m_unk74;
    int m_unk78;
    int m_unk7c;
    int m_unk80;
    int m_pad84;
};

// RTTI QxdProc (vtable dat_141112c88, 0x90 bytes; the quest system keeps
// one at +0x928). Answers lookups on the loaded quest data files.
// GUESS: method names.
class QxdProc {
public:
    QxdProc();            // 0x140808630
    virtual ~QxdProc() {}  // deleting 0x140808660

    // The table of a quest type's file: the first one, or the second (`second`
    // nonzero); `part` 1 gives its entries, 2 the table itself.
    void* GetTable(int type, int second, int part);              // 0x1408086a0
    QxdQuest::Item* GetItem(int type, int id, int index);        // 0x140808710
    int GetItemCount(int type, int id);                          // 0x140808750
    int GetItemValue04(int type, int id, int index);             // 0x140808770
    int GetItemValue06(int type, int id, int index);             // 0x1408087b0
    int TestQuestFlags(int type, int id, int flags);             // 0x1408087f0
    QxdQuest* FindQuest(int type, int id);                       // 0x140808d10
    void ResetPlayerState();                                     // 0x140809930

private:
    QxdPlayerState m_state08;
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
