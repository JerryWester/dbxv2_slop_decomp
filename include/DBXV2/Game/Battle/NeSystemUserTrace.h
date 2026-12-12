#pragma once
#include <cstring>
#include <map>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Payload of packet type 0x6a, 0x18 bytes. GUESS: field names. Both values
// come from the sender's save data.
struct SystemUserTraceData {
    SystemUserTraceData() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x6a;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;
    unsigned long long m_value08;
    unsigned long long m_value10;
};
static_assert(sizeof(SystemUserTraceData) == 0x18, "observed payload size");

// CPacketSystemUserTrace : NetPacketBase (vtable dat_140f939a8, type 0x6a).
class CPacketSystemUserTrace : public NetPacketBase {
public:
    CPacketSystemUserTrace(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketSystemUserTrace(const SystemUserTraceData* data);
    ~CPacketSystemUserTrace() override {}
    static CPacketSystemUserTrace* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeSystemUserTrace : INetworkBroadcast : INetworkEvent (vtable dat_140f939f0),
// plus Singleton<NeSystemUserTrace> at +0x40 (vtable dat_140f93a68 in the
// constructor; instance dat_1415819c0). Every player sends two values of its
// save data once, and keeps those of the others.
class NeSystemUserTrace : public INetworkBroadcast, public XG::Singleton<NeSystemUserTrace> {
public:
    enum { kSessionCount = 6 };

    NeSystemUserTrace();
    ~NeSystemUserTrace() override {}

    void vf01() override {  // 0x140227dd0 (inlined into the constructor)
        INetworkBroadcast::vf01();
        m_traces48.clear();
        m_complete58 = 0;
        m_state5c = 0;
    }
    void vf04(Job::HandlePrefix* job) override {}  // ICF empty 0x14001f580
    int vf06(NetPacketBase* packet) override;    // 0x140227cc0
    int GetPacketType() override;                // 0x140227c70

    // GUESS: names. The values of a session slot, all ones when the slot is out
    // of range. Nothing calls the second function, so the shipped image has no
    // copy of it; it is inferred from the stored value that nothing reads and
    // from the map's operator[], which a single use would have inlined.
    unsigned long long GetFirst(signed char session);  // 0x140227c80
    unsigned long long GetSecond(signed char session);
    // Sends the own values, then waits for those of all other players.
    void Update();  // 0x140227e00

private:
    // GUESS: an inlined helper. Its result is used without a null check.
    const SystemUserTraceData* Accept(NetPacketBase* packet) {
        if (!SetReceivedSequence(
                static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
            return nullptr;
        }
        return static_cast<const SystemUserTraceData*>(packet->GetData());
    }

    // GUESS: an inlined helper; the packet is gone before Update's next store.
    void Send(unsigned long long value08, unsigned long long value10) {
        SystemUserTraceData data;
        data.m_head.SetSession(g_14157f0b0->m_session50);
        data.m_head.m_sequence04 = NextSequence();
        data.m_value08 = value08;
        data.m_value10 = value10;
        CPacketSystemUserTrace packet(&data);
        g_14157f0b0->Send(&packet, 3, 1);
    }

    struct Trace {
        unsigned long long m_value00;
        unsigned long long m_value08;
    };

    std::map<signed char, Trace> m_traces48;  // +0x48, by session slot
    int m_complete58;  // 1 when every other player's values have arrived
    int m_state5c;     // 0: not sent, 1: waiting, 2: finished
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
