#pragma once
#include "XG/Singleton.h"
#include "Game/Battle/CPacketUltComb.h"

namespace XG {
namespace Game {
namespace Battle {

extern NeNetworkManager* g_14157f0b0;

// NeUltCombStandbyResult : INetworkBroadcast : INetworkEvent (vtable
// dat_140f94840), plus Singleton<NeUltCombStandbyResult> at +0x40 (vtable
// dat_140f948b8 in the constructor; instance dat_141580e98). Players report to
// the host, which announces how the standby of an ultimate combination ended.
class NeUltCombStandbyResult : public INetworkBroadcast, public XG::Singleton<NeUltCombStandbyResult> {
public:
    enum { kPlayerCount = 14 };

    NeUltCombStandbyResult();
    ~NeUltCombStandbyResult() override {}

    // 0x14022c5c0 (inlined into the constructor).
    void vf01() override {
        INetworkBroadcast::vf01();
        for (int i = 0; i < kPlayerCount; ++i) {
            m_requests48[i] = UltCombStandbyResultReqData();
        }
        m_pendingb8 = 0;
        m_resultbc = 0;
        m_kindc0 = 0;
        m_valuec4 = 0.0f;
    }
    void vf03(const NeBattlePlayer* player) override;  // 0x14022c5a0
    void vf04(Job::HandlePrefix* job) override;        // 0x14022c660
    int vf05(NetPacketBase* packet) override;          // 0x14022c530
    int vf06(NetPacketBase* packet) override;          // 0x14022c4d0
    int vf07() override;                               // 0x14022c4c0: request type
    int GetPacketType() override;                      // 0x14022c4b0
    int vf09() override;                               // ICF ret_1_14001FA10

    // Announces the result on the next update (GUESS: name).
    void Notify(int result, int kind, float value);  // 0x14022c640

private:
    UltCombStandbyResultReqData m_requests48[kPlayerCount];  // +0x48, latest per slot
    // The announcement waiting to be sent.
    int m_pendingb8;
    int m_resultbc;
    int m_kindc0;     // 0..4
    float m_valuec4;  // 0..900
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
