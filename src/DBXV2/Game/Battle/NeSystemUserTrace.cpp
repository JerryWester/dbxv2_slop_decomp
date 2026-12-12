#include "Game/Battle/NeSystemUserTrace.h"

void sub_1406a3b90();
void sub_1406a3f20();

namespace XG {
namespace Game {
namespace Battle {

// GUESS: name. Scoped reference to the save data, as in LobbyMenu.
struct UserTraceSaveReference {
    UserTraceSaveReference() { sub_1406a3b90(); }
    ~UserTraceSaveReference() { sub_1406a3f20(); }
};

// Save data (dat_14158d110). GUESS: names.
struct UserTraceSaveItem {
    unsigned long long Func1407307c0();
};
struct UserTraceSave {
    unsigned char m_unknown0000[0x6530];
    unsigned long long m_value6530;
    unsigned char m_unknown6538[0x72c0 - 0x6538];
    UserTraceSaveItem m_item72c0;
};
extern UserTraceSave* g_14158d110;

NeSystemUserTrace::NeSystemUserTrace() {
    vf01();
}

int NeSystemUserTrace::GetPacketType() {
    return 0x6a;
}

unsigned long long NeSystemUserTrace::GetFirst(signed char session) {
    if (session < 0 || m_traces48.size() <= static_cast<size_t>(session)) {
        return ~0ull;
    }
    return m_traces48[session].m_value00;
}

unsigned long long NeSystemUserTrace::GetSecond(signed char session) {
    if (session < 0 || m_traces48.size() <= static_cast<size_t>(session)) {
        return ~0ull;
    }
    return m_traces48[session].m_value08;
}

// Keeps the first values that each connected player sends.
int NeSystemUserTrace::vf06(NetPacketBase* packet) {
    if (packet->GetType() != 0x6a) {
        return 0;
    }
    const SystemUserTraceData* data = Accept(packet);
    int session = data->m_head.m_session02;
    if (g_14157f0b0->IsSessionActive(session)) {
        Trace trace;
        trace.m_value00 = data->m_value08;
        trace.m_value08 = data->m_value10;
        m_traces48.insert(std::make_pair(static_cast<signed char>(session), trace));
    }
    return 1;
}

void NeSystemUserTrace::Update() {
    switch (m_state5c) {
    case 0: {
        UserTraceSaveReference reference;
        unsigned long long value10 = g_14158d110->m_value6530;
        unsigned long long value08 = g_14158d110->m_item72c0.Func1407307c0();
        Send(value08, value10);
        m_state5c = 1;
        break;
    }
    case 1: {
        int players = 0;
        int received = 0;
        for (int i = 0; i < kSessionCount; ++i) {
            if (!g_14157f0b0->IsSessionActive(i) || i == g_14157f0b0->m_session50) {
                continue;
            }
            ++players;
            if (m_traces48.count(i)) {
                ++received;
            }
        }
        if (players == received) {
            m_complete58 = 1;
            m_state5c = 2;
        }
        break;
    }
    }
}

CPacketSystemUserTrace::CPacketSystemUserTrace(const SystemUserTraceData* data)
    : NetPacketBase(data, sizeof(SystemUserTraceData)) {
}

CPacketSystemUserTrace* CPacketSystemUserTrace::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketSystemUserTrace(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
