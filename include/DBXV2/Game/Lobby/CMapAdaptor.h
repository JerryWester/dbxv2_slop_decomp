#pragma once
#include "Game/Lobby/CameraManager.h"

namespace XG {
namespace Game {
namespace Common {
struct CharaWorld778;
}

namespace Lobby {

// GUESS: name. The map that is shown; only the member below is known.
struct LobbyMapView {
    unsigned char m_pad00[0x70];
    Common::CharaWorld778* m_world70;  // +0x70 given to the models and to PhysChar
};

// XG::Game::Lobby::CMapAdaptor, vtable 0x1410824b8. Only what the lobby
// characters use is declared here.
class CMapAdaptor : public CSingleton<CMapAdaptor> {
public:
    CMapAdaptor();  // 0x1403b2740
    int sub_1403b2b70();  // 0x1403b2b70 GUESS: the id of the current map
    // GUESS: the arguments. Finds a named place of the map.
    int sub_1403b3140(const int& map, const char* name, Eva::EmVector* place, float* angle, int arg5);  // 0x1403b3140
    int sub_1403b37d0();  // 0x1403b37d0
    LobbyMapView* sub_1403b2c30();  // 0x1403b2c30
    // CMap::GetPlace of the lobby or of the matching lobby.
    int GetPlace(const int& id, const char* name, Eva::EmVector* position, float* angle, int use_id);  // 0x1403b3140
    // GUESS: name. Whether the line from start to end hits the map.
    int CastRay(const Eva::EmVector* start, const Eva::EmVector* end, int layer, Eva::EmVector* normal, void* arg5, void* arg6);  // 0x1403b3890
};
static_assert(sizeof(CMapAdaptor) == 0x8, "CMapAdaptor size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
