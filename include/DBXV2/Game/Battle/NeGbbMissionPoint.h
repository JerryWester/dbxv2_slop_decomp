#pragma once
#include <cstring>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. What a mission point payload carries.
enum GbbMissionPointKind {
    kGbbMissionPointAddTeam = 0,       // points to add to a team
    kGbbMissionPointSetTeam = 1,       // a team's total
    kGbbMissionPointSetPlayer = 2,     // a player's total (handler +0x12ec)
    kGbbMissionPointSetPlayer1324 = 3, // a player's second value (handler +0x1324)
    kGbbMissionPointAddPlayer = 4,     // points to add to a player
};

// Packet type 0x6b payload (0x18 bytes).
struct GbbMissionPointData {
    GbbMissionPointData() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x6b;
        m_head.m_session02 = -1;
        m_kind08 = 0;
        m_player0a = -1;
        m_team0c = 0;
        m_unknown0e = 0;
        m_value10 = 0;
        m_unknown14 = 0;
        m_unknown16 = 0xff;
        m_unknown17 = 0xff;
    }
    // GUESS: form. RequestAddTeam stores every field once, without the clearing
    // above; only the head's first four bytes are set before its sequence.
    explicit GbbMissionPointData(unsigned char type) {
        m_head.m_type00 = type;
        m_head.m_unknown01 = 0;
        m_head.m_session02 = -1;
        m_head.m_unknown03 = 0;
    }

    NetPacketHead m_head;  // type 0x6b
    short m_kind08;        // GbbMissionPointKind
    short m_player0a;
    short m_team0c;        // 1 or 2
    unsigned short m_unknown0e;
    int m_value10;
    short m_unknown14;
    unsigned char m_unknown16;
    unsigned char m_unknown17;
};
static_assert(sizeof(GbbMissionPointData) == 0x18, "observed payload size");

// CPacketGbbMissionPoint : NetPacketBase (vtable dat_140f8f470).
class CPacketGbbMissionPoint : public NetPacketBase {
public:
    CPacketGbbMissionPoint(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketGbbMissionPoint(const GbbMissionPointData* data);
    ~CPacketGbbMissionPoint() override;
    int vf01() override;  // ICF shared_vfunc_14020EF10 (Gbb packets)
    static CPacketGbbMissionPoint* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeGbbMissionPoint : INetworkBroadcast : INetworkEvent (vtable
// dat_140f8f398), plus Singleton<NeGbbMissionPoint> at +0x40 (vtable
// dat_140f8f410 in the constructor; instance dat_141581208). Changed totals are
// held until the next update, which sends the nonzero ones.
class NeGbbMissionPoint : public INetworkBroadcast, public XG::Singleton<NeGbbMissionPoint> {
public:
    NeGbbMissionPoint();
    ~NeGbbMissionPoint() override {}

    // 0x1402162c0 (inlined into the constructor)
    void vf01() override {
        INetworkBroadcast::vf01();
        std::memset(&m_pending48, 0, sizeof(m_pending48));
    }
    void vf04(Job::HandlePrefix* job) override;  // 0x1402165a0
    int vf06(NetPacketBase* packet) override;    // 0x140216050
    int GetPacketType() override;                // 0x140216040
    int vf10() override;                         // ICF ret_1_14001FA10

    // 0x1402162f0: kinds 2..4; the last four values are only sent with kind 4.
    void RequestPlayer(int kind, int player, int value, unsigned short unknown0e,
                       short unknown14, unsigned char unknown16, unsigned char unknown17);
    void RequestAddTeam(int team, int value);  // 0x140216440

private:
    struct Pending {
        int m_team00[3];       // by team, 1 and 2 used
        int m_player0c[14];
        int m_player44[14];
    };

    void ApplyAddTeam(const GbbMissionPointData* data);  // 0x140216220
    void ApplySetTeam(const GbbMissionPointData* data);
    void ApplySetPlayer(const GbbMissionPointData* data);
    void ApplySetPlayer1324(const GbbMissionPointData* data);
    void ApplyAddPlayer(const GbbMissionPointData* data);

    Pending m_pending48;  // +0x48
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
