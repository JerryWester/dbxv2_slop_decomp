#include "Game/Battle/NeTTLHeartBeat.h"
#include "Game/Common/FrameTiming.h"

namespace XG {
namespace Game {
namespace Battle {

NeTTLHeartBeat::NeTTLHeartBeat() {
    vf01();
}

int NeTTLHeartBeat::GetPacketType() {
    return 0x5c;
}

int NeTTLHeartBeat::vf07() {
    return 0x5b;
}

// An answer arrived: restarts the count.
int NeTTLHeartBeat::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    if (packet->GetData() == nullptr) {
        return 0;
    }
    m_elapsed78 = 0;
    return 1;
}

// Queues the answer to a request.
int NeTTLHeartBeat::vf05(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const TTLHeartBeatReqData* request =
        static_cast<const TTLHeartBeatReqData*>(packet->GetData());
    if (request == nullptr) {
        return 0;
    }
    TTLHeartBeatNtcData data;
    data.m_body08.m_session00 = static_cast<char>(NeNetworkManager::GetOwnSession());
    data.m_body08.m_requester01 = request->m_session08;
    m_notices60.push_back(data);
    return 1;
}

void NeTTLHeartBeat::vf01() {
    INetworkBroadcast::vf01();
    std::vector<TTLHeartBeatReqData> requests;
    m_requests48.swap(requests);
    std::vector<TTLHeartBeatNtcData> notices;
    m_notices60.swap(notices);
    m_elapsed78 = 0;
    m_limit7c = static_cast<int>(Common::GetRenderFrameRate() * 60.0f);
    SetUnknown38(1);
}

// Asks every 100 frames until the limit, then sends both queues.
void NeTTLHeartBeat::vf04(Job::HandlePrefix* job) {
    NeNetworkManager* network = g_14157f0b0;
    ++m_elapsed78;
    if (m_elapsed78 < m_limit7c) {
        if (m_elapsed78 % 100 == 0) {
            QueueRequest();
        }
    } else {
        network->Func1401fdb70();
    }
    SendRequests();
    SendNotices();
}

CPacketTTLHeartBeatNtc::CPacketTTLHeartBeatNtc(const TTLHeartBeatNtcData* data)
    : NetPacketBase(data, sizeof(TTLHeartBeatNtcData)) {
}

CPacketTTLHeartBeatReq::CPacketTTLHeartBeatReq(const TTLHeartBeatReqData* data)
    : NetPacketBase(data, sizeof(TTLHeartBeatReqData)) {
}

// Out of line: vf04 calls 0x140899ee0 and 0x140899ef0. PARTIAL: the retail
// deleting destructors 0x140899f00 and 0x140899f50 inline them (see
// CPacketGbbBattleStats).
CPacketTTLHeartBeatNtc::~CPacketTTLHeartBeatNtc() {
}

CPacketTTLHeartBeatReq::~CPacketTTLHeartBeatReq() {
}

CPacketTTLHeartBeatNtc* CPacketTTLHeartBeatNtc::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketTTLHeartBeatNtc(data, size);
}

CPacketTTLHeartBeatReq* CPacketTTLHeartBeatReq::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketTTLHeartBeatReq(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
