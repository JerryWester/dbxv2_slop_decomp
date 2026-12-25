#include "Game/Lobby/CRandom.h"
#include "Game/Lobby/CLobbyNpcManager.h"
#include "XG/TimeBase.h"

namespace XG { namespace Game { namespace Lobby {

extern int g_random_table_141588300[128];

CRandom::CRandom() : m_monitor08(0) {
    const unsigned int seed = static_cast<unsigned int>(GetTimeBaseCount());
    m_random30.SetSeed(seed);
}

void CRandom::FillTable() {
    int* entry = g_random_table_141588300;
    for (int i = 0; i < 128; ++i) *entry++ = GetInt();
}

float CRandom::GetFloat() {
    if (s_instance == nullptr) return 0.0f;
    s_instance->m_monitor08.Lock();
    const float value = GetInstance()->m_random30.GetFlt();
    GetInstance()->m_monitor08.Unlock();
    return value;
}

int CRandom::GetInt() {
    if (s_instance == nullptr) return 0;
    s_instance->m_monitor08.Lock();
    const int value = GetInstance()->m_random30.GetInt();
    GetInstance()->m_monitor08.Unlock();
    return value;
}

// Views of three classes that are not read; only their sizes are known here. Names from the RTTI.
class LobbyFriendshipManager : public CSingleton<LobbyFriendshipManager> {
public:
    LobbyFriendshipManager();  // 0x1403f0400
    ~LobbyFriendshipManager() override;

private:
    unsigned char m_unk08[0x620];
};

class CLobbyCheFriendshipGaugeMenu : public CSingleton<CLobbyCheFriendshipGaugeMenu> {
public:
    CLobbyCheFriendshipGaugeMenu();  // 0x1403c4b80
    ~CLobbyCheFriendshipGaugeMenu() override;

private:
    unsigned char m_unk08[0x60];  // CProc is a second base
};

class CLobbyRadioPrivate : public CSingleton<CLobbyRadioPrivate> {
public:
    CLobbyRadioPrivate();  // 0x1404116b0
    ~CLobbyRadioPrivate() override;

private:
    unsigned char m_unk08[0x58];
};

// Their users are not part of the unit.
template CLobbyNpcManager* CSingleton<CLobbyNpcManager>::GetInstance();
template void CSingleton<CLobbyNpcManager>::CreateInstance();
template LobbyFriendshipManager* CSingleton<LobbyFriendshipManager>::GetInstance();
template void CSingleton<LobbyFriendshipManager>::CreateInstance();
template CLobbyCheFriendshipGaugeMenu* CSingleton<CLobbyCheFriendshipGaugeMenu>::GetInstance();
template void CSingleton<CLobbyCheFriendshipGaugeMenu>::CreateInstance();
template CLobbyRadioPrivate* CSingleton<CLobbyRadioPrivate>::GetInstance();

}}}  // namespace XG::Game::Lobby
