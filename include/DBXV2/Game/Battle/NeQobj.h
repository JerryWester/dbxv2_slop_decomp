#pragma once
#include <cstring>
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Payload of packet type 0x47, 0x0c bytes. GUESS: field names.
struct QobjData {
    // What the sender asks for; the names are from the debug text.
    enum Command {
        kSetState = 0,  // "SET_STATE"
        kCheck = 1,     // "CHECK"
        kTalkOk = 2,    // "TALK_OK"
        kTalkNg = 3,    // "TALK_NG"
        kNpcToMob = 4,  // "NPC2MOB"
    };

    QobjData() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x47;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;
    signed char m_kind08;  // receivers handle only 1
    signed char m_npc09;
    signed char m_value0a;
    signed char m_command0b;
};
static_assert(sizeof(QobjData) == 0x0c, "observed payload size");

// CPacketQobj : NetPacketBase (vtable dat_140f91f38, type 0x47).
class CPacketQobj : public NetPacketBase {
public:
    CPacketQobj(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketQobj(const QobjData* data);
    ~CPacketQobj() override;
    static CPacketQobj* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeQobj : INetworkBroadcast : INetworkEvent (vtable dat_140f91e10), plus
// Singleton<NeQobj> at +0x40 (vtable dat_140f91e88 in the constructor; instance
// dat_141581a00). Keeps the quest characters that players can talk to in step.
class NeQobj : public INetworkBroadcast, public XG::Singleton<NeQobj> {
public:
    NeQobj();
    ~NeQobj() override {}

    // ICF 0x140203ac0 (inlined into the constructor).
    void vf01() override {
        INetworkBroadcast::vf01();
        std::vector<Entry> empty;
        m_queue48.swap(empty);
    }
    void vf04(Job::HandlePrefix* job) override;  // 0x140220190
    int vf06(NetPacketBase* packet) override;    // 0x14021ff50
    int GetPacketType() override;                // 0x14021ff40

    // GUESS: names. Queue a command for all sessions or for one.
    void Request(int kind, int npc, int value, int command);                // 0x14021ffd0
    void RequestTo(int session, int kind, int npc, int value, int command);  // 0x140220140

private:
    struct Entry {
        int m_target00;  // session slot, -1 for all
        QobjData m_data04;
    };

    void Queue(int target, const QobjData& data);  // 0x140220020 (GUESS: name)

    // GUESS: inlined helpers. Each sends its own copy of the payload.
    void SendToAll(const QobjData& request) {
        QobjData data = request;
        data.m_head.SetSession(g_14157f0b0->m_session50);
        data.m_head.m_sequence04 = NextSequence();
        CPacketQobj packet(&data);
        g_14157f0b0->Send(&packet, 3, 1);
    }
    void SendToOne(int target, const QobjData& request) {
        QobjData data = request;
        data.m_head.SetSession(g_14157f0b0->m_session50);
        data.m_head.m_sequence04 = NextSequence();
        CPacketQobj packet(&data);
        g_14157f0b0->SendTo(&packet, target, 1);
    }

    std::vector<Entry> m_queue48;  // +0x48
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
