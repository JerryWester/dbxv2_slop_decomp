#pragma once
#include <cstring>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/GBBMissionCommon.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packet type 0x75 payload (0x14 bytes).
struct GbbMsCommonSyncReplyData {
    GbbMsCommonSyncReplyData() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x75;
        m_key08.Reset();
        m_session10 = -1;
    }

    NetPacketHead m_head;  // type 0x75
    GbbMissionKey m_key08;
    short m_session10;     // session slot of the replying machine
    short m_unknown12;
};
static_assert(sizeof(GbbMsCommonSyncReplyData) == 0x14, "observed payload size");

// CPacketGbbMsCommonSyncReply : NetPacketBase (vtable dat_140f90128).
class CPacketGbbMsCommonSyncReply : public NetPacketBase {
public:
    CPacketGbbMsCommonSyncReply(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketGbbMsCommonSyncReply(const GbbMsCommonSyncReplyData* data);
    ~CPacketGbbMsCommonSyncReply() override;
    int vf01() override;  // ICF shared_vfunc_14020EF10 (Gbb packets)
    static CPacketGbbMsCommonSyncReply* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeGbbMsCommonSyncReply : INetworkBroadcast : INetworkEvent (vtable
// dat_140f90050), plus Singleton<NeGbbMsCommonSyncReply> at +0x40 (vtable
// dat_140f900c8 in the constructor; instance dat_141581998). Tells the
// host that this machine received a mission sync (sent by the vf06 of
// NeGbbMsObjectBreakSync and NeGbbMsPointRallySync).
class NeGbbMsCommonSyncReply : public INetworkBroadcast,
                             public XG::Singleton<NeGbbMsCommonSyncReply> {
public:
    NeGbbMsCommonSyncReply();
    ~NeGbbMsCommonSyncReply() override {}

    // ICF body shared_vfunc_1401DAE10 (inlined into the constructor).
    void vf01() override { INetworkBroadcast::vf01(); }
    void vf04(Job::HandlePrefix* job) override;  // ICF empty 0x14001f580
    int vf06(NetPacketBase* packet) override;    // 0x140218a80
    int GetPacketType() override;                // 0x140218a70

    // GUESS: name. Not used by the host.
    void Request(unsigned char mission, unsigned char unknown02);  // 0x140218b00
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
