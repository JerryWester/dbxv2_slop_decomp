#include "Game/Battle/NeTTLEmotion.h"

namespace XG {
namespace Game {
namespace Battle {

// GUESS: name. Battle system (dat_1415681c0).
struct TTLEmotionBattleSystem {
    int Func140156360();
};
extern TTLEmotionBattleSystem* g_1415681c0;

// GUESS: arguments. The third one is 1 for a received emotion.
void Func14089ea50(int kind, int emotion, int received);

NeTTLEmotion::NeTTLEmotion() {
    vf01();
}

int NeTTLEmotion::GetPacketType() {
    return 0x5a;
}

int NeTTLEmotion::vf10() {
    return 1;
}

// Plays the sender's emotion.
int NeTTLEmotion::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const TTLEmotionData* data = static_cast<const TTLEmotionData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    if (!m_enabled60) {
        return 0;
    }
    Func14089ea50(6, data->m_body08.m_emotion04, 1);
    return 1;
}

// Queues this machine's emotion.
void NeTTLEmotion::Request(int emotion) {
    if (g_14157f0b0->IsConnected() && g_1415681c0->Func140156360() && m_enabled60) {
        TTLEmotionData data;
        data.m_body08.m_session00 = static_cast<char>(NeNetworkManager::GetOwnSession());
        data.m_body08.m_emotion04 = emotion;
        m_queue48.push_back(data);
    }
}

// Sends and empties the queue. Unlike the sibling events it stamps neither
// the session slot nor a sequence number.
void NeTTLEmotion::vf04(Job::HandlePrefix* job) {
    for (unsigned int i = 0; i < m_queue48.size(); ++i) {
        TTLEmotionData data = m_queue48[i];
        CPacketTTLEmotion packet(&data);
        g_14157f0b0->Send(&packet, 3, 0);
    }
    m_queue48.clear();
}

CPacketTTLEmotion::CPacketTTLEmotion(const TTLEmotionData* data)
    : NetPacketBase(data, sizeof(TTLEmotionData)) {
}

// Out of line: vf04 calls 0x140898200. PARTIAL: the retail deleting
// destructor 0x140898210 inlines it (see CPacketGbbBattleStats).
CPacketTTLEmotion::~CPacketTTLEmotion() {
}

CPacketTTLEmotion* CPacketTTLEmotion::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketTTLEmotion(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
