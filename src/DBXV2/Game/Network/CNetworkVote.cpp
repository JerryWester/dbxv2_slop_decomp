#include "Game/Network/CNetworkVote.h"
#include "XG/HeapManager.h"

// Existing source/header evidence identifies the scoped save reference.
void sub_1406a3b90();
void sub_1406a3f20();
namespace XG { namespace Game { namespace Network {
// External ABI views only. No provider body has been reviewed or implemented.
struct VoteListenerService {
    void Register(Agent::Client::IInformationListener* listener);
    void Unregister(Agent::Client::IInformationListener* listener);
};
struct VoteSaveRoot {
    unsigned char m_opaque[0x7db0];
    VoteListenerService m_service7db0;
};
extern VoteSaveRoot* g_vote_save_root;
extern CNetworkVote* g_network_vote;
struct VoteSaveReference {
    VoteSaveReference() { sub_1406a3b90(); }
    ~VoteSaveReference() { sub_1406a3f20(); }
};

inline CNetworkVote::CNetworkVote()
    : m_storage18(), m_storage30() {
    m_state10 = 0;
    m_opaque14 = 0;
    m_opaque48 = 0;
    m_opaque50 = 0;
    m_storage18.Initialize();
    m_opaque58 = 0;
    m_opaque60 = 0;
    m_state68 = 0;
    VoteSaveReference reference;
    g_vote_save_root->m_service7db0.Register(this);
}

inline CNetworkVote::~CNetworkVote() {
    VoteSaveReference reference;
    g_vote_save_root->m_service7db0.Unregister(this);
    m_state10 = 0;
    m_state68 = 0;
}

void CNetworkVote::Create() {
    if (g_network_vote) {
        delete g_network_vote;
        g_network_vote = nullptr;
    }
    g_network_vote = XG_NEW CNetworkVote;
}
}}}
