#pragma once
#include <cstring>
#include <map>
#include "Game/Battle/CPacketDbAction.h"
#include "XG/Singleton.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Battle {

// Unidentified global int map (dat_141581cf0) whose values the
// acknowledgement rows clear; its owner TU is not recovered.
extern std::map<int, int> g_141581cf0;

// Per-player acknowledgement row of the DB (dragon ball) state sync.
struct DbStateAckRow {
    int m_ball00[7];  // set when the player acknowledged that ball's state
    int m_unknown1c;

    // 0x140210090 (GUESS: name).
    void Reset() {
        m_unknown1c = 0;
        std::map<int, int>::iterator end = g_141581cf0.end();
        for (std::map<int, int>::iterator it = g_141581cf0.begin(); it != end; ++it)
            it->second = 0;
    }
};

// State shared by every peer, cleared as one block (0x288 bytes).
struct DbStateShared {
    DbStateData m_states00[7];
    DbStateAckRow m_rows0c4[14];
    int m_unknown284;
};

// Pending ball notification queued by the owner (0x30 bytes).
struct DbStatePending {
    int m_active00;
    unsigned char m_unknown04[0x10 - 0x04];
    float m_position10[3];
    unsigned char m_unknown1c[0x20 - 0x1c];
    unsigned short m_notify20;
    unsigned char m_unknown22[0x24 - 0x22];
    int m_sequence24;  // kept by Reset
    unsigned char m_unknown28[0x30 - 0x28];

    void Reset() {
        int sequence = m_sequence24;
        std::memset(this, 0, sizeof(*this));
        m_sequence24 = sequence;
    }
};

// The seven pending notifications, one per ball.
struct DbStatePendingTable {
    DbStatePending m_items[7];

    void Reset() {
        for (int i = 0; i < 7; ++i) m_items[i].Reset();
    }
    void ClearSequences() {
        for (int i = 0; i < 7; ++i) m_items[i].m_sequence24 = 0;
    }
};

// RTTI: NeDbState : INetworkEvent, Singleton at +0x40.
class NeDbState : public INetworkEvent, public XG::Singleton<NeDbState> {
public:
    NeDbState();
    ~NeDbState() override {}
    void vf01() override {
        INetworkEvent::vf01();
        m_pending50.Reset();
        std::memset(m_shared1a0.m_states00, 0, sizeof(m_shared1a0));
        m_shared1a0.m_unknown284 = 0;
        m_phase428 = 0;
    }
    void vf04(Job::HandlePrefix* job) override;
    int vf05(NetPacketBase* packet) override;  // external folded zero-return
    int vf06(NetPacketBase* packet) override;
    int vf07() override;                       // external folded zero-return
    int GetPacketType() override;
    int vf09() override;                       // external folded zero-return
    int vf10() override;                       // external folded zero-return

    int IsSettled();               // 0x140210120 (GUESS: name)
    void Clear(int all);           // 0x140210450 (GUESS: name)
    void Func1402108d0();          // not recovered

private:
    unsigned char m_unknown48[0x50 - 0x48];
    DbStatePendingTable m_pending50;
    DbStateShared m_shared1a0;
    int m_phase428;  // 0 idle, 1 waiting for acknowledgements, 2 settled
};

}}}
