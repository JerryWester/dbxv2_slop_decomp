#pragma once
#include <cstring>
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packet type 0x13 payload (0x10 bytes). GUESS: field names.
struct SystemResultData {
    SystemResultData() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x13;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;  // type 0x13
    short m_result08;
    short m_unknown0a;
    float m_value0c;
};
static_assert(sizeof(SystemResultData) == 0x10, "observed payload size");

// Packet type 0x15 payload (0x10 bytes). GUESS: field names.
struct SystemResultEvaluateData {
    SystemResultEvaluateData() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x15;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;  // type 0x15
    int m_unknown08;
    int m_evaluate0c;
};
static_assert(sizeof(SystemResultEvaluateData) == 0x10, "observed payload size");

// CPacketSystemResult : NetPacketBase (vtable dat_140f92b80).
class CPacketSystemResult : public NetPacketBase {
public:
    CPacketSystemResult(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketSystemResult(const SystemResultData* data);
    ~CPacketSystemResult() override;
    static CPacketSystemResult* Create(const void* data, int size);
};

// CPacketSystemResultEvaluate : NetPacketBase (vtable dat_140f92af8).
class CPacketSystemResultEvaluate : public NetPacketBase {
public:
    CPacketSystemResultEvaluate(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketSystemResultEvaluate(const SystemResultEvaluateData* data);
    ~CPacketSystemResultEvaluate() override;
    static CPacketSystemResultEvaluate* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeSystemResult : INetworkBroadcast : INetworkEvent (vtable dat_140f928e8),
// plus Singleton<NeSystemResult> at +0x40 (vtable dat_140f92960 in the
// constructor; instance dat_141581a90). A machine's battle result is queued
// and sent to the other slots on the next update.
class NeSystemResult : public INetworkBroadcast, public XG::Singleton<NeSystemResult> {
public:
    NeSystemResult();
    ~NeSystemResult() override {}

    // 0x140222b60: the ICF copy NeSystemResultEvaluate shares.
    void vf01() override {
        INetworkBroadcast::vf01();
        std::vector<Entry> empty;
        m_queue48.swap(empty);
    }
    void vf04(Job::HandlePrefix* job) override;  // 0x140222cd0
    int vf06(NetPacketBase* packet) override;    // 0x140222af0
    int GetPacketType() override;                // 0x140222ae0

    void Request(short result, float value);  // 0x140222c00 (GUESS: names)

private:
    struct Entry {
        int m_target00;  // session slot, -1 for all
        SystemResultData m_data04;
    };

    // GUESS: an inlined helper. Written directly in Request, the two unlocks
    // would be merged (see NeAreaLock).
    void Queue(int target, const SystemResultData& data) {
        MonitorLock lock(m_monitor08);
        if (!g_14157f0b0->IsConnected()) {
            return;
        }
        Entry entry;
        entry.m_target00 = target;
        entry.m_data04 = data;
        m_queue48.push_back(entry);
    }

    std::vector<Entry> m_queue48;  // +0x48
};

// NeSystemResultEvaluate : INetworkBroadcast : INetworkEvent (vtable
// dat_140f92a20), plus Singleton<NeSystemResultEvaluate> at +0x40 (vtable
// dat_140f92a98 in the constructor; instance dat_141581a80). Same queue as
// NeSystemResult for the evaluation value.
class NeSystemResultEvaluate : public INetworkBroadcast,
                               public XG::Singleton<NeSystemResultEvaluate> {
public:
    NeSystemResultEvaluate();
    ~NeSystemResultEvaluate() override {}

    // ICF body 0x140222b60 (inlined into the constructor).
    void vf01() override {
        INetworkBroadcast::vf01();
        std::vector<Entry> empty;
        m_queue48.swap(empty);
    }
    void vf04(Job::HandlePrefix* job) override;  // 0x1402230e0
    int vf06(NetPacketBase* packet) override;    // 0x140223000
    int GetPacketType() override;                // 0x140222ff0

    // Unlike NeSystemResult::Request it does not take the monitor.
    void Request(int evaluate);  // 0x140223060 (GUESS: names)

private:
    struct Entry {
        int m_target00;  // session slot, -1 for all
        SystemResultEvaluateData m_data04;
    };

    std::vector<Entry> m_queue48;  // +0x48
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
