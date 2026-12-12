#pragma once
#include <cstring>
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packet type 0x5a payload (0x10 bytes). GUESS: field names.
struct TTLEmotionData {
    // The body is cleared separately, after the head is filled.
    struct Body {
        char m_session00;  // own session slot of the sender
        unsigned char m_unknown01[3];
        int m_emotion04;
    };

    TTLEmotionData() : m_head() {
        m_head.m_type00 = 0x5a;
        m_head.m_session02 = -1;
        std::memset(&m_body08, 0, sizeof(m_body08));
    }

    NetPacketHead m_head;  // type 0x5a
    Body m_body08;
};
static_assert(sizeof(TTLEmotionData) == 0x10, "observed payload size");

// CPacketTTLEmotion : NetPacketBase (vtable dat_14111f570).
class CPacketTTLEmotion : public NetPacketBase {
public:
    CPacketTTLEmotion(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketTTLEmotion(const TTLEmotionData* data);
    ~CPacketTTLEmotion() override;
    static CPacketTTLEmotion* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeTTLEmotion : INetworkBroadcast : INetworkEvent (vtable dat_14111f498),
// plus Singleton<NeTTLEmotion> at +0x40 (vtable dat_14111f510 in the
// constructor; instance dat_1415819b0). Sends a player's emotion in the
// figure battle (TTL) mode to the other machines.
class NeTTLEmotion : public INetworkBroadcast, public XG::Singleton<NeTTLEmotion> {
public:
    NeTTLEmotion();
    ~NeTTLEmotion() override {}

    void vf01() override {  // 0x140897ff0
        INetworkBroadcast::vf01();
        std::vector<TTLEmotionData> empty;
        m_queue48.swap(empty);
        m_enabled60 = 0;
    }
    void vf04(Job::HandlePrefix* job) override;  // 0x140898110
    int vf06(NetPacketBase* packet) override;    // 0x140897f80
    int GetPacketType() override;                // 0x140897f70
    int vf10() override;                         // ICF ret_1_14001FA10

    void Request(int emotion);  // 0x140898070 (GUESS: name)

private:
    std::vector<TTLEmotionData> m_queue48;  // +0x48
    int m_enabled60;  // GUESS: name. Zero ignores requests and packets.
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
