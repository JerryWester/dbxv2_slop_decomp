#pragma once
#include "XG/Heap.h"
#include "Game/MatchingLobby/CMap.h"
#include "Game/MatchingLobby/INetPacket.h"

namespace XG {
namespace Game {
namespace MatchingLobby {

// RTTI: MatchingLobby::NetworkManager : Lobby::CSingleton<NetworkManager>
// (vtable 0x14109ad68, instance dat_14158b2e0, 0x328 bytes).
class NetworkManager : public Lobby::CSingleton<NetworkManager> {
public:
    NetworkManager();            // 0x14046ae80
    virtual ~NetworkManager();

    static NetworkManager* GetInstance() {
        if (s_instance == nullptr) {
            s_instance = XG_NEW NetworkManager();
        }
        return s_instance;
    }

    // GUESS: name. The event senders discard the result.
    int Func46B550();                                       // 0x14046b550
    void Send(INetPacket* packet, int flag, int target);    // 0x14046b3d0

    static NetworkManager* s_instance;

    unsigned char m_unknown08[0x48];
    int m_session50;             // own session slot
    unsigned char m_unknown54[0x2d4];
};
static_assert(sizeof(NetworkManager) == 0x328, "observed allocation size");

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
