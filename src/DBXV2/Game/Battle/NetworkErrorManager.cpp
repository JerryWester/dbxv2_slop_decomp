#include "Game/Battle/NetworkErrorManager.h"
#include "Game/Menu/RoomControl.h"
#include "Job/Functor.h"
#include <cstring>
#include <string>
#include <vector>

namespace XG {
namespace Job {

inline Helper::~Helper() {
    Clear();
}

}  // namespace Job

namespace Netlite {
// GUESS: view. 0x150-byte room member record; the copy constructor
// 0x140770e00 and destructor 0x1407710b0 are out of line.
class RoomUserInfo {
public:
    RoomUserInfo(const RoomUserInfo& other);  // 0x140770e00
    ~RoomUserInfo();                          // 0x1407710b0
    int GetUserId() const;                    // ICF 0x140043140: +0x08
private:
    virtual void vf00();
    unsigned char m_data08[0x148];
};
}  // namespace Netlite

namespace Game {
namespace Battle {

// GUESS: names. Network manager singleton (constructor 0x1401fd2d0 stores
// itself to dat_14157f0b0); only the player list and the +0x64 mask are used.
class NetworkManager : public Singleton<NetworkManager> {
public:
    Menu::RoomPlayerList* GetPlayerList();  // sub_1401fd800: service slot 41
    unsigned char m_unknown08[0x5c];
    unsigned int m_error_mask64;            // +0x64
};

// GUESS: names. Battle-system view (dat_1415681c0).
struct BattleMessageLog {
    const wchar_t* GetText(int group, const char* key);  // sub_1401b50f0
    void Post(const wchar_t* text);                      // sub_1401b7340
};
struct NetworkErrorBattle {
    unsigned char m_unknown0000[0x4a58];
    BattleMessageLog* m_log4a58;
    unsigned char m_unknown4a60[0x6f28 - 0x4a60];
    int m_mode6f28;
};
extern NetworkErrorBattle* g_1415681c0;

void* sub_1402da3b0();
void sub_1402da480(void* object, int value);
void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);

NetworkErrorManager::NetworkErrorManager()
    : m_state20(0), m_result5c(7), m_done60(0) {
    for (int i = 0; i < 14; ++i) {
        m_flags24[i] = 0;
    }
}

void NetworkErrorManager::Setup() {
    unsigned int mask = NetworkManager::GetInstancePtr()->m_error_mask64;
    for (int i = 0; i < 14; ++i) {
        if (mask & (1 << i)) {
            m_flags24[i] |= 1;
        }
    }
    m_state20 = 2;
}

// PARTIAL: only the GetUser argument moves (edx/rcx) are swapped.
int NetworkErrorManager::GetUserIdAt(unsigned int index) {
    if (index < NetworkManager::GetInstancePtr()->GetPlayerList()->GetCount()) {
        Netlite::RoomUserInfo info(*NetworkManager::GetInstancePtr()->GetPlayerList()->GetUser(index));
        return info.GetUserId();
    }
    return 0;
}

int NetworkErrorManager::IsDisconnected() {
    if (!Menu::sub_14076b3f0() || Menu::sub_14076ac50()->vf10() ||
        !GetUserIdAt(NetworkManager::GetInstancePtr()->GetPlayerList()->GetIndex50()) ||
        !GetUserIdAt(NetworkManager::GetInstancePtr()->GetPlayerList()->GetIndex48())) {
        return 1;
    }
    return 0;
}

int NetworkErrorManager::IsSessionClosed() {
    if (!Menu::sub_14076b3f0() || Menu::sub_14076ac50()->vf27()) {
        return 1;
    }
    return 0;
}

// PARTIAL: behavior and call sequence follow retail, but retail inlines the
// std::string copy constructor and destructor in the loop while v141 /Ob1
// keeps them out of line here (see the unit annotation).
void NetworkErrorManager::Check() {
    if (!Menu::sub_14076b3f0() || Menu::sub_14076ac50()->vf10() ||
        !GetUserIdAt(NetworkManager::GetInstancePtr()->GetPlayerList()->GetIndex50()) ||
        !GetUserIdAt(NetworkManager::GetInstancePtr()->GetPlayerList()->GetIndex48())) {
        m_state20 = 3;
        return;
    }
    NetworkErrorBattle* battle = g_1415681c0;
    if (battle == nullptr) {
        return;
    }
    BattleMessageLog* log = battle->m_log4a58;
    if (battle->m_mode6f28 == 1 || log == nullptr) {
        return;
    }
    std::vector<Menu::RoomPlayerList::LeftUser>* users =
        NetworkManager::GetInstancePtr()->GetPlayerList()->GetLeftUsers();
    int count = static_cast<int>(users->size());
    for (unsigned int i = 0; i < static_cast<unsigned int>(count); ++i) {
        int flag = (*users)[i].flag;
        std::string name = (*users)[i].name;
        wchar_t wide_name[64];
        memset(wide_name, 0, sizeof(wide_name));
        Menu::sub_1402aaf50(wide_name, 64, name.c_str(), static_cast<int>(name.size()));
        const wchar_t* format = log->GetText(0, flag ? "BHD_MSG_03_000" : "BHD_MSG_01_000");
        if (format) {
            wchar_t text[256];
            memset(text, 0, sizeof(text));
            sub_1402ab5d0(text, 256, format, wide_name);
            log->Post(text);
        }
    }
    if (Menu::sub_14076b3f0()) {
        Menu::sub_14076ac50()->vf53(1);
    }
}

// Retail has no RegisterJob call here: the functor allocation, queue
// submission and list push_back appear inline (the 16-byte member pointer is
// built before the queue lookup, as for a right-to-left argument list).
void NetworkErrorManager::Start() {
    Clear();
    Job::Functor<NetworkErrorManager>::Callback callback = &NetworkErrorManager::Update;
    Job::QueuePrefix* queue = Menu::sub_1402c8c40(Menu::g_141568168, 4);
    Job::HandlePrefix* job = queue->Submit(XG_NEW Job::Functor<NetworkErrorManager>(this, callback), nullptr);
    if (job) {
        m_jobs.push_back(job);
    }
    m_state20 = 1;
}

void NetworkErrorManager::Stop() {
    Clear();
}

void NetworkErrorManager::Update(Job::HandlePrefix*) {
    switch (m_state20) {
    case 1:
        Setup();
        break;
    case 2:
        Check();
        break;
    case 3:
        m_state20 = 4;
        if (Menu::sub_14076b3f0()) {
            m_result5c = Menu::sub_14076ac50()->vf11();
        } else {
            m_result5c = 0;
        }
        sub_1402da480(sub_1402da3b0(), 1);
        m_done60 = 1;
        break;
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
