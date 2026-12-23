#pragma once
#include "Game/Lobby/CSingleton.h"
#include "XG/Monitor.h"
#include <map>
#include <string>
#include <unordered_map>

namespace XG {
namespace Game {
namespace Lobby {

class CLobbyScriptDataManager : public CSingleton<CLobbyScriptDataManager> {
public:
    CLobbyScriptDataManager();
    virtual ~CLobbyScriptDataManager();

    const void* sub_14042d170(int id);  // 0x14042d170, not reviewed; for the script of a character
    const void* sub_14041a4f0();        // 0x14041a4f0 (folded), not reviewed

private:
    struct MapVal1 { std::string s; };
    struct MapVal2 { std::string s; int x; };
    struct UMapVal1 { std::string s; };
    struct UMapVal2 { std::string s; int x; };
    struct UMapVal3 { std::string s; int x; int y; };
    struct UMapVal4 { std::string s; int x; int y; int z; };

    void* m_unk08;                             // 0x008
    std::map<int, MapVal1> m_map10;            // 0x010..0x01f
    std::map<int, MapVal1> m_map20;            // 0x020..0x02f
    std::map<int, MapVal2> m_map30;            // 0x030..0x03f
    std::unordered_map<int, UMapVal1> m_umap40;   // 0x040..0x07f
    std::unordered_map<int, UMapVal1> m_umap80;   // 0x080..0x0bf
    std::unordered_map<int, UMapVal2> m_umapc0;   // 0x0c0..0x0ff
    std::unordered_map<int, UMapVal2> m_umap100;  // 0x100..0x13f
    std::unordered_map<int, UMapVal3> m_umap140;  // 0x140..0x17f
    std::unordered_map<int, UMapVal4> m_umap180;  // 0x180..0x1bf
    std::unordered_map<int, int> m_umap1c0;       // 0x1c0..0x1ff
    Monitor m_monitor;                            // 0x200..0x227
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
