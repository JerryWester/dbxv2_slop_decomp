#include "Game/Battle/NeSystemCamera.h"
#include "XG/Math.h"
#include <cstring>

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. Battle system (dat_1415681c0): spectator check and the team
// whose camera a spectator follows.
struct CameraBattleSystem {
    int IsSpectator();  // sub_140155dd0: own team is 3
    unsigned char m_unknown0000[0xcbd0];
    int m_follow_teamcbd0;  // +0xcbd0: 1 or 2
};
extern CameraBattleSystem* g_1415681c0;

// GUESS: names. Room session (dat_141568310, sub_140828ce0).
struct CameraRoomSession {
    int GetTeam(unsigned int slot);  // sub_140850620: +0xa8 table
};
struct CameraRoomOwner {
    CameraRoomSession* GetSession();  // sub_140828ce0
};
extern CameraRoomOwner* g_141568310;

// GUESS: names. Camera manager (dat_14157f168).
struct CameraFollowTarget {
    void SetPosition(const Vector4* position);  // sub_1400b98a0
};
extern CameraFollowTarget* g_14157f168;

// GUESS: helper shape. A plain Vector4 local whose address is passed gets a
// /GS cookie that retail vf06 lacks; a by-value parameter avoids it. Retail
// probably uses a math type with a constructor (a constructed local also
// avoids the cookie but stores in a different order).
inline void SetFollowPosition(Vector4 position) {
    g_14157f168->SetPosition(&position);
}

NeSystemCamera::NeSystemCamera() {
    vf01();
}

int NeSystemCamera::GetPacketType() {
    return 0x12;
}

// Spectators following the sender's team take over the sender's camera
// position. PARTIAL: retail stores the zero w from eax after x/z/y; ours uses
// xorps and stores w before z.
int NeSystemCamera::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const SystemCameraData* data = static_cast<const SystemCameraData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    CameraBattleSystem* system = g_1415681c0;
    if (system->IsSpectator() == 1) {
        switch (system->m_follow_teamcbd0) {
        case 1:
            for (unsigned int slot = 0; slot < 14; ++slot) {
                if (g_141568310->GetSession()->GetTeam(slot) == 1 &&
                    slot == static_cast<const NetPacketHead*>(packet->m_data08)->m_session02) {
                    Vector4 position;
                    position.x = data->m_x08;
                    position.y = data->m_y0c;
                    position.z = data->m_z10;
                    position.w = 0.0f;
                    SetFollowPosition(position);
                    break;
                }
            }
            break;
        case 2:
            for (unsigned int slot = 0; slot < 14; ++slot) {
                if (g_141568310->GetSession()->GetTeam(slot) == 2 &&
                    slot == static_cast<const NetPacketHead*>(packet->m_data08)->m_session02) {
                    Vector4 position;
                    position.x = data->m_x08;
                    position.y = data->m_y0c;
                    position.z = data->m_z10;
                    position.w = 0.0f;
                    SetFollowPosition(position);
                    break;
                }
            }
            break;
        }
    }
    return 1;
}

// Queues a camera position for the given target (-1 broadcasts).
// PARTIAL: retail builds the entry's payload lanes in xmm0, ours in xmm1.
void NeSystemCamera::Request(int target, float x, float y, float z) {
    MonitorLock lock(m_monitor08);
    SystemCameraData data;
    std::memset(&data, 0, sizeof(data));
    data.m_head.m_type00 = 0x12;
    data.m_head.m_session02 = -1;
    data.m_x08 = x;
    data.m_y0c = y;
    data.m_z10 = z;
    Entry entry;
    entry.m_target = target;
    entry.m_data = data;
    m_queue48.push_back(entry);
}

// Sends every queued position, then empties the queue.
void NeSystemCamera::vf04(Job::HandlePrefix* job) {
    for (unsigned int i = 0; i < m_queue48.size(); ++i) {
        const Entry& entry = m_queue48[i];
        int target = entry.m_target;
        if (target == -1) {
            SystemCameraData data = entry.m_data;
            data.m_head.SetSession(g_14157f0b0->m_session50);
            data.m_head.m_sequence04 = NextSequence();
            CPacketSystemCamera packet(&data);
            g_14157f0b0->Send(&packet, 3, 0);
        } else {
            SystemCameraData data = entry.m_data;
            data.m_head.SetSession(g_14157f0b0->m_session50);
            data.m_head.m_sequence04 = NextSequence();
            CPacketSystemCamera packet(&data);
            g_14157f0b0->SendTo(&packet, target, 0);
        }
    }
    m_queue48.clear();
}

CPacketSystemCamera::CPacketSystemCamera(const SystemCameraData* data)
    : NetPacketBase(data, sizeof(SystemCameraData)) {
}

// Out of line: vf04 calls 0x1402072d0. PARTIAL: the retail deleting
// destructor 0x1402072e0 inlines it (see CPacketAreaLock).
CPacketSystemCamera::~CPacketSystemCamera() {
}

CPacketSystemCamera* CPacketSystemCamera::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketSystemCamera(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
