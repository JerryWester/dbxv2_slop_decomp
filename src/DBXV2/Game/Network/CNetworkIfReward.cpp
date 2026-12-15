#include "Game/Network/CNetworkIfReward.h"
#include "XG/HeapManager.h"

// Existing source/header evidence identifies the scoped save reference.
void sub_1406a3b90();
void sub_1406a3f20();
namespace XG { namespace Game { namespace Network {
// External ABI views only. No provider body has been reviewed or implemented.
struct IfRewardListenerService {
    void Register(Agent::Client::IInformationListener* listener);
    void Unregister(Agent::Client::IInformationListener* listener);
};
struct IfRewardSaveRoot {
    unsigned char m_opaque[0x7db0];
    IfRewardListenerService m_service7db0;
};
extern IfRewardSaveRoot* g_if_reward_save_root;
extern CNetworkIfReward* g_network_if_reward;
struct IfRewardSaveReference {
    IfRewardSaveReference() { sub_1406a3b90(); }
    ~IfRewardSaveReference() { sub_1406a3f20(); }
};

inline CNetworkIfReward::CNetworkIfReward()
    : m_state10(0), m_opaque14(0), m_storage18(), m_storage30(),
      m_opaque48(0), m_opaque50(0), m_opaque58(0), m_state5c(0) {
    m_storage18.Initialize();
    m_storage30.Initialize();
    IfRewardSaveReference reference;
    g_if_reward_save_root->m_service7db0.Register(this);
}

inline CNetworkIfReward::~CNetworkIfReward() {
    IfRewardSaveReference reference;
    g_if_reward_save_root->m_service7db0.Unregister(this);
    m_state10 = 0;
    m_state5c = 0;
}

void CNetworkIfReward::Create() {
    if (g_network_if_reward) {
        delete g_network_if_reward;
        g_network_if_reward = nullptr;
    }
    g_network_if_reward = XG_NEW CNetworkIfReward;
}
}}}
