#pragma once
#include <cstring>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packet type 1 payload (0x10 bytes). GUESS: field names.
struct MasterExitData {
    MasterExitData() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 1;
        m_head.m_session02 = 0;
    }

    NetPacketHead m_head;  // type 1
    unsigned short m_result08;  // 0 or 1, anything else is invalid
    short m_reason0a;
    unsigned char m_score0c;
    unsigned char m_score0d;
    char m_value0e;
    unsigned char m_unknown0f;
};
static_assert(sizeof(MasterExitData) == 0x10, "observed payload size");

// Packet type 2 payload (0x10 bytes). GUESS: field names. No constructor:
// retail guards the functions that hold one with a /GS cookie.
struct MasterExitCompareData {
    NetPacketHead m_head;  // type 2
    unsigned short m_result08;
    short m_reason0a;
    unsigned char m_kind0c;  // 0: compare, 1: agreed, 2: force
    unsigned char m_unknown0d[3];
};
static_assert(sizeof(MasterExitCompareData) == 0x10, "observed payload size");

// Packet type 3 payload (0x10 bytes). GUESS: field names.
struct MasterInfoData {
    MasterInfoData() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 3;
        m_head.m_session02 = 0;
    }

    NetPacketHead m_head;  // type 3
    float m_time08;
    unsigned char m_score0c;
    unsigned char m_score0d;
    unsigned char m_unknown0e;
    unsigned char m_unknown0f;
};
static_assert(sizeof(MasterInfoData) == 0x10, "observed payload size");

// CPacketMasterExit : NetPacketBase (vtable dat_140f91060).
class CPacketMasterExit : public NetPacketBase {
public:
    CPacketMasterExit(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketMasterExit(const MasterExitData* data);
    ~CPacketMasterExit() override;
    int vf01() override;
    static CPacketMasterExit* Create(const void* data, int size);
};

// CPacketMasterExitCompare : NetPacketBase (vtable dat_140f910d0).
class CPacketMasterExitCompare : public NetPacketBase {
public:
    CPacketMasterExitCompare(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketMasterExitCompare(const MasterExitCompareData* data);
    ~CPacketMasterExitCompare() override;
    int vf01() override;  // ICF copy of CPacketMasterExit::vf01, 0x14021cce0
    static CPacketMasterExitCompare* Create(const void* data, int size);
};

// CPacketMasterInfo : NetPacketBase (vtable dat_140f91098).
class CPacketMasterInfo : public NetPacketBase {
public:
    CPacketMasterInfo(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketMasterInfo(const MasterInfoData* data);
    ~CPacketMasterInfo() override;
    int vf01() override;
    static CPacketMasterInfo* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeMasterExit : INetworkBroadcast : INetworkEvent (vtable dat_140f8bfb8),
// plus Singleton<NeMasterExit> at +0x40. Announces the end of the battle. Its
// constructor is inlined into NetworkEventBuilder's large 0x1402052a0.
class NeMasterExit : public INetworkBroadcast, public XG::Singleton<NeMasterExit> {
public:
    NeMasterExit();  // construction recovered from0x1402052a0
    ~NeMasterExit() override {}

    void vf04(Job::HandlePrefix* job) override;  // ICF empty
    int vf06(NetPacketBase* packet) override;    // 0x14021be80
    int GetPacketType() override;                // ICF, returns 1
    int vf10() override;                         // ICF, returns 1

    // GUESS: name. With host_only set, only the host sends. target -1
    // broadcasts.
    void Notify(int result, int reason, int value, int flag, int host_only,
                int target);  // 0x14021bf50
};

// NeMasterExitCompare : INetworkBroadcast : INetworkEvent (vtable
// dat_140f90db0), plus Singleton<NeMasterExitCompare> at +0x40 (vtable
// dat_140f90e28 in the constructor; instance dat_1415819b8). The host sends
// its battle result; every machine that reached the same one answers.
class NeMasterExitCompare : public INetworkBroadcast,
                            public XG::Singleton<NeMasterExitCompare> {
public:
    NeMasterExitCompare();
    ~NeMasterExitCompare() override {}

    // 0x14021c390 (inlined into the constructor).
    void vf01() override {
        std::memset(m_agreed48, 0, sizeof(m_agreed48));
        m_state80 = 0;
        INetworkBroadcast::vf01();
    }
    void vf04(Job::HandlePrefix* job) override;  // ICF empty
    int vf06(NetPacketBase* packet) override;    // 0x14021c270
    int GetPacketType() override;                // ICF, returns 2
    int vf10() override;                         // ICF, returns 1

    // GUESS: names.
    int IsAllAgreed();                                    // 0x14021c1d0
    int GetState();                                       // 0x14021c260
    int Receive(const MasterExitCompareData* data);       // 0x14021c2c0
    void SendAgreed(int flag);                            // 0x14021c3c0
    void SendCompare(int result, int reason, int flag);   // 0x14021c480
    void SendForce(int flag);                             // 0x14021c560

private:
    // GUESS: an inlined helper.
    void SetAgreed(char session) {
        if (session >= 0 && session < 14) {
            m_agreed48[session] = 1;
        }
    }

    int m_agreed48[14];  // +0x48, one per session slot
    int m_state80;       // +0x80: 1 after the host forced the exit
};

// NeMasterInfo : INetworkBroadcast : INetworkEvent (vtable dat_140f90ee8),
// plus Singleton<NeMasterInfo> at +0x40 (vtable dat_140f90f60 in the
// constructor; instance dat_141581a68). The host shares the battle time and
// both scores about once a second.
class NeMasterInfo : public INetworkBroadcast, public XG::Singleton<NeMasterInfo> {
public:
    NeMasterInfo();
    ~NeMasterInfo() override {}

    // 0x14021c810 (inlined into the constructor).
    void vf01() override {
        INetworkBroadcast::vf01();
        m_time48 = 0.0f;
    }
    void vf04(Job::HandlePrefix* job) override;  // ICF empty
    int vf06(NetPacketBase* packet) override;    // 0x14021c770
    int GetPacketType() override;                // ICF, returns 3
    int vf09() override;                         // ICF, returns 1
    int vf10() override;                         // ICF, returns 1

    void Update(float time, int force);  // 0x14021c830 (GUESS: name)

private:
    float m_time48;  // battle time of the last update sent
    int m_sent4c;
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
