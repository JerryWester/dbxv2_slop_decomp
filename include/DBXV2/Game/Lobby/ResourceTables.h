#pragma once
#include <map>
#include <unordered_map>
#include <vector>
#include "Game/Battle/CharacterFileTable.h"

namespace XG {
namespace Game {
namespace Lobby {

// GUESS: names. The rows of the tables; the meaning of the values is unknown.
struct ResourceIds {
    short m_ids[17];
};
struct ResourceIds88 {
    short m_ids[17];
};
struct ResourceChara {
    unsigned char m_unk00[0x8a];
};
struct ResourcePlace {
    unsigned char m_unk00[0x20];
    float m_unk20;  // GUESS: type; the row has an alignment of 4
};
struct ResourceRow18 {
    unsigned char m_unk00[0x14];
    int m_unk14;  // GUESS: type; the row has an alignment of 4
};
struct ResourceRow0c {
    unsigned char m_unk00[0x8];
    int m_unk08;  // GUESS: type; the row has an alignment of 4
};

// GUESS: name. Table data parsed from the resource files, a member of both
// CResource classes.
struct ResourceTables {
    ResourceTables();   // 0x140417c50
    ~ResourceTables();  // 0x140417dc0
    void Setup();       // 0x140417ef0, not written
    void Clear();       // 0x1404187b0
    int IsReady();      // 0x140418c20, not written
    void Request();     // 0x140418c70, not written

    ResourceRow0c* sub_140418830(short id);             // 0x140418830, or nullptr
    ResourceIds88* sub_140418880(short id);             // 0x140418880, not checked
    int sub_140418910(short id, int index);             // 0x140418910 one of the ids, or -1
    ResourceChara* sub_1404189c0(short id, int index);  // 0x1404189c0 the row of that id, or nullptr
    ResourceChara* sub_140418b10(int id);               // 0x140418b10, or nullptr
    ResourceRow18* sub_140418bb0(unsigned int index);   // 0x140418bb0
    ResourcePlace* sub_140418bd0(short id);             // 0x140418bd0, not checked

    Battle::CharacterFileTable* m_files;                // +0x00, owned
    std::unordered_map<short, ResourceIds> m_ids08;     // +0x08
    std::unordered_map<short, ResourceChara> m_charas48;  // +0x48
    std::unordered_map<short, ResourceIds88> m_ids88;   // +0x88
    std::map<short, ResourcePlace> m_placesc8;          // +0xc8
    std::vector<ResourceRow18> m_rowsd8;                // +0xd8
    std::map<short, ResourceRow0c> m_rowsf0;            // +0xf0
};
static_assert(sizeof(ResourceTables) == 0x100, "ResourceTables size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
