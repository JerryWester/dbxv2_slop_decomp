#pragma once
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/GBBMissionCommon.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. Command arguments (0x10 bytes) built by the Gbb mission
// objects (GBBMissionObjectBreak, GBBMissionPointRally) and passed unchanged
// to the virtual at slot 14 of the receiving object.
struct GbbMsCommandArgs {
    // Not a constructor: the senders and callers keep the /GS cookie.
    void Reset() {
        m_kind00 = -1;
        m_unknown01 = -1;
        m_unknown02 = -1;
        m_unknown03 = -1;
        m_unknown04 = -1;
        m_unknown06 = -1;
        m_unknown08 = -1;
        m_unknown0c = 0.0f;
    }

    signed char m_kind00;
    signed char m_unknown01;
    signed char m_unknown02;
    signed char m_unknown03;
    short m_unknown04;
    short m_unknown06;
    int m_unknown08;
    float m_unknown0c;
};
static_assert(sizeof(GbbMsCommandArgs) == 0x10, "observed argument size");

// Packet type 0x76 payload (0x20 bytes).
struct GbbMsCommonCommandData {
    GbbMsCommonCommandData() {
        m_head.m_type00 = 0x76;
        m_head.m_unknown01 = 0;
        m_head.m_session02 = -1;
        m_head.m_unknown03 = 0;
        m_args10.Reset();
    }

    NetPacketHead m_head;  // type 0x76
    GbbMissionKey m_key08;
    GbbMsCommandArgs m_args10;
};
static_assert(sizeof(GbbMsCommonCommandData) == 0x20, "observed payload size");

// CPacketGbbMsCmnCmd : NetPacketBase (vtable dat_140f8fd80).
class CPacketGbbMsCmnCmd : public NetPacketBase {
public:
    CPacketGbbMsCmnCmd(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketGbbMsCmnCmd(const GbbMsCommonCommandData* data);
    ~CPacketGbbMsCmnCmd() override;
    int vf01() override;  // ICF shared_vfunc_14020EF10 (Gbb packets)
    static CPacketGbbMsCmnCmd* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeGbbMsCommonCommand : INetworkBroadcast : INetworkEvent (vtable
// dat_140f8fca8), plus Singleton<NeGbbMsCommonCommand> at +0x40 (vtable
// dat_140f8fd20 in the constructor; instance dat_1415812c0). Carries a
// command of a Gbb mission object to the same object on other machines.
class NeGbbMsCommonCommand : public INetworkBroadcast,
                             public XG::Singleton<NeGbbMsCommonCommand> {
public:
    NeGbbMsCommonCommand();
    ~NeGbbMsCommonCommand() override {}

    // ICF body shared_vfunc_1401DAE10 (inlined into the constructor).
    void vf01() override { INetworkBroadcast::vf01(); }
    void vf04(Job::HandlePrefix* job) override;  // ICF empty 0x14001f580
    int vf06(NetPacketBase* packet) override;    // 0x140217b60
    int GetPacketType() override;                // 0x140217b50

    // GUESS: names. args may be null.
    void Broadcast(const GBBMissionCommon* mission, unsigned char command,
                   const GbbMsCommandArgs* args);  // 0x140217be0, host only
    void Request(const GBBMissionCommon* mission, unsigned char command,
                 const GbbMsCommandArgs* args);  // 0x140217d50
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
