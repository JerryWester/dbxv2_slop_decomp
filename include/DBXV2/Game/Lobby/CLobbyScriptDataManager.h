#pragma once
#include "Game/Lobby/CSingleton.h"
#include "Game/Lobby/CUniValue.h"
#include "XG/Monitor.h"
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

namespace XG {
namespace Game {
namespace Lobby {

// What the destructor at 0x1402db6a0 (folded) belongs to is not known.
struct LobbyScriptSource {
    ~LobbyScriptSource();  // 0x1402db6a0
};

// 0xe0 bytes, not reviewed: what a character or an object of the lobby gets for
// its script id.
struct LobbyScriptData {
    ~LobbyScriptData();  // 0x140408f20
    long long m_unk00[0x1c];
};

class CLobbyScriptDataManager : public CSingleton<CLobbyScriptDataManager> {
public:
    CLobbyScriptDataManager();
    virtual ~CLobbyScriptDataManager();

    void Clear();  // 0x14042cf90
    const LobbyScriptData* sub_14042d170(int id);  // 0x14042d170, for the script of a character
    const LobbyScriptData* sub_14042d240(int id);  // 0x14042d240
    const void* sub_14041a4f0();                   // 0x14041a4f0 (folded), not reviewed

private:
    // GUESS: the value types. The nodes give their sizes, the destructors their
    // strings and vectors; the plain fields are open.
    struct TextEntry {
        long long m_unk00[5];
        std::string m_text28;
    };
    struct ValueList {
        long long m_unk00;
        std::vector<CUniValue> m_values08;
    };
    struct NameLists {
        std::vector<std::string> m_names00;
        std::vector<std::string> m_names18;
        std::vector<int> m_numbers30;
        std::vector<void*> m_unk48;
    };

    LobbyScriptSource* m_unk08;                             // 0x008
    std::map<int, TextEntry> m_map10;                       // 0x010
    std::map<int, TextEntry> m_map20;                       // 0x020
    std::map<int, ValueList> m_map30;                       // 0x030
    std::unordered_map<int, LobbyScriptData> m_scripts40;   // 0x040
    std::unordered_map<int, LobbyScriptData> m_scripts80;   // 0x080, for the characters
    std::unordered_map<std::string, CUniValue> m_valuesc0;  // 0x0c0
    std::unordered_map<std::string, CUniValue> m_values100; // 0x100
    std::unordered_map<std::string, int> m_numbers140;      // 0x140
    std::unordered_map<std::string, NameLists> m_lists180;  // 0x180
    std::unordered_map<int, void*> m_umap1c0;               // 0x1c0
    Monitor m_monitor;                                      // 0x200..0x227
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
