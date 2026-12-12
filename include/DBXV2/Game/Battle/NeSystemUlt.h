#pragma once
#include "XG/Singleton.h"
#include "Game/Battle/CPacketSystemUlt.h"

namespace XG {
namespace Game {
namespace Battle {

extern NeNetworkManager* g_14157f0b0;

// NeSystemUlt : INetworkBroadcast : INetworkEvent (vtable dat_140f93b50), plus
// Singleton<NeSystemUlt> at +0x40 (vtable dat_140f93bc8 in the constructor;
// instance dat_141581a48). The host collects requests to start an ultimate
// attack, picks the players it applies to and announces it.
class NeSystemUlt : public INetworkBroadcast, public XG::Singleton<NeSystemUlt> {
public:
    enum { kPlayerCount = 14 };

    NeSystemUlt();
    ~NeSystemUlt() override {}

    void vf01() override;                              // 0x1402286c0
    void vf03(const NeBattlePlayer* player) override;  // 0x140228510
    void vf04(Job::HandlePrefix* job) override;        // 0x140228890
    int vf05(NetPacketBase* packet) override;          // 0x140228430
    int vf06(NetPacketBase* packet) override;          // 0x1402283c0
    int vf07() override;                               // ICF 0x1402283b0: request type
    int GetPacketType() override;                      // ICF 0x1402283a0
    int vf09() override;                               // ICF ret_1_14001FA10

private:
    // The latest request of a slot and the players it applies to.
    struct Entry {
        SystemUltReqData m_request00;
        unsigned int m_players0c;  // bit per battle slot
    };

    Entry m_entries48[kPlayerCount];  // +0x48
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
