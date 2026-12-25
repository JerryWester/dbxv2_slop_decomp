#include "XG/Heap.h"
#include "Game/Lobby/CControlAdaptor.h"
#include "Game/Lobby/LobbyKind.h"

namespace XG {
namespace Game {
namespace Lobby {

CControlAdaptor::CControlAdaptor() {}

void CControlAdaptor::RecreateControl() {
    if (CControl::s_instance != nullptr) {
        delete CControl::s_instance;
        CControl::s_instance = nullptr;
    }
    CControl::s_instance = new (nullptr, -1, nullptr) CControl();
}

void CControlAdaptor::RecreateMatchingControl() {
    if (MatchingLobby::CControl::s_instance != nullptr) {
        delete MatchingLobby::CControl::s_instance;
        MatchingLobby::CControl::s_instance = nullptr;
    }
    MatchingLobby::CControl::s_instance = new (nullptr, -1, nullptr) MatchingLobby::CControl();
}

CControl* CControlAdaptor::GetControl() { return CControl::GetInstance(); }

MatchingLobby::CControl* CControlAdaptor::GetMatchingControl() { return MatchingLobby::CControl::GetInstance(); }

int CControlAdaptor::sub_1403b0f70() {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        return MatchingLobby::CControl::GetInstance()->sub_140449010();
    default:
        return CControl::GetInstance()->GetStep();
    }
}

void CControlAdaptor::sub_1403b1030() {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        MatchingLobby::CControl::GetInstance();
        break;
    default:
        CControl::GetInstance()->m_unk660 = 1;
        break;
    }
}

int CControlAdaptor::sub_1403b1270() {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        return MatchingLobby::CControl::GetInstance()->sub_140449350();
    default:
        return CControl::GetInstance()->sub_1403d55a0();
    }
}

int CControlAdaptor::sub_1403b1400() {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        MatchingLobby::CControl::GetInstance();
        return 0;
    default:
        return CControl::GetInstance()->m_unk65c;
    }
}

int CControlAdaptor::sub_1403b14c0() {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        return MatchingLobby::CControl::GetInstance()->sub_14001f590();
    default:
        return CControl::GetInstance()->sub_1403d5750();
    }
}

void CControlAdaptor::sub_1403b1b30(int arg) {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        MatchingLobby::CControl::GetInstance()->sub_14044ae70(arg);
        break;
    default:
        CControl::GetInstance()->sub_1403d75d0(arg);
        break;
    }
}

int CControlAdaptor::sub_1403b1cc0(int arg) {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        return MatchingLobby::CControl::GetInstance()->sub_140451d20(arg);
    default:
        return CControl::GetInstance()->sub_1403e27d0(arg);
    }
}

void CControlAdaptor::sub_1403b20c0(const std::string& name) {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        MatchingLobby::CControl::GetInstance()->sub_140451dc0(name);
        break;
    default:
        CControl::GetInstance()->sub_1403e2ba0(name);
        break;
    }
}

int CControlAdaptor::sub_1403b2190(int arg) {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        return MatchingLobby::CControl::GetInstance()->sub_1403e2d90(arg);
    default:
        return CControl::GetInstance()->sub_1403e2d90(arg);
    }
}

void CControlAdaptor::sub_1403b24d0(int arg) {
    switch (GetLobbyKind()) {
    case LOBBY_MATCHING:
        MatchingLobby::CControl::GetInstance()->sub_140452060(arg);
        break;
    default:
        CControl::GetInstance()->sub_1403e3990(arg);
        break;
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
