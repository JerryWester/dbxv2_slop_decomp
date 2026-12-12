#pragma once
#include "XG/Singleton.h"
#include "Game/Battle/CPacketUltComb.h"

namespace XG {
namespace Game {
namespace Battle {

extern NeNetworkManager* g_14157f0b0;

// NeUltCombStandby : INetworkBroadcast : INetworkEvent (vtable dat_140f94708),
// plus Singleton<NeUltCombStandby> at +0x40 (vtable dat_140f94780 in the
// constructor; instance dat_141581a40). The host picks which player may start
// an ultimate combination and refuses the others.
class NeUltCombStandby : public INetworkBroadcast, public XG::Singleton<NeUltCombStandby> {
public:
    enum { kPlayerCount = 14 };

    NeUltCombStandby();
    ~NeUltCombStandby() override {}

    // 0x14022bf90 (inlined into the constructor).
    void vf01() override {
        INetworkBroadcast::vf01();
        for (int i = 0; i < kPlayerCount; ++i) {
            m_requests48[i] = UltCombStandbyReqData();
        }
    }
    void vf03(const NeBattlePlayer* player) override;  // 0x14022bf40
    void vf04(Job::HandlePrefix* job) override;        // 0x14022c070
    int vf05(NetPacketBase* packet) override;          // 0x14022bed0
    int vf06(NetPacketBase* packet) override;          // 0x14022be60
    int vf07() override;                               // 0x14022be50: request type
    int GetPacketType() override;                      // 0x14022be40
    int vf09() override;                               // ICF ret_1_14001FA10

private:
    UltCombStandbyReqData m_requests48[kPlayerCount];  // +0x48, latest per slot
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
