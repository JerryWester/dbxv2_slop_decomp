#pragma once
#include <cstring>
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packet type 0x5b payload (0x0c bytes): request. GUESS: field names. Cleared
// as a whole before the head is filled, unlike the notice.
struct TTLHeartBeatReqData {
    TTLHeartBeatReqData() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x5b;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;  // type 0x5b
    char m_session08;      // own session slot of the sender
    unsigned char m_unknown09[3];
};
static_assert(sizeof(TTLHeartBeatReqData) == 0x0c, "observed payload size");

// Packet type 0x5c payload (0x0c bytes): answer. GUESS: field names.
struct TTLHeartBeatNtcData {
    // The body is cleared separately, after the head is filled.
    struct Body {
        char m_session00;             // own session slot of the sender
        unsigned char m_requester01;  // slot that sent the request
        unsigned char m_unknown02[2];
    };

    TTLHeartBeatNtcData() : m_head() {
        m_head.m_type00 = 0x5c;
        m_head.m_session02 = -1;
        std::memset(&m_body08, 0, sizeof(m_body08));
    }

    NetPacketHead m_head;  // type 0x5c
    Body m_body08;
};
static_assert(sizeof(TTLHeartBeatNtcData) == 0x0c, "observed payload size");

// CPacketTTLHeartBeatReq : NetPacketBase (vtable dat_14111fbf0, type 0x5b).
class CPacketTTLHeartBeatReq : public NetPacketBase {
public:
    CPacketTTLHeartBeatReq(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketTTLHeartBeatReq(const TTLHeartBeatReqData* data);
    ~CPacketTTLHeartBeatReq() override;
    static CPacketTTLHeartBeatReq* Create(const void* data, int size);
};

// CPacketTTLHeartBeatNtc : NetPacketBase (vtable dat_14111fc28, type 0x5c).
class CPacketTTLHeartBeatNtc : public NetPacketBase {
public:
    CPacketTTLHeartBeatNtc(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketTTLHeartBeatNtc(const TTLHeartBeatNtcData* data);
    ~CPacketTTLHeartBeatNtc() override;
    static CPacketTTLHeartBeatNtc* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeTTLHeartBeat : INetworkBroadcast : INetworkEvent (vtable dat_14111fac8),
// plus Singleton<NeTTLHeartBeat> at +0x40 (vtable dat_14111fb40 in the
// constructor; instance dat_1415819a8). Connection check of the figure
// battle (TTL) mode: asks the other machines regularly and reports to the
// network manager when no answer arrives for 60 seconds.
class NeTTLHeartBeat : public INetworkBroadcast, public XG::Singleton<NeTTLHeartBeat> {
public:
    NeTTLHeartBeat();
    ~NeTTLHeartBeat() override {}

    void vf01() override;                        // 0x140899aa0
    void vf04(Job::HandlePrefix* job) override;  // 0x140899c50
    int vf05(NetPacketBase* packet) override;    // 0x1408999e0
    int vf06(NetPacketBase* packet) override;    // 0x140899980
    int vf07() override;                         // 0x140899970: request type
    int GetPacketType() override;                // 0x140899960
    int vf10() override;                         // ICF ret_1_14001FA10

private:
    // GUESS: inlined helpers.
    void QueueRequest() {
        TTLHeartBeatReqData data;
        data.m_session08 = static_cast<char>(NeNetworkManager::GetOwnSession());
        m_requests48.push_back(data);
    }
    void SendRequests() {
        NeNetworkManager* network = g_14157f0b0;
        for (int i = 0; i < m_requests48.size(); ++i) {
            TTLHeartBeatReqData data = m_requests48[i];
            CPacketTTLHeartBeatReq packet(&data);
            network->Send(&packet, 3, 0);
        }
        m_requests48.clear();
    }
    void SendNotices() {
        NeNetworkManager* network = g_14157f0b0;
        for (int i = 0; i < m_notices60.size(); ++i) {
            TTLHeartBeatNtcData data = m_notices60[i];
            CPacketTTLHeartBeatNtc packet(&data);
            network->SendTo(&packet, data.m_body08.m_requester01, 0);
        }
        m_notices60.clear();
    }

    std::vector<TTLHeartBeatReqData> m_requests48;  // +0x48
    std::vector<TTLHeartBeatNtcData> m_notices60;   // +0x60
    int m_elapsed78;  // frames since the last answer
    int m_limit7c;    // 60 seconds in frames
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
