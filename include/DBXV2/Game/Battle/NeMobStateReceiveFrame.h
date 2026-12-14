#pragma once
#include <cstring>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Payload of packet type 0x27, 0x0c bytes. GUESS: field names.
struct MobStateReceiveData {
    NetPacketHead m_head;  // type 0x27; the session slot indexes the frames
    int m_frame08;         // last mob state frame the sender received
};
static_assert(sizeof(MobStateReceiveData) == 0x0c, "observed payload size");

// CPacketMobStateReceive : NetPacketBase (vtable dat_140f916a8). Only
// received here: no payload constructor is emitted.
class CPacketMobStateReceive : public NetPacketBase {
public:
    CPacketMobStateReceive(const void* data, int size) : NetPacketBase(data, size) {}
    ~CPacketMobStateReceive() override {}
    static CPacketMobStateReceive* Create(const void* data, int size);  // 0x14021e9e0
};

// NeMobStateReceiveFrame : INetworkBroadcast : INetworkEvent (vtable
// dat_140f915d0), plus Singleton<NeMobStateReceiveFrame> at +0x40 (vtable
// dat_140f91648 in the constructor; instance dat_141581a18). Keeps the last
// mob state frame each session slot reports as received.
class NeMobStateReceiveFrame : public INetworkBroadcast,
                               public XG::Singleton<NeMobStateReceiveFrame> {
public:
    NeMobStateReceiveFrame();  // 0x14021e720
    ~NeMobStateReceiveFrame() override {}

    // 0x14021e940, inlined into the constructor.
    void vf01() override {
        INetworkBroadcast::vf01();
        std::memset(m_frames48, -1, sizeof(m_frames48));
    }
    int vf06(NetPacketBase* packet) override;  // 0x14021e8e0
    int GetPacketType() override;              // 0x14021e8d0

    // Forgets every slot's frame (GUESS: name).
    void Reset();  // 0x14021e890

private:
    int m_frames48[14];  // +0x48, -1 for none
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
