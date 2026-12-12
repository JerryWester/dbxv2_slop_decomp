#pragma once
#include <cstring>
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Value of one client's own player at the start of a quest. The receiver
// (sub_140810920) hands it to that player's object. GUESS: names.
struct QuestStartClientState {
    QuestStartClientState();  // ICF 0x14029f090: zero

    long long m_value00;
};
static_assert(sizeof(QuestStartClientState) == 0x08, "copied by sub_1408070a0");

// Quest state the host starts with. The receiver (sub_1408109c0) hands the
// three groups from +0x08 on to three objects of the quest battle system.
// GUESS: names.
struct QuestStartHostState {
    QuestStartHostState();  // 0x14080a8b0: +0x04 is -1, the rest 0

    int m_value00;
    int m_value04;
    long long m_first08;
    long long m_second10;
    int m_count18;
    int m_flag1c;  // the receiver reads one byte
    long long m_first20;
    long long m_second28;
    int m_count30;
    int m_flag34;  // the receiver reads one byte
    long long m_first38;  // this group is not sent
    long long m_second40;
    int m_count48;
};
static_assert(sizeof(QuestStartHostState) == 0x50, "copied by sub_1408070c0");

// Payload of packet type 0x3e, subtype 0x3f, 0x10 bytes.
struct QStartClientData {
    QStartClientData() {
        m_head.m_unknown03 = 0;
        m_head.m_sequence04 = 0;
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x3e;
        m_head.m_unknown01 = 0x3f;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;  // type 0x3e, subtype 0x3f
    long long m_value08;
};
static_assert(sizeof(QStartClientData) == 0x10, "observed payload size");

// Payload of packet type 0x3e, subtype 0x40, 0x40 bytes: the fields of
// QuestStartHostState up to +0x37.
struct QStartHostData {
    QStartHostData() {
        m_head.m_unknown03 = 0;
        m_head.m_sequence04 = 0;
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x3e;
        m_head.m_unknown01 = 0x40;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;  // type 0x3e, subtype 0x40
    int m_value08;
    int m_value0c;
    long long m_first10;
    long long m_second18;
    int m_count20;
    int m_flag24;
    long long m_first28;
    long long m_second30;
    int m_count38;
    int m_flag3c;
};
static_assert(sizeof(QStartHostData) == 0x40, "observed payload size");

// CPacketQStartClient : NetPacketBase (vtable dat_140f921a8, type 0x3e/0x3f).
class CPacketQStartClient : public NetPacketBase {
public:
    CPacketQStartClient(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketQStartClient(const QStartClientData* data);
    ~CPacketQStartClient() override;
    static CPacketQStartClient* Create(const void* data, int size);
};

// CPacketQStartHost : NetPacketBase (vtable dat_140f921e0, type 0x3e/0x40).
class CPacketQStartHost : public NetPacketBase {
public:
    CPacketQStartHost(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketQStartHost(const QStartHostData* data);
    ~CPacketQStartHost() override;
    static CPacketQStartHost* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeQStart : INetworkBroadcast : INetworkEvent (vtable dat_140f92758), plus
// Singleton<NeQStart> at +0x40 (vtable dat_140f927d0 in the constructor;
// instance dat_141581a38). Exchanges the players' state at the start of a
// quest.
class NeQStart : public INetworkBroadcast, public XG::Singleton<NeQStart> {
public:
    struct ClientEntry {
        QStartClientData m_data00;
        int m_flag10;  // last argument of Send
    };
    struct HostEntry {
        QStartHostData m_data00;
        int m_flag40;  // last argument of Send
    };

    NeQStart();
    ~NeQStart() override {}

    // 0x140222390 (inlined into the constructor).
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
    void vf04(Job::HandlePrefix* job) override;  // 0x140222690
    int vf06(NetPacketBase* packet) override;    // 0x140222210
    int GetPacketType() override;                // 0x140222200

    // Queue the state of a client's player or of the host's players (GUESS:
    // names).
    void RequestClient(const QuestStartClientState& state, int flag);  // 0x1402224b0
    void RequestHost(const QuestStartHostState& state, int flag);      // 0x140222570

private:
    // GUESS: inlined helpers. Each sends its own copy of the payload.
    void SendClient(const QStartClientData& client, int flag) {
        QStartClientData data = client;
        data.m_head.SetSession(g_14157f0b0->m_session50);
        data.m_head.m_sequence04 = NextSequence();
        CPacketQStartClient packet(&data);
        g_14157f0b0->Send(&packet, 8, flag);
    }
    void SendHost(const QStartHostData& host, int flag) {
        QStartHostData data = host;
        data.m_head.SetSession(g_14157f0b0->m_session50);
        data.m_head.m_sequence04 = NextSequence();
        CPacketQStartHost packet(&data);
        g_14157f0b0->Send(&packet, 7, flag);
    }

    std::vector<ClientEntry> m_clients48;  // +0x48
    std::vector<HostEntry> m_hosts60;      // +0x60
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
