#pragma once
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packet type 0x0d payload (0x0c bytes). GUESS: field names.
struct SystemChatData {
    SystemChatData() : m_head() {
        m_head.m_type00 = 0x0d;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;  // type 0x0d
    int m_message08;       // system chat message id
};
static_assert(sizeof(SystemChatData) == 0x0c, "observed payload size");

// CPacketSystemChat : NetPacketBase (vtable dat_140f8ce30).
class CPacketSystemChat : public NetPacketBase {
public:
    CPacketSystemChat(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketSystemChat(const SystemChatData* data);
    ~CPacketSystemChat() override;
    static CPacketSystemChat* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeSystemChat : INetworkBroadcast : INetworkEvent (vtable dat_140f8cd58),
// plus Singleton<NeSystemChat> at +0x40 (vtable dat_140f8cdd0 in the
// constructor; instance dat_141581738). Shows a fixed system chat message
// (stamp) of one player on the other machines.
class NeSystemChat : public INetworkBroadcast, public XG::Singleton<NeSystemChat> {
public:
    NeSystemChat();  // 0x14020bf90
    ~NeSystemChat() override {}

    // 0x14020c1d0, also the folded vf01 of NeMasterChange and NeStageBreak;
    // inlined into the constructor.
    void vf01() override {
        INetworkBroadcast::vf01();
        std::vector<SystemChatData> empty;
        m_queue48.swap(empty);
    }
    void vf04(Job::HandlePrefix* job) override;  // 0x14020c300
    int vf06(NetPacketBase* packet) override;    // 0x14020c170
    int GetPacketType() override;                // 0x14020c160

    void Request(int message);  // 0x14020c270 (GUESS: name)

private:
    std::vector<SystemChatData> m_queue48;  // +0x48
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
