#pragma once
#include "XG/RingQueue.h"
#include "XG/Singleton.h"
#include "Game/Battle/CPacketSystemUlt.h"

namespace XG {
namespace Game {
namespace Battle {

extern NeNetworkManager* g_14157f0b0;

// NeSystemTag : INetworkBroadcast : INetworkEvent (vtable dat_140f93ef8), plus
// Singleton<NeSystemTag> at +0x40 (vtable dat_140f93f70 in the constructor;
// instance dat_141580e30). The host collects yes or no answers of the players it
// waits for and announces who agreed; the announcements are queued and handled
// one by one.
class NeSystemTag : public INetworkBroadcast, public XG::Singleton<NeSystemTag> {
public:
    enum { kPlayerCount = 14 };

    NeSystemTag();
    ~NeSystemTag() override {}

    void vf01() override {  // 0x140229820 (inlined into the constructor)
        INetworkBroadcast::vf01();
        m_vote48.Reset(0);
        m_notices108.Clear();
        if (m_notices108.GetCapacity() != m_notices108.kDefaultCapacity) {
            m_notices108.Grow(m_notices108.kDefaultCapacity);
        }
    }
    void vf03(const NeBattlePlayer* player) override;  // 0x1402295f0
    void vf04(Job::HandlePrefix* job) override;        // 0x1402298d0
    int vf05(NetPacketBase* packet) override;          // 0x140229560
    int vf06(NetPacketBase* packet) override;          // 0x140229450
    int vf07() override;                               // 0x140229440: request type
    int GetPacketType() override;                      // 0x140229430
    int vf09() override;                               // ICF ret_1_14001FA10

    // GUESS: name. Host: starts to collect the answers of the players in the
    // mask. The first argument is not used.
    void Begin(int player, unsigned int players);  // 0x140229880

private:
    // The latest answer of a player. The payload is wrapped, here and in Notice:
    // an array of bare payloads is initialized differently from retail.
    struct Reply {
        SystemReplyTagReqData m_request00;
    };

    // A received announcement.
    struct Notice {
        SystemTagNtcData m_data00;
    };

    // GUESS: name. The answers that the host is collecting.
    struct Vote {
        Vote();                         // 0x140229210
        void Reset(int keep_sequence);  // 0x140229ae0

        // By battle slot. Two rows of seven: Reset's loops have that shape
        // (GUESS: one row per team).
        Reply m_replies00[2][kPlayerCount / 2];
        int m_activea8;
        unsigned int m_agreedac;    // bit per battle slot
        unsigned int m_playersb0;   // the players asked
        unsigned int m_answeredb4;
        float m_timeb8;             // since the start
    };

    Vote m_vote48;                       // +0x48
    XG::RingQueue<Notice> m_notices108;  // +0x108
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
