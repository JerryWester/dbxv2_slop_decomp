#include "Game/Network/CNetworkSTPMedal.h"

void sub_1406a3b90();
void sub_1406a3f20();
namespace XG { namespace Game { namespace Network {
struct StpListenerService {
    void Register(Agent::Client::IInformationListener* listener);
    void Unregister(Agent::Client::IInformationListener* listener);
};
struct StpSaveRoot {
    unsigned char m_opaque[0x7db0];
    StpListenerService m_service7db0;
};
extern StpSaveRoot* g_stp_save_root;
struct StpSaveReference {
    StpSaveReference() { sub_1406a3b90(); }
    ~StpSaveReference() { sub_1406a3f20(); }
};
CNetworkSTPMedal::CNetworkSTPMedal() {
    m_state10 = 0;
    m_opaque14 = 0;
    m_word18 = 0;
    m_word20 = 0;
    m_word28 = 0;
    m_composite30.m_word00 = 0;
    m_composite30.m_sequence08.m_word08 = m_composite30.m_sequence08.m_word00;
    m_composite30.m_word20 = 0;
    m_composite30.m_word28 = 0;
    m_composite30.m_word30 = 0;
    m_composite68.m_word00 = 0;
    m_composite68.m_word08 = 0;
    m_composite68.m_sequence10.m_word08 = m_composite68.m_sequence10.m_word00;
    m_texts90.m_narrow.clear();
    m_texts90.m_wide.clear();
    m_wordd0 = 0;
    m_wordd8 = 0;
    m_worde0 = 0;
    m_worde8 = 0;
    m_wordf0 = 0;
    m_statef8 = 0;
    StpSaveReference reference;
    g_stp_save_root->m_service7db0.Register(this);
}
inline CNetworkSTPMedal::~CNetworkSTPMedal() {
    StpSaveReference reference;
    g_stp_save_root->m_service7db0.Unregister(this);
    m_state10 = 0;
    m_statef8 = 0;
}
}}}
