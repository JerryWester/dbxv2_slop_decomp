#pragma once
#include <cstring>
#include <unordered_map>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packet type 0x14 payload (0x18 bytes). GUESS: field names.
struct SystemResultScoreData {
    SystemResultScoreData() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x14;
    }

    NetPacketHead m_head;  // type 0x14
    long long m_score08;
    int m_value10;  // unidentified; GetValue returns it
    int m_unknown14;
};
static_assert(sizeof(SystemResultScoreData) == 0x18, "observed payload size");

// CPacketSystemResultScore : NetPacketBase (vtable dat_140f92d20). Unlike the
// sibling packets every user inlines the destructor.
class CPacketSystemResultScore : public NetPacketBase {
public:
    CPacketSystemResultScore(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketSystemResultScore(const SystemResultScoreData* data);
    ~CPacketSystemResultScore() override {}
    static CPacketSystemResultScore* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeSystemResultScore : INetworkBroadcast : INetworkEvent (vtable
// dat_140f92d68, 15 slots), plus Singleton<NeSystemResultScore> at +0x40
// (vtable dat_140f92de8 in the constructor; instance dat_141581a88). Collects
// the result score of every session slot until all of them have arrived.
class NeSystemResultScore : public INetworkBroadcast, public XG::Singleton<NeSystemResultScore> {
public:
    NeSystemResultScore();
    ~NeSystemResultScore() override {}

    void vf01() override {  // 0x140223b90
        INetworkBroadcast::vf01();
        m_scores48.clear();
        m_complete88 = 0;
    }
    void vf04(Job::HandlePrefix* job) override {}  // ICF empty 0x14001f580
    int vf06(NetPacketBase* packet) override;      // 0x140223a20
    int GetPacketType() override;                  // 0x140223900
    // Slot 14, introduced here. Callers reach it without the vtable, hence
    // final. Keeps the first score of each slot.
    virtual int Store(const SystemResultScoreData* data) final;  // 0x140223a80

    long long GetScore(char session);  // 0x140223910: -1 when missing
    int GetValue(char session);        // 0x1402239a0: 0 when missing
    void Request(int value, long long score);  // 0x140223c10 (GUESS: names)
    void Resend();                             // 0x140223cd0
    int UpdateComplete();                      // 0x140223e20

private:
    struct Score {
        long long m_score00;
        int m_value08;
    };

    // GUESS: an inlined helper. An outdated packet gives a null payload,
    // which Store does not check.
    const SystemResultScoreData* Receive(NetPacketBase* packet) {
        if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
            return nullptr;
        }
        return static_cast<const SystemResultScoreData*>(packet->GetData());
    }

    std::unordered_map<char, Score> m_scores48;  // +0x48, by session slot
    int m_complete88;  // every active slot has a score
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
