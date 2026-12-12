#include "Game/Battle/NeGbbMissionPoint.h"

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. Battle player (battle system +0x3a58 table; see Mob).
struct GbbPointPlayer {
    int IsActive();  // sub_1400d0210: battle mode 0 or 1
};

// GUESS: names. Handler at battle system +0xd5e0. Totals are clamped at zero;
// the int results tell whether the total changed.
struct GbbPointHandler {
    int AddTeam(int team, int value);              // sub_1401a0e30: +0x12e0
    int GetTeam(int team);                         // sub_1401a1e80
    int SetTeam(int team, int value);              // sub_1401a3650
    int SetPlayer(int player, int value);          // sub_1401a3610: +0x12ec
    int SetPlayer1324(int player, int value);      // sub_1401a35d0: +0x1324
    void AddPlayer(int player, int value, int unknown0e, int unknown14,
                   unsigned char unknown16, unsigned char unknown17);  // sub_1401a0a80
};

// GUESS: names. Battle system (dat_1415681c0).
struct GbbPointBattleSystem {
    int IsGbb();  // sub_140155f70
    GbbPointPlayer* GetPlayer(short index) {
        if (static_cast<unsigned short>(index) >= 14) {
            return nullptr;
        }
        return m_players3a58[index];
    }

    unsigned char m_unknown0000[0x3a58];
    GbbPointPlayer* m_players3a58[14];  // +0x3a58
    unsigned char m_unknown3ac8[0xd5e0 - 0x3ac8];
    GbbPointHandler m_handlerd5e0;  // +0xd5e0
};
extern GbbPointBattleSystem* g_1415681c0;

NeGbbMissionPoint::NeGbbMissionPoint() {
    vf01();
}

int NeGbbMissionPoint::GetPacketType() {
    return 0x6b;
}

inline void NeGbbMissionPoint::ApplySetTeam(const GbbMissionPointData* data) {
    if (data->m_kind08 == kGbbMissionPointSetTeam) {
        g_1415681c0->m_handlerd5e0.SetTeam(data->m_team0c, data->m_value10);
    }
}

inline void NeGbbMissionPoint::ApplySetPlayer(const GbbMissionPointData* data) {
    if (data->m_kind08 == kGbbMissionPointSetPlayer) {
        g_1415681c0->m_handlerd5e0.SetPlayer(data->m_player0a, data->m_value10);
    }
}

inline void NeGbbMissionPoint::ApplySetPlayer1324(const GbbMissionPointData* data) {
    if (data->m_kind08 == kGbbMissionPointSetPlayer1324) {
        g_1415681c0->m_handlerd5e0.SetPlayer1324(data->m_player0a, data->m_value10);
    }
}

inline void NeGbbMissionPoint::ApplyAddPlayer(const GbbMissionPointData* data) {
    if (data->m_kind08 == kGbbMissionPointAddPlayer) {
        GbbPointBattleSystem* system = g_1415681c0;
        GbbPointPlayer* player = system->GetPlayer(data->m_player0a);
        if (player != nullptr && player->IsActive()) {
            system->m_handlerd5e0.AddPlayer(data->m_player0a, data->m_value10, data->m_unknown0e,
                                            data->m_unknown14, data->m_unknown16,
                                            data->m_unknown17);
        }
    }
}

int NeGbbMissionPoint::vf06(NetPacketBase* packet) {
    if (SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        const GbbMissionPointData* data =
            static_cast<const GbbMissionPointData*>(packet->GetData());
        if (data != nullptr && g_1415681c0->IsGbb()) {
            switch (data->m_kind08) {
            case kGbbMissionPointAddTeam:
                ApplyAddTeam(data);
                break;
            case kGbbMissionPointSetTeam:
                ApplySetTeam(data);
                break;
            case kGbbMissionPointSetPlayer:
                ApplySetPlayer(data);
                break;
            case kGbbMissionPointSetPlayer1324:
                ApplySetPlayer1324(data);
                break;
            case kGbbMissionPointAddPlayer:
                ApplyAddPlayer(data);
                break;
            }
            return 1;
        }
    }
    return 0;
}

// Adds team points and holds the changed total for the next update. Inlined
// into RequestAddTeam; vf06 calls it.
inline void NeGbbMissionPoint::ApplyAddTeam(const GbbMissionPointData* data) {
    if (data == nullptr || data->m_kind08 != kGbbMissionPointAddTeam) {
        return;
    }
    GbbPointBattleSystem* system = g_1415681c0;
    if (system->m_handlerd5e0.AddTeam(data->m_team0c, data->m_value10)) {
        MonitorLock lock(m_monitor08);
        m_pending48.m_team00[data->m_team0c] = system->m_handlerd5e0.GetTeam(data->m_team0c);
    }
}

void NeGbbMissionPoint::RequestPlayer(int kind, int player, int value, unsigned short unknown0e,
                                      short unknown14, unsigned char unknown16,
                                      unsigned char unknown17) {
    if (player < 0 || player > 13) {
        return;
    }
    if (!g_1415681c0->IsGbb() || !g_14157f0b0->IsConnected()) {
        return;
    }
    switch (kind) {
    case kGbbMissionPointSetPlayer:
        m_pending48.m_player0c[player] = value;
        break;
    case kGbbMissionPointSetPlayer1324:
        m_pending48.m_player44[player] = value;
        break;
    case kGbbMissionPointAddPlayer: {
        int session = g_14157f0b0->m_session50;
        GbbMissionPointData data;
        data.m_head.SetSession(session);
        data.m_head.m_sequence04 = NextSequence();
        data.m_kind08 = kGbbMissionPointAddPlayer;
        data.m_player0a = static_cast<short>(player);
        data.m_team0c = 0;
        data.m_unknown0e = unknown0e;
        data.m_value10 = value;
        data.m_unknown14 = unknown14;
        data.m_unknown16 = unknown16;
        data.m_unknown17 = unknown17;
        CPacketGbbMissionPoint packet(&data);
        g_14157f0b0->Send(&packet, 3, 1);
        break;
    }
    }
}

// Adds team points directly when the session and local player slots agree,
// otherwise sends the request.
void NeGbbMissionPoint::RequestAddTeam(int team, int value) {
    if (team < 1 || team > 2) {
        return;
    }
    if (!g_1415681c0->IsGbb()) {
        return;
    }
    int session = g_14157f0b0->m_session50;
    GbbMissionPointData data(0x6b);
    data.m_head.SetSession(session);
    data.m_head.m_sequence04 = NextSequence();
    data.m_kind08 = kGbbMissionPointAddTeam;
    data.m_player0a = -1;
    data.m_team0c = static_cast<short>(team);
    data.m_unknown0e = 0;
    data.m_value10 = value;
    data.m_unknown14 = 0;
    data.m_unknown16 = 0xff;
    data.m_unknown17 = 0xff;
    if (session == g_14157f0b0->GetLocalPlayer()) {
        ApplyAddTeam(&data);
    } else {
        CPacketGbbMissionPoint packet(&data);
        g_14157f0b0->Send(&packet, 2, 1);
    }
}

// Sends every held total, then clears it. Only the host sends team totals.
void NeGbbMissionPoint::vf04(Job::HandlePrefix* job) {
    GbbPointBattleSystem* system = g_1415681c0;
    if (system == nullptr || !g_14157f0b0->IsConnected() || !system->IsGbb()) {
        return;
    }
    int session = g_14157f0b0->m_session50;
    MonitorLock lock(m_monitor08);
    if (g_14157f0b0->IsHost()) {
        for (int i = 1; i < 3; ++i) {
            if (m_pending48.m_team00[i] > 0) {
                GbbMissionPointData data;
                data.m_head.SetSession(session);
                data.m_head.m_sequence04 = NextSequence();
                data.m_kind08 = kGbbMissionPointSetTeam;
                data.m_player0a = -1;
                data.m_team0c = static_cast<short>(i);
                data.m_unknown0e = 0;
                data.m_value10 = m_pending48.m_team00[i];
                CPacketGbbMissionPoint packet(&data);
                g_14157f0b0->Send(&packet, 3, 1);
                m_pending48.m_team00[i] = 0;
            }
        }
    }
    for (int i = 0; i < 14; ++i) {
        if (m_pending48.m_player0c[i] > 0) {
            GbbMissionPointData data;
            data.m_head.SetSession(session);
            data.m_head.m_sequence04 = NextSequence();
            data.m_kind08 = kGbbMissionPointSetPlayer;
            data.m_player0a = static_cast<short>(i);
            data.m_team0c = 0;
            data.m_unknown0e = 0;
            data.m_value10 = m_pending48.m_player0c[i];
            CPacketGbbMissionPoint packet(&data);
            g_14157f0b0->Send(&packet, 3, 1);
            m_pending48.m_player0c[i] = 0;
        }
        if (m_pending48.m_player44[i] > 0) {
            GbbMissionPointData data;
            data.m_head.SetSession(session);
            data.m_head.m_sequence04 = NextSequence();
            data.m_kind08 = kGbbMissionPointSetPlayer1324;
            data.m_player0a = static_cast<short>(i);
            data.m_team0c = 0;
            data.m_unknown0e = 0;
            data.m_value10 = m_pending48.m_player44[i];
            CPacketGbbMissionPoint packet(&data);
            g_14157f0b0->Send(&packet, 3, 1);
            m_pending48.m_player44[i] = 0;
        }
    }
}

CPacketGbbMissionPoint::CPacketGbbMissionPoint(const GbbMissionPointData* data)
    : NetPacketBase(data, sizeof(GbbMissionPointData)) {
}

// Out of line: the senders call 0x140216870. PARTIAL: the retail deleting
// destructor 0x140216880 inlines it (see CPacketGbbBattleStats).
CPacketGbbMissionPoint::~CPacketGbbMissionPoint() {
}

CPacketGbbMissionPoint* CPacketGbbMissionPoint::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbMissionPoint(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
