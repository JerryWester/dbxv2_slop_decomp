#include "Game/Network/CNetworkBNIDLink.h"
#include "XG/HeapManager.h"

void sub_1406a3b90();
void sub_1406a3f20();
namespace XG { namespace Game { namespace Network {
// External receiver/data views only. No registration/removal provider body.
struct BNIDListenerService {
    void Register(Agent::Client::ILoginListener* listener);
    void Remove(Agent::Client::ILoginListener* listener);
};
struct BNIDSaveRoot {
    unsigned char m_opaque[0x72f0];
    BNIDListenerService m_service72f0;
};
extern BNIDSaveRoot* g_bnid_save_root;
extern CNetworkBNIDLink* g_network_bnid_link;
struct BNIDSaveReference {
    BNIDSaveReference() { sub_1406a3b90(); }
    ~BNIDSaveReference() { sub_1406a3f20(); }
};

inline CNetworkBNIDLink::CNetworkBNIDLink()
    : m_state10(0), m_opaque14(0), m_opaque18(0), m_opaque20(0),
      m_opaque28(0), m_data30() {
    BNIDSaveReference reference;
    g_bnid_save_root->m_service72f0.Register(this);
}

inline CNetworkBNIDLink::~CNetworkBNIDLink() {
    BNIDSaveReference reference;
    g_bnid_save_root->m_service72f0.Remove(this);
    m_state10 = 0;
}

void CNetworkBNIDLink::Create() {
    if (g_network_bnid_link) {
        delete g_network_bnid_link;
        g_network_bnid_link = nullptr;
    }
    g_network_bnid_link = XG_NEW CNetworkBNIDLink;
}
}}}
