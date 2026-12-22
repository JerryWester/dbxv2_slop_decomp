#pragma once
#include "Game/Lobby/CameraManager.h"

namespace XG {
namespace Game {
namespace Lobby {

// XG::Game::Lobby::CMapAdaptor, vtable 0x1410824b8. Only what the lobby
// characters use is declared here.
class CMapAdaptor : public CSingleton<CMapAdaptor> {
public:
    CMapAdaptor();  // 0x1403b2740
    int sub_1403b2b70();  // 0x1403b2b70 GUESS: the id of the current map
    // GUESS: name. Whether the line from start to end hits the map.
    int CastRay(const Eva::EmVector* start, const Eva::EmVector* end, int layer, Eva::EmVector* normal, void* arg5, void* arg6);  // 0x1403b3890
};
static_assert(sizeof(CMapAdaptor) == 0x8, "CMapAdaptor size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
