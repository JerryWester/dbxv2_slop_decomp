#include "XG/Heap.h"
#include "Game/Lobby/CControl.h"
#include "Game/Lobby/CMap.h"
#include "Game/Lobby/CMapAdaptor.h"
#include "Game/MatchingLobby/CControl.h"

namespace XG {
namespace Game {
namespace Lobby {

namespace {

enum LobbyKind {
    LOBBY_MAIN = 0,
    LOBBY_MATCHING = 1,
};

// The lobby that runs; the matching lobby only counts while the main one has no control.
inline int GetLobbyKind() {
    if (CControl::HasInstance()) {
        return LOBBY_MAIN;
    }
    return MatchingLobby::CControl::HasInstance();
}

}  // namespace

CMapAdaptor::CMapAdaptor() {}

void CMapAdaptor::sub_1403b2790(void* arg) {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        MatchingLobby::CMap::GetInstance()->sub_14001f580(arg);
        break;
    default:
        CMap::GetInstance()->sub_14001f580(arg);
        break;
    }
}

Eva::EmVector CMapAdaptor::sub_1403b2910() {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        return MatchingLobby::CMap::GetInstance()->sub_140458a60();
    default:
        return CMap::GetInstance()->sub_1403f6cf0();
    }
}

Eva::EmVector CMapAdaptor::sub_1403b29e0() {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        return MatchingLobby::CMap::GetInstance()->sub_140458a80();
    default:
        return CMap::GetInstance()->sub_1403f6d10();
    }
}

int CMapAdaptor::sub_1403b2ab0(const char* name) {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        return MatchingLobby::CMap::GetInstance()->sub_140458a90(name);
    default:
        return CMap::GetInstance()->sub_1403f6d20(name);
    }
}

int CMapAdaptor::sub_1403b2b70() {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        return MatchingLobby::CMap::GetInstance()->GetMapId();
    default:
        return CMap::GetInstance()->GetMapId();
    }
}

// LobbyMapView is what the characters know of a MapWorld.
LobbyMapView* CMapAdaptor::sub_1403b2c30() {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        return reinterpret_cast<LobbyMapView*>(MatchingLobby::CMap::GetInstance()->GetMap());
    default:
        return reinterpret_cast<LobbyMapView*>(CMap::GetInstance()->GetMap());
    }
}

int CMapAdaptor::GetMapNumber() {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        return MatchingLobby::CMap::GetInstance()->GetMapNumber();
    default:
        return CMap::GetInstance()->GetMapNumber();
    }
}

int CMapAdaptor::GetUnk370() {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        return MatchingLobby::CMap::GetInstance()->sub_140458c40();
    default:
        return CMap::GetInstance()->GetUnk370();
    }
}

MapWorld* CMapAdaptor::GetLayer(int id) {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        return MatchingLobby::CMap::GetInstance()->GetLayer(id);
    default:
        return CMap::GetInstance()->GetLayer(id);
    }
}

MatchingLobby::CMap* CMapAdaptor::GetMatchingMap() { return MatchingLobby::CMap::GetInstance(); }

void* CMapAdaptor::GetUnk3b0() {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        return MatchingLobby::CMap::GetInstance()->sub_140458c80();
    default:
        return CMap::GetInstance()->GetUnk3b0();
    }
}

int CMapAdaptor::GetPlace(const int& id, const char* name, Eva::EmVector* position, float* angle, int use_id) {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        return MatchingLobby::CMap::GetInstance()->GetPlace(id, name, position, angle, use_id);
    default:
        return CMap::GetInstance()->GetPlace(id, name, position, angle, use_id);
    }
}

int CMapAdaptor::sub_1403b3240(int arg) {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        return MatchingLobby::CMap::GetInstance()->sub_140458f80(arg);
    default:
        return CMap::GetInstance()->sub_1403f72e0(arg);
    }
}

int CMapAdaptor::sub_1403b3300(void* arg1, void* arg2) {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        return MatchingLobby::CMap::GetInstance()->sub_140458fb0(arg1, arg2);
    default:
        return CMap::GetInstance()->sub_1403f7310(arg1, arg2);
    }
}

int CMapAdaptor::sub_1403b33e0(int arg) {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        return MatchingLobby::CMap::GetInstance()->sub_14001fa10(arg);
    default:
        return CMap::GetInstance()->sub_1403f7690(arg);
    }
}

int CMapAdaptor::sub_1403b34a0(int arg) {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        return MatchingLobby::CMap::GetInstance()->sub_14001fa10(arg);
    default:
        return CMap::GetInstance()->sub_1403f76b0(arg);
    }
}

int CMapAdaptor::sub_1403b3560(const char* name) {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        return MatchingLobby::CMap::GetInstance()->sub_140459350(name);
    default:
        return CMap::GetInstance()->sub_1403f7820(name);
    }
}

int CMapAdaptor::IsOutdoor(int id) {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        return MatchingLobby::CMap::GetInstance()->IsOutdoor(id);
    default:
        return CMap::GetInstance()->IsOutdoor(id);
    }
}

int CMapAdaptor::sub_1403b36e0(int arg1, int arg2) {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        MatchingLobby::CMap::GetInstance();
        return 1;
    default:
        return CMap::GetInstance()->sub_1403f7a00(arg1, arg2);
    }
}

int CMapAdaptor::sub_1403b37d0() {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        return MatchingLobby::CMap::GetInstance()->IsReady();
    default:
        return CMap::GetInstance()->IsReady();
    }
}

int CMapAdaptor::CastRay(const Eva::EmVector* start, const Eva::EmVector* end, int layer, Eva::EmVector* normal, void* arg5, void* arg6) {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        return MatchingLobby::CMap::GetInstance()->CastRay(start, end, layer, normal, arg5, arg6);
    default:
        return CMap::GetInstance()->CastRay(start, end, layer, normal, arg5, arg6);
    }
}

void CMapAdaptor::SetUnk470(int value) {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        MatchingLobby::CMap::GetInstance();
        break;
    default:
        CMap::GetInstance()->SetUnk470(value);
        break;
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
