#pragma once
#include "XG/Singleton.h"
#include "Game/Battle/CPacketUltComb.h"

namespace XG {
namespace Game {
namespace Battle {

extern NeNetworkManager* g_14157f0b0;

// NeUltCombJoin : INetworkBroadcast : INetworkEvent (vtable dat_140f94030),
// plus Singleton<NeUltCombJoin> at +0x40 (vtable dat_140f940a8 in the
// constructor; instance dat_141580ea8). The host collects which players join
// an ultimate combination and announces them.
class NeUltCombJoin : public INetworkBroadcast, public XG::Singleton<NeUltCombJoin> {
public:
    enum { kPlayerCount = 14 };

    NeUltCombJoin();
    ~NeUltCombJoin() override {}

    void vf01() override;                              // 0x14022a0a0
    void vf03(const NeBattlePlayer* player) override;  // 0x14022a060
    void vf04(Job::HandlePrefix* job) override;        // 0x14022a260
    int vf05(NetPacketBase* packet) override;          // 0x140229fe0
    int vf06(NetPacketBase* packet) override;          // 0x140229f90
    int vf07() override;                               // 0x140229f80: request type
    int GetPacketType() override;                      // 0x140229f70
    int vf09() override;                               // ICF ret_1_14001FA10

    // Announces the players on the next update (GUESS: name).
    void Notify(int players);  // 0x14022a240

private:
    // GUESS: name. The announcement waiting to be sent.
    struct Notice {
        int m_pending00;
        int m_players04;
    };

    UltCombJoinReqData m_requests48[kPlayerCount];  // +0x48, latest per slot
    Notice m_notice128;                             // +0x128
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
