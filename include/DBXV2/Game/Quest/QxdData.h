#pragma once

namespace XG {
namespace Game {
namespace Quest {

// The quest data files (QML and QXD) share a 16-byte header: "#QML"/"#QXD"
// (the '#' becomes '!' once the file is prepared), a 0xfffe byte order mark
// and the record count. GUESS: names.
struct QxdHeader {
    char m_magic00[4];
    unsigned short m_bom04;
    unsigned short m_unk06;
    int m_count08;
    unsigned int m_offset0c;  // from the file start to the records
};

// GUESS: one quest record of a QXD file (0x124 bytes). The offset fields are
// relative to the record once the file is prepared.
struct QxdQuest {
    char m_name00[0x10];  // the quest's code
    int m_id10;           // +0x10
    int m_episode14;      // +0x14: the episode; numbers from 0x13 are the extra ones
    unsigned char m_unknown018[0x24 - 0x18];
    unsigned int m_offset24;
    unsigned char m_unknown028[0x5c - 0x28];
    unsigned int m_offset5c;
    unsigned char m_unknown060[4];
    unsigned int m_offset64;
    unsigned char m_unknown068[0x78 - 0x68];
    int m_scriptCount78;      // +0x78
    unsigned int m_offset7c;  // +0x7c: m_scriptCount78 names of 0x20 bytes
    unsigned char m_unknown080[0xac - 0x80];
    unsigned int m_offsetac;
    unsigned char m_unknown0b0[4];
    unsigned int m_offsetb4;
    int m_itemCountb8;      // +0xb8
    unsigned int m_offsetbc;  // +0xbc: m_itemCountb8 8-byte items
    unsigned char m_unknown0c0[4];
    unsigned int m_offsetc4;
    unsigned char m_unknown0c8[0x104 - 0xc8];
    int m_flags104;
    int m_flags108;
    int m_flags10c;
    unsigned char m_unknown110[0x124 - 0x110];

    struct Item {
        int m_unk00;
        unsigned short m_value04;
        unsigned short m_value06;
    };

    Item* GetItems();               // 0x1407fc1b0
    Item* GetItem(int index) { return &GetItems()[index]; }
    void* GetData7c();              // 0x1407fc1c0
    void* GetData64();              // 0x1407fc1d0
    int TestFlags(int flags);       // 0x1407fc1e0: no flags asks for a clear word
    int TestFlags104(int flags);    // 0x1407fc200
    int TestFlags108(int flags);    // 0x1407fc210
    void* GetDataac();              // 0x1407fc220
    void* GetDatab4();              // 0x1407fc230
    void* GetData5c();              // 0x1407fc240
    void* GetDatac4();              // 0x1407fc250
};

// GUESS: a loaded QXD file of one quest type.
struct QxdFile : QxdHeader {
    unsigned char m_unknown10[0x2c - 0x10];
    unsigned int m_tableOffset2c;  // +0x2c: from the file start to the table pair

    QxdQuest* GetQuest(int index) {
        if (m_count08 > 0 && index < m_count08) {
            return reinterpret_cast<QxdQuest*>(reinterpret_cast<char*>(this) + m_offset0c +
                                               index * static_cast<long long>(sizeof(QxdQuest)));
        }
        return nullptr;
    }
};

int PrepareQml(QxdHeader* file);  // 0x1407fc040: record count, or 0
void PrepareQxd(QxdFile* file);   // 0x1407fc090

}  // namespace Quest
}  // namespace Game
}  // namespace XG
