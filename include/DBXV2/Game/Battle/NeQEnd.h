#pragma once
#include <cstring>
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// State of one client's own player at the end of a quest. The receiver
// (sub_1408102b0) expands the values at +0x02..+0x0d from half floats and
// stores each one, the two counts and the last value with the player's
// result. GUESS: names.
struct QuestEndClientState {
    QuestEndClientState();  // 0x14080a860: player -1, the rest 0

    short m_player00;            // battle slot, negative for none
    unsigned short m_half02;
    unsigned short m_half04;
    unsigned short m_half06;
    unsigned short m_half08;
    unsigned short m_half0a;
    unsigned short m_half0c;
    int m_count10;
    int m_count14;
    unsigned short m_value18;
};
static_assert(sizeof(QuestEndClientState) == 0x1c, "copied by sub_140806e90");

// State of the host's four players and the quest time at the end of a quest;
// the receiver (sub_1408105a0) handles the values like those above. GUESS:
// names.
struct QuestEndHostState {
    enum { kPlayerCount = 4 };

    QuestEndHostState();  // 0x14080a880: players -1, the rest 0

    float m_time00;
    signed char m_players04[kPlayerCount];  // battle slots, negative for none
    unsigned short m_half08[kPlayerCount];
    unsigned short m_half10[kPlayerCount];
    unsigned short m_half18[kPlayerCount];
    unsigned short m_half20[kPlayerCount];
    unsigned short m_half28[kPlayerCount];
    unsigned short m_half30[kPlayerCount];
    unsigned short m_value38[kPlayerCount];
};
static_assert(sizeof(QuestEndHostState) == 0x40, "copied by sub_140806f30");

// Payload of packet type 0x41, subtype 0x42, 0x20 bytes: the fields of
// QuestEndClientState in another order.
struct QEndClientData {
    QEndClientData() {
        m_head.m_unknown03 = 0;
        m_head.m_sequence04 = 0;
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x41;
        m_head.m_unknown01 = 0x42;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;  // type 0x41, subtype 0x42
    short m_player08;
    unsigned short m_half0a;
    unsigned short m_half0c;
    unsigned short m_half0e;
    unsigned short m_half10;
    unsigned short m_half12;
    unsigned short m_half14;
    unsigned short m_value16;
    int m_count18;
    int m_count1c;
};
static_assert(sizeof(QEndClientData) == 0x20, "observed payload size");

// Payload of packet type 0x41, subtype 0x43, 0x48 bytes.
struct QEndHostData {
    enum { kPlayerCount = QuestEndHostState::kPlayerCount };

    QEndHostData() {
        std::fill_n(reinterpret_cast<unsigned char*>(&m_head) + offsetof(NetPacketHead, m_unknown03),
                    sizeof(NetPacketHead) - offsetof(NetPacketHead, m_unknown03), 0);
        m_head.m_type00 = 0x41;
        m_head.m_unknown01 = 0x43;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;  // type 0x41, subtype 0x43
    float m_time08;
    signed char m_players0c[kPlayerCount];
    unsigned short m_half10[kPlayerCount];
    unsigned short m_half18[kPlayerCount];
    unsigned short m_half20[kPlayerCount];
    unsigned short m_half28[kPlayerCount];
    unsigned short m_half30[kPlayerCount];
    unsigned short m_half38[kPlayerCount];
    unsigned short m_value40[kPlayerCount];
};
static_assert(sizeof(QEndHostData) == 0x48, "observed payload size");

// CPacketQEndClient : NetPacketBase (vtable dat_140f92098, type 0x41/0x42).
class CPacketQEndClient : public NetPacketBase {
public:
    CPacketQEndClient(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketQEndClient(const QEndClientData* data);
    ~CPacketQEndClient() override;
    static CPacketQEndClient* Create(const void* data, int size);
};

// CPacketQEndHost : NetPacketBase (vtable dat_140f920d0, type 0x41/0x43).
class CPacketQEndHost : public NetPacketBase {
public:
    CPacketQEndHost(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketQEndHost(const QEndHostData* data);
    ~CPacketQEndHost() override;
    static CPacketQEndHost* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeQEnd : INetworkBroadcast : INetworkEvent (vtable dat_140f92528), plus
// Singleton<NeQEnd> at +0x40 (vtable dat_140f925a0 in the constructor;
// instance dat_141581a30). Exchanges the players' state at the end of a
// quest.
class NeQEnd : public INetworkBroadcast, public XG::Singleton<NeQEnd> {
public:
    struct ClientEntry {
        QEndClientData m_data00;
        int m_flag20;  // last argument of Send
    };
    struct HostEntry {
        QEndHostData m_data00;
        int m_flag48;  // last argument of Send
    };

    NeQEnd();
    ~NeQEnd() override {}

    // 0x1402215b0 (inlined into the constructor).
    void vf01() override {
        INetworkBroadcast::vf01();
        {
            std::vector<ClientEntry> clients;
            m_clients48.swap(clients);
        }
        {
            std::vector<HostEntry> hosts;
            m_hosts60.swap(hosts);
        }
    }
    void vf04(Job::HandlePrefix* job) override;  // 0x1402219c0
    int vf06(NetPacketBase* packet) override;    // 0x140221340
    int GetPacketType() override;                // 0x140221330
    int vf10() override;                         // ICF ret_1_14001FA10

    // Queue the state of a client's player or of the host's players (GUESS:
    // names).
    void RequestClient(const QuestEndClientState& state, int flag);  // 0x1402216c0
    void RequestHost(const QuestEndHostState& state, int flag);      // 0x1402217d0

private:
    // GUESS: inlined helpers. Each sends its own copy of the payload.
    void SendClient(const QEndClientData& client, int flag) {
        QEndClientData data = client;
        data.m_head.SetSession(g_14157f0b0->m_session50);
        data.m_head.m_sequence04 = NextSequence();
        CPacketQEndClient packet(&data);
        g_14157f0b0->Send(&packet, 8, flag);
    }
    void SendHost(const QEndHostData& host, int flag) {
        QEndHostData data = host;
        data.m_head.SetSession(g_14157f0b0->m_session50);
        data.m_head.m_sequence04 = NextSequence();
        CPacketQEndHost packet(&data);
        g_14157f0b0->Send(&packet, 8, flag);
    }

    std::vector<ClientEntry> m_clients48;  // +0x48
    std::vector<HostEntry> m_hosts60;      // +0x60
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
