#pragma once
#include <string>
#include <unordered_map>

#include "Game/Lobby/CUniValue.h"
#include "Game/Lobby/CameraManager.h"

namespace XG {
class MapWorld;
namespace Eva {
class EmDrawContext;
}

namespace Game {
namespace MatchingLobby {
class CMap;
}
namespace Common {
struct CharaWorld778;
}

namespace Lobby {

// GUESS: name. The map that is shown; only the member below is known.
struct LobbyMapView {
    unsigned char m_pad00[0x70];
    Common::CharaWorld778* m_world70;  // +0x70 given to the models and to PhysChar
};

// Hands the questions about the map on to the CMap of the lobby or of the matching lobby, whichever
// runs. RTTI: XG::Game::Lobby::CMapAdaptor, vtable 0x1410824b8. GUESS: the names of the methods.
class CMapAdaptor : public CSingleton<CMapAdaptor> {
public:
    typedef std::unordered_map<std::string, CUniValue>::iterator ValueIterator;

    CMapAdaptor();  // 0x1403b2740
    // The destructor is implicit: 0x1403b2750 (deleting) is the one of CSingleton.

    void sub_1403b2790(void* arg);       // 0x1403b2790 does nothing in either lobby
    void sub_1403b2850(Eva::EmDrawContext* context);  // 0x1403b2850, not reviewed
    ValueIterator GetFirstValue();       // 0x1403b2910
    ValueIterator GetEndOfValues();      // 0x1403b29e0
    CUniValue* FindValue(const std::string& name);  // 0x1403b2ab0
    int sub_1403b2b70();                 // 0x1403b2b70 the id of the current map
    LobbyMapView* sub_1403b2c30();       // 0x1403b2c30 the current map
    int GetMapNumber();                  // 0x1403b2cf0
    int GetUnk370();                     // 0x1403b2db0
    MapWorld* GetLayer(int id);          // 0x1403b2e70
    static MatchingLobby::CMap* GetMatchingMap();  // 0x1403b2f30
    void* GetUnk3b0();                   // 0x1403b2f80
    // GUESS: the arguments. Finds a named place of the map; the same function as GetPlace.
    int sub_1403b3140(const int& map, const char* name, Eva::EmVector* place, float* angle, int arg5);
    int GetPlace(const int& id, const char* name, Eva::EmVector* position, float* angle, int use_id);  // 0x1403b3140
    int sub_1403b3240(int arg);          // 0x1403b3240
    int sub_1403b3300(void* arg1, void* arg2);  // 0x1403b3300
    int sub_1403b33e0(int arg);          // 0x1403b33e0, 1 in the matching lobby
    int sub_1403b34a0(int arg);          // 0x1403b34a0, 1 in the matching lobby
    int IsValueSet(const char* name);    // 0x1403b3560
    int IsOutdoor(int id);               // 0x1403b3620, 0 in the matching lobby
    int HaveSameArea(int id1, int id2);  // 0x1403b36e0, 1 in the matching lobby
    int sub_1403b37d0();                 // 0x1403b37d0 whether the map is ready
    // GUESS: name. Whether the line from start to end hits the map.
    int CastRay(const Eva::EmVector* start, const Eva::EmVector* end, int layer, Eva::EmVector* normal, void* arg5, void* arg6);  // 0x1403b3890
    void SetUnk470(int value);           // 0x1403b3990, nothing in the matching lobby
};
static_assert(sizeof(CMapAdaptor) == 0x8, "CMapAdaptor size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
