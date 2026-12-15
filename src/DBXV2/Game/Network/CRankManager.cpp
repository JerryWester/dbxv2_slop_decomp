#include "Game/Network/CRankManager.h"
#include "XG/Heap.h"
#include "XG/HeapManager.h"
#include <cstring>

namespace XG { namespace Game { namespace Network {
extern CRankManager* g_rank_manager;
inline CRankManager::CRankManager() {
    std::memset(m_zeroed88, 0, sizeof(m_zeroed88));
    Cleanup();  // shared lifetime boundary; native body stays unread
}
inline CRankManager::~CRankManager() {
    Cleanup();
}
void CRankManager::Create() {
    if (g_rank_manager) {
        delete g_rank_manager;
        g_rank_manager = nullptr;
    }
    g_rank_manager = XG_NEW CRankManager;
}
}}}
