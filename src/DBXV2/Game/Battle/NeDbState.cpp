#include "Game/Battle/NeDbState.h"
#include "Game/Battle/Core/MainSystem.h"
#include "Game/Common/FrameTiming.h"
#include "Eva/EmMath.h"

namespace XG { namespace Game {

namespace Quest {
int sub_140816010();  // participating player count
}

namespace Battle {

extern Core::MainSystem* g_1415681c0;
extern NeNetworkManager* g_14157f0b0;

// Observed quest-system field only (same global as Quest::g_1415681b8).
struct DbStateQuestSystem {
    unsigned char m_unknown000[0x920];
    void* m_db920;  // borrowed, unidentified quest DB handler
};
extern DbStateQuestSystem* g_1415681b8;

// Opaque caller ABIs of unrecovered services.
struct DbStateBall {
    unsigned char m_unknown000[0x240];
    int m_count240;
};
DbStateBall* sub_1401f3c60(void* service, int ball);
void* sub_140337380(DbStateBall* ball, int index);
void sub_14032e880(void* effect, const Eva::EmMatrix* matrix, float delta, int flag);
void sub_140801af0(void* handler, int ball, const Eva::EmVector* position);

NeDbState::NeDbState() {
    vf01();
    m_pending50.ClearSequences();
    std::memset(m_shared1a0.m_states00, 0, sizeof(m_shared1a0));
    m_shared1a0.m_unknown284 = 0;
    m_phase428 = 0;
}

int NeDbState::GetPacketType() { return 0x3b; }

int NeDbState::IsSettled() {
    if (g_14157f0b0->IsConnected() && m_phase428 != 0)
        return m_phase428 == 2;
    return 1;
}

int NeDbState::vf06(NetPacketBase* packet) {
    if (!g_14157f0b0->IsConnected()) return 0;
    const DbStateData* data = CPacketDbState::GetBody(packet);
    unsigned int ball = data->m_ball08;
    if (ball >= 7) return 0;
    NeNetworkManager* network = g_14157f0b0;
    char session = data->m_head.m_session02;
    switch (data->m_state18) {
    case 1: {
        DbStateData& state = m_shared1a0.m_states00[ball];
        if (state.m_state18 != 0) break;
        state = *data;
        state.m_state18 = 2;
        m_phase428 = 1;
        m_shared1a0.m_rows0c4[session].Reset();
        m_pending50.m_items[ball].m_sequence24 =
            static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04;
        Eva::EmVector position;
        position.x = data->m_x0c;
        position.y = data->m_y10;
        position.z = data->m_z14;
        position.w = 1.0f;
        Core::MainSystem* world = g_1415681c0;
        void* service = world ? world->m_db4a70 : nullptr;
        if (!service) return 0;
        DbStateBall* object = sub_1401f3c60(service, ball);
        if (object) {
            float delta = Common::GetFrameDelta();
            Eva::EmMatrix matrix = Eva::EmMathConst::mIdentity;
            matrix.m[3][0] = position.x;
            matrix.m[3][2] = position.z;
            matrix.m[3][1] = position.y;
            for (int i = 0; i < object->m_count240; ++i) {
                void* effect = sub_140337380(object, i);
                if (effect) sub_14032e880(effect, &matrix, delta, 0);
            }
        }
        if (data->m_notify0a == 1 && g_1415681b8->m_db920)
            sub_140801af0(g_1415681b8->m_db920, ball, &position);
        return 1;
    }
    case 2: {
        m_shared1a0.m_rows0c4[session].m_ball00[ball] = 1;
        if (!network->IsHost()) break;
        int settled = 1;
        for (unsigned int i = 0; i < network->Func1401fd820(); ++i) {
            if (!network->Func1401fd9c0(i) && network->m_session50 != i &&
                m_shared1a0.m_rows0c4[i].m_ball00[ball] == 0)
                settled = 0;
        }
        if (!settled) break;
        m_shared1a0.m_states00[ball].m_state18 = 3;
        return 1;
    }
    case 3:
        m_shared1a0.m_rows0c4[session].m_ball00[ball] = 1;
        m_shared1a0.m_states00[ball].m_state18 = 3;
        return 1;
    }
    return 1;
}

void NeDbState::Clear(int all) {
    m_phase428 = 0;
    if (!all) {
        for (int ball = 0; ball < 7; ++ball) {
            for (int i = 0; i < Quest::sub_140816010(); ++i) {
                m_shared1a0.m_rows0c4[i].m_ball00[ball] = 0;
                m_shared1a0.m_rows0c4[i].Reset();
            }
        }
    } else {
        std::memset(m_shared1a0.m_states00, 0, sizeof(m_shared1a0));
        m_shared1a0.m_unknown284 = 0;
    }
}

void NeDbState::vf04(Job::HandlePrefix*) {
    if (!g_14157f0b0->IsConnected()) return;
    NeNetworkManager* network = g_14157f0b0;
    int settled = 1;
    if (network->IsHost()) {
        for (int ball = 0; ball < 7; ++ball) {
            DbStatePending& pending = m_pending50.m_items[ball];
            if (!pending.m_active00) continue;
            DbStateData data;
            data.m_head.SetSession(network->GetLocalPlayer());
            data.m_head.m_sequence04 = pending.m_sequence24;
            data.m_ball08 = static_cast<unsigned short>(ball);
            data.m_notify0a = pending.m_notify20;
            data.m_x0c = pending.m_position10[0];
            data.m_y10 = pending.m_position10[1];
            data.m_z14 = pending.m_position10[2];
            data.m_state18 = 1;
            m_shared1a0.m_states00[ball] = data;
            for (int i = 0; i < Quest::sub_140816010(); ++i)
                m_shared1a0.m_rows0c4[i].Reset();
            CPacketDbState packet(&data);
            network->Send(&packet, 3, 1);
            pending.Reset();
        }
    }
    Func1402108d0();
    if (m_phase428 != 1) return;
    NeNetworkManager* manager = g_14157f0b0;
    manager->GetLocalPlayer();
    if (manager->IsHost()) {
        for (int ball = 0; ball < 7; ++ball) {
            for (int i = 0; i < Quest::sub_140816010(); ++i) {
                if (!manager->Func1401fd9c0(i) && i != manager->m_session50) {
                    unsigned short state = m_shared1a0.m_states00[ball].m_state18;
                    if (state != 0 && state != 3) settled = 0;
                }
            }
        }
    } else {
        for (int ball = 0; ball < 7; ++ball) {
            unsigned short state = m_shared1a0.m_states00[ball].m_state18;
            if (state != 0 && state != 3) settled = 0;
        }
    }
    if (settled) m_phase428 = 2;
}

}}}
