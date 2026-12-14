#include "Game/Battle/NeDbAction.h"
#include <cstring>
#include "Game/Battle/Core/MainSystem.h"
#include "Game/Quest/Event/ChangeView.h"

namespace XG { namespace Game { namespace Battle {

extern Core::MainSystem* g_1415681c0;
extern NeNetworkManager* g_14157f0b0;

// Opaque game-service caller ABIs, not recovered provider implementations.
void sub_1401f3950(void* service, int player, int action, int flag);
void sub_1401f3860(void* service, int player);
void sub_1401f44a0(void* service, int player, int extra, const Eva::EmVector* position);
void sub_1401f4000(void* service, int player);
void sub_140807190(Quest::ChangeSession* session, int action);

NeDbAction::NeDbAction() { vf01(); }
int NeDbAction::GetPacketType() { return 0x3d; }
int NeDbAction::vf07() { return 0x3c; }

int NeDbAction::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04))
        return 0;
    const DbActionNtcData* data = static_cast<const DbActionNtcData*>(packet->GetData());
    if (!data || data->m_action0a >= 7) return 0;
    Core::MainSystem* world = g_1415681c0;
    void* service = world ? world->m_db4a70 : nullptr;
    Eva::EmVector position;
    position.x = data->m_position0c[0];
    position.y = data->m_position0c[1];
    position.z = data->m_position0c[2];
    position.w = 0;
    if (service) {
        switch (data->m_kind0b) {
        case 0: sub_1401f3950(service, data->m_player08, data->m_action0a, 1); break;
        case 1: sub_1401f3860(service, data->m_player08); break;
        case 2: {
            sub_1401f44a0(service, data->m_player08, data->m_extra18, &position);
            break;
        }
        case 3: sub_1401f4000(service, data->m_player08); break;
        case 4: sub_140807190(Quest::g_1415681b8->m_session930, data->m_action0a); break;
        }
    }
    return 1;
}

int NeDbAction::vf05(NetPacketBase* packet) {
    XG::MonitorLock lock(m_monitor08);
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04))
        return 0;
    const DbActionReqData* request = static_cast<const DbActionReqData*>(packet->GetData());
    if (!request) return 0;
    DbActionNtcData data;
    data.m_head.SetSession(g_14157f0b0->m_session50);
    data.m_head.m_sequence04 = NextSequence();
    data.m_player08 = request->m_player08;
    data.m_action0a = request->m_action0a;
    data.m_kind0b = request->m_kind0b;
    data.m_position0c[0] = request->m_position0c[0];
    data.m_position0c[1] = request->m_position0c[1];
    data.m_position0c[2] = request->m_position0c[2];
    data.m_extra18 = request->m_extra18;
    m_notices60.push_back(data);
    return 1;
}

void NeDbAction::Queue(int action, unsigned int player, int kind,
                       float x, float y, float z, int extra) {
    XG::MonitorLock lock(m_monitor08);
    if (!g_14157f0b0->IsConnected() || player > 13) return;
    DbActionReqData data;
    data.m_head.SetSession(g_14157f0b0->m_session50);
    data.m_head.m_sequence04 = NextSequence();
    data.m_player08 = static_cast<unsigned short>(player);
    data.m_action0a = static_cast<unsigned char>(action);
    data.m_kind0b = static_cast<unsigned char>(kind);
    data.m_position0c[0] = x;
    data.m_position0c[1] = y;
    data.m_position0c[2] = z;
    data.m_extra18 = extra;
    m_requests48.push_back(data);
}

void NeDbAction::vf04(Job::HandlePrefix*) {
    for (unsigned int i = 0; i < m_requests48.size(); ++i) {
        DbActionReqData data = m_requests48[i];
        CPacketDbActionReq packet(&data);
        g_14157f0b0->Send(&packet, 2, 1);
    }
    m_requests48.clear();
    for (unsigned int i = 0; i < m_notices60.size(); ++i) {
        DbActionNtcData data = m_notices60[i];
        CPacketDbActionNtc packet(&data);
        g_14157f0b0->Send(&packet, 4, 1);
    }
    m_notices60.clear();
}

}}}
