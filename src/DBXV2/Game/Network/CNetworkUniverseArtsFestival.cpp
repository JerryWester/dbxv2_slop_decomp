#include "Game/Network/CNetworkUniverseArtsFestival.h"

void sub_1406a3b90();
void sub_1406a3f20();
namespace XG { namespace Game { namespace Network {
struct FestivalListenerService {
    void Register(Agent::Client::IInformationListener* listener);
    void Unregister(Agent::Client::IInformationListener* listener);
};
struct FestivalSaveRoot {
    unsigned char m_opaque[0x7db0];
    FestivalListenerService m_service7db0;
};
extern FestivalSaveRoot* g_festival_save_root;
struct FestivalSaveReference {
    FestivalSaveReference() { sub_1406a3b90(); }
    ~FestivalSaveReference() { sub_1406a3f20(); }
};
CNetworkUniverseArtsFestival::CNetworkUniverseArtsFestival() {
    m_state10 = 0;
    m_opaque14 = 0;
    m_word78 = 0;
    m_worde0 = 0;
    m_state120 = 0;
    m_sequence128.m_word08 = m_sequence128.m_word00;
    m_word140 = 0;
    m_word1b8 = 0;
    m_state1e0 = 0;
    m_sequence1e8.m_end = m_sequence1e8.m_begin;
    m_state200 = 0;
    m_sequence208.m_end = m_sequence208.m_begin;
    m_state220 = 0;
    m_state260 = 0;
    m_state2e0 = 0;
    m_word360 = 0;
    m_word39c = 0;
    m_word3a0 = 0;
    m_word3a4 = 0;
    m_state3a8 = 0;
    FestivalSaveReference reference;
    g_festival_save_root->m_service7db0.Register(this);
}
inline CNetworkUniverseArtsFestival::~CNetworkUniverseArtsFestival() {
    FestivalSaveReference reference;
    g_festival_save_root->m_service7db0.Unregister(this);
    m_state10 = 0;
    m_state3a8 = 0;
}
}}}
