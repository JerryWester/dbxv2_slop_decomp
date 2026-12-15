#include "Game/Network/CLeaderboard.h"
#include "XG/Heap.h"
#include "XG/HeapManager.h"
#include <algorithm>

namespace XG { namespace Game { namespace Network {
extern CLeaderboard* g_leaderboard;

inline CLeaderboard::CLeaderboard() {
    m_opaqueB8 = 0;
    Cleanup();
    std::fill(m_opaque158, m_opaque158 + 10, 10u);
}

inline CLeaderboard::~CLeaderboard() {
    Cleanup();
}

void CLeaderboard::Cleanup() {
    RequestStop(0);
    Wait(0);
    m_opaqueC0 = 0;
    m_opaqueC8 = 0;
    m_opaqueD0 = 0;
    m_opaqueD8 = 0;
    m_opaqueE0 = 0;
    m_opaqueE8 = 0;
    m_opaqueF0 = 0;
    m_opaqueF8 = 0;
    m_opaque100 = 0;
    m_opaque108 = 0;
    m_opaque140 = 0;
    m_opaque148 = 0;
    m_opaque150 = 0;
    m_opaque10C = 0xffffffffu;
    SetProc(&CLeaderboard::StoredProc1F580);
}

void CLeaderboard::Create() {
    if (g_leaderboard) {
        delete g_leaderboard;
        g_leaderboard = nullptr;
    }
    g_leaderboard = XG_NEW CLeaderboard;
}
}}}
