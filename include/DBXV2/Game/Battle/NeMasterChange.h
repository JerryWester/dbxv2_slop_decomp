#pragma once
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packet type 4 payload (0x0c bytes). The code that fills it is outside this unit, so its
// presets are unknown; the empty constructor keeps the /GS cookie off the
// local copy in vf04, as in retail.
struct MasterChangeData {
    MasterChangeData() {}

    NetPacketHead m_head;  // type 4
    int m_session08;  // GUESS: the new master's session slot
};
static_assert(sizeof(MasterChangeData) == 0x0c, "observed payload size");

// CPacketMasterChange : NetPacketBase (vtable dat_140f90c50).
class CPacketMasterChange : public NetPacketBase {
public:
    CPacketMasterChange(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketMasterChange(const MasterChangeData* data);
    ~CPacketMasterChange() override;
    static CPacketMasterChange* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeMasterChange : INetworkBroadcast : INetworkEvent (vtable dat_140f90b78),
// plus Singleton<NeMasterChange> at +0x40 (vtable dat_140f90bf0 in the
// constructor; instance dat_141581a10). Announces a new session master.
class NeMasterChange : public INetworkBroadcast, public XG::Singleton<NeMasterChange> {
public:
    NeMasterChange();
    ~NeMasterChange() override {}

    // ICF body shared_vfunc_14020C1D0 (inlined into the constructor).
    void vf01() override {
        INetworkBroadcast::vf01();
        std::vector<MasterChangeData> empty;
        m_queue48.swap(empty);
    }
    void vf04(Job::HandlePrefix* job) override;  // 0x14021bc50
    int vf06(NetPacketBase* packet) override;    // 0x14021bc00
    int GetPacketType() override;                // ICF shared_vfunc_140087040

private:
    std::vector<MasterChangeData> m_queue48;  // +0x48
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
