#include "Game/Network/CTtlRankManager.h"
#include "XG/Heap.h"
#include "XG/HeapManager.h"
#include <cstring>

namespace XG { namespace Game { namespace Network {
extern CTtlRankManager* g_ttl_rank_manager;
inline CTtlRankManager::CTtlRankManager() {
    std::memset(m_zeroed88, 0, sizeof(m_zeroed88));
    Cleanup();  // shared lifetime boundary; native body stays unread
}
inline CTtlRankManager::~CTtlRankManager() {
    Cleanup();
}
void CTtlRankManager::Create() {
    if (g_ttl_rank_manager) {
        delete g_ttl_rank_manager;
        g_ttl_rank_manager = nullptr;
    }
    g_ttl_rank_manager = XG_NEW CTtlRankManager;
}
}}}
