#pragma once
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packet type 0x12 payload (20 bytes): a camera position. The empty user
// constructor keeps /GS off the vf04 payload copies (see AreaLockData).
struct SystemCameraData {
    SystemCameraData() {}

    NetPacketHead m_head;  // type 0x12
    float m_x08;
    float m_y0c;
    float m_z10;
};
static_assert(sizeof(SystemCameraData) == 0x14, "observed payload size");

// RTTI 0x140f8c230: CPacketSystemCamera : NetPacketBase : INetPacket (0x18 bytes).
class CPacketSystemCamera : public NetPacketBase {
public:
    CPacketSystemCamera(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketSystemCamera(const SystemCameraData* data);
    ~CPacketSystemCamera() override;
    static CPacketSystemCamera* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// RTTI 0x140f8c158: NeSystemCamera : INetworkBroadcast : INetworkEvent, plus
// Singleton<NeSystemCamera> at +0x40 (vtable 0x140f8c1d0, instance
// dat_141580ce8). Camera positions are queued under the monitor and sent on
// the next update; spectators follow the received positions.
class NeSystemCamera : public INetworkBroadcast, public XG::Singleton<NeSystemCamera> {
public:
    struct Entry {
        int m_target;  // -1: broadcast
        SystemCameraData m_data;
    };

    NeSystemCamera();
    ~NeSystemCamera() override {}

    // ICF body shared_vfunc_140206FA0 (inlined into the constructor).
    void vf01() override {
        INetworkBroadcast::vf01();
        std::vector<Entry> empty;
        m_queue48.swap(empty);
    }
    void vf04(Job::HandlePrefix* job) override;
    int vf06(NetPacketBase* packet) override;
    int GetPacketType() override;

    void Request(int target, float x, float y, float z);  // 0x140207040

private:
    std::vector<Entry> m_queue48;  // +0x48
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
