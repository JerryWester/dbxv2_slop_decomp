#pragma once
#include "XG/Singleton.h"
#include "Game/Battle/CPacketUltComb.h"

namespace XG {
namespace Game {
namespace Battle {

extern NeNetworkManager* g_14157f0b0;

// NeUltCombResult : INetworkBroadcast : INetworkEvent (vtable dat_140f945d0),
// plus Singleton<NeUltCombResult> at +0x40 (vtable dat_140f94648 in the
// constructor; instance dat_141580ea0). The host collects each player's result
// of an ultimate combination and announces them all.
class NeUltCombResult : public INetworkBroadcast, public XG::Singleton<NeUltCombResult> {
public:
    enum { kPlayerCount = 14 };

    NeUltCombResult();
    ~NeUltCombResult() override {}

    void vf01() override;                              // 0x14022b550
    void vf03(const NeBattlePlayer* player) override;  // 0x14022b510
    void vf04(Job::HandlePrefix* job) override;        // 0x14022b7e0
    int vf05(NetPacketBase* packet) override;          // 0x14022b480
    int vf06(NetPacketBase* packet) override;          // 0x14022b400
    int vf07() override;                               // 0x14022b3e0: request type
    int GetPacketType() override;                      // 0x14022b3d0
    int vf09() override;                               // ICF ret_1_14001FA10

    int vf12(int value) override;                      // 0x14022b3f0

    // Announces the results on the next update (GUESS: name).
    void Notify(int result, const unsigned char* players);  // 0x14022b730

private:
    // The latest result of a player. The payload is wrapped: an array of bare
    // payloads is initialized differently from retail (see NeSystemTag).
    struct Reply {
        UltCombResultReqData m_request00;
    };

    Reply m_requests48[kPlayerCount];  // +0x48, latest per slot
    // The announcement waiting to be sent.
    int m_pendingf0;
    int m_resultf4;
    unsigned char m_playersf8[kPlayerCount];
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
