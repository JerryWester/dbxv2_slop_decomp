#pragma once
#include "XG/RingQueue.h"
#include "XG/Singleton.h"
#include "Game/Battle/CPacketSystemExclusion.h"

namespace XG { namespace Game { namespace Battle {

// GUESS: nominal callback type/name. Only these two caller-side virtual slots
// are known; concrete callback layout and exception contracts remain open.
class SystemExclusionCallback {
public:
    virtual ~SystemExclusionCallback();
    virtual void Invoke(int kind) = 0;
};

// Native RTTI: direct INetworkEvent, then Singleton at +0x40. The observed
// required prefix is 0x180; remaining helper/API semantics are not recovered.
class NeSystemExclusion : public INetworkEvent, public XG::Singleton<NeSystemExclusion> {
public:
    NeSystemExclusion();
    ~NeSystemExclusion() override {}
    void vf01() override;
    void vf03(const NeBattlePlayer* player) override;
    void vf04(Job::HandlePrefix* job) override;
    int vf05(NetPacketBase* packet) override;
    int vf06(NetPacketBase* packet) override;
    // Existing folded providers, deliberately declared without duplicate bodies.
    int vf07() override;
    int GetPacketType() override;
    int vf09() override;
    int vf10() override;

    struct QueuedRequest {
        SystemExclusionData m_data00;
    };
    struct PendingEntry {
        PendingEntry() : m_kind00(0), m_session04(-1) {}
        unsigned int m_kind00;
        int m_session04;
    };
    struct CallbackEntry {
        SystemExclusionCallback* m_callback00;
        int m_kind08;
        int m_session0c;
    };

    // GUESS: names/access. Reuses the existing monitor-owned ring layout.
    XG::Monitor m_monitor48;
    XG::RingQueue<QueuedRequest> m_requests70;
    XG::RingQueue<PendingEntry> m_pendingB8;
    XG::RingQueue<CallbackEntry> m_callbacks100;
    unsigned int m_serials148[14];
};

}}}
