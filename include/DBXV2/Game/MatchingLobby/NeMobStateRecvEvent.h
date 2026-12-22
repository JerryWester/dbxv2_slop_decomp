#pragma once
#include "XG/Singleton.h"
#include "Game/Lobby/LobbyCharaEntry.h"
#include "Game/MatchingLobby/INetworkEvent.h"

namespace XG {
namespace Game {
namespace MatchingLobby {

// RTTI: NeMobStateRecvEvent : INetworkEvent, Singleton<NeMobStateRecvEvent>
// (vtable 0x141099cd0, instance dat_14158b378).
class NeMobStateRecvEvent : public INetworkEvent, public XG::Singleton<NeMobStateRecvEvent> {
public:
    // GUESS: name. Queues the entry for one session.
    void RequestTo(const Lobby::LobbyCharaEntry* entry, int target, int value);  // 0x140465800
};

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
