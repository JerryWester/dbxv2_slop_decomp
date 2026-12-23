#include "Game/Lobby/CLobbyTutorial.h"

#include "Game/Menu/OggyBaseSe.h"  // before Drv.h, whose windows.h defines interface

#include "Drv/Drv.h"
#include "Game/Common/Pad/CSystem.h"

namespace XG {
namespace Game {
namespace Menu {

// The three screens; only what the lobby uses. GUESS: all names below the classes.
struct TutorialParam {
    // GUESS: a pointer with a number that belongs to it; the copies are cleared one by one.
    struct Item {
        Item() : m_unk00(nullptr), m_unk08(0) {}

        void* m_unk00;
        int m_unk08;
    };

    TutorialParam() : m_id(0), m_unk04(0), m_unk18(0), m_unk1c(0) {}

    int m_id;
    int m_unk04;
    Item m_unk08;
    int m_unk18;
    int m_unk1c;
    Item m_unk20;
};

// RTTI, vtable 0x1410d4e80.
class Tutorial : public OggyBaseSe {
public:
    Tutorial(const TutorialParam& param);         // 0x140610fa0
    virtual ~Tutorial();                          // 0x1406112e0
    virtual void vf18(float elapsed, int arg2);  // 0x140613e00

private:
    unsigned char m_unk1f0[0x510 - 0x1f0];
};
static_assert(sizeof(Tutorial) == 0x510, "Tutorial size");

// RTTI, vtable 0x1410d6750.
class CSTutorialList : public OggyBaseSe {
public:
    CSTutorialList(int arg);    // 0x1406144f0
    virtual ~CSTutorialList();  // 0x140614600

    // The page that is open on top of the list.
    struct Page {
        unsigned char m_unk000[0x1f4];
        int m_id1f4;
    };

    unsigned char m_unk1f0[0x858 - 0x1f0];
    Page* m_page858;
    unsigned char m_unk860[0x20];
};
static_assert(sizeof(CSTutorialList) == 0x880, "CSTutorialList size");

// RTTI, vtable 0x1410be728.
class CSLobbyHudAnnounce : public OggyBaseSe {
public:
    CSLobbyHudAnnounce();           // 0x140578f40
    virtual ~CSLobbyHudAnnounce();  // 0x140579420

    void sub_1405799c0(const wchar_t* text0, const wchar_t* text1, const wchar_t* text2, int arg4, int arg5);
    void sub_140579980();  // GUESS: starts to close
    int sub_140579840();   // GUESS: whether it has closed

private:
    unsigned char m_unk1f0[0x350 - 0x1f0];
};
static_assert(sizeof(CSLobbyHudAnnounce) == 0x350, "CSLobbyHudAnnounce size");

}  // namespace Menu

namespace Lobby {

CLobbyTutorial::CLobbyTutorial() : m_page(nullptr), m_list(nullptr), m_announce(nullptr), m_hold_time(0.0f), m_held(0.0f) {
    m_is_done = 0;
    m_id = 0;
}

inline CLobbyTutorial::~CLobbyTutorial() {
    if (m_page != nullptr) {
        delete m_page;
        m_page = nullptr;
    }
    if (m_list != nullptr) {
        delete m_list;
        m_list = nullptr;
    }
    if (m_announce != nullptr) {
        delete m_announce;
        m_announce = nullptr;
    }
}

void CLobbyTutorial::OpenPage(const int& id) {
    m_id = id;
    Menu::TutorialParam param;
    param.m_id = m_id;
    m_page = XG_NEW Menu::Tutorial(param);
    m_is_done = 0;
}

void CLobbyTutorial::OpenList() {
    m_id = kIdList;
    m_list = XG_NEW Menu::CSTutorialList(0);
    m_is_done = 0;
}

void CLobbyTutorial::OpenAnnounce(const wchar_t* text, float time) {
    m_id = kIdAnnounce;
    m_announce = XG_NEW Menu::CSLobbyHudAnnounce();
    m_announce->sub_1405799c0(L"", L"", text, 0, -1);
    m_hold_time = time;
    m_held = 0.0f;
    m_is_done = 0;
}

void CLobbyTutorial::Draw(Eva::EmDrawContext* context) {
    if (m_page != nullptr) {
        m_page->vf11(context);
    } else if (m_list != nullptr) {
        m_list->vf11(context);
    } else if (m_announce != nullptr) {
        m_announce->vf11(context);
    }
}

int CLobbyTutorial::IsOpen() const {
    int is_open = (m_list != nullptr) | (m_announce != nullptr);
    if (m_page != nullptr) is_open = 1;
    return is_open;
}

int CLobbyTutorial::IsAnnounceHeld() const {
    if (m_held > 0.0f && m_held < m_hold_time * 2.0f) return m_announce != nullptr;
    return 0;
}

void CLobbyTutorial::Update(const float& elapsed) {
    if (m_page != nullptr) {
        m_page->vf18(elapsed, 1);
        if (m_page->IsSuspended()) m_is_done = 1;
    } else if (m_list != nullptr) {
        m_list->vf09(elapsed);
        if (m_list->IsSuspended()) m_is_done = 1;
    } else if (m_announce != nullptr) {
        m_announce->vf09(elapsed);
        if (m_announce->vf07()) {
            // The button has to be held, then released to close the announcement.
            const float hold_time = m_hold_time;
            const float end_time = hold_time + hold_time;
            const int key = Drv::Keybd::GetKeyState(0x0f);
            const int is_held = (Common::Pad::GetInput().buttons & 0x08000000) || key;
            if (m_held < hold_time) {
                if (is_held) {
                    m_held += elapsed;
                    if (hold_time < m_held) m_held = hold_time;
                } else {
                    m_held = 0.0f;
                }
            } else if (m_held < end_time) {
                if (!is_held) {
                    m_announce->sub_140579980();
                    m_held = end_time;
                }
            } else if (m_announce->sub_140579840()) {
                m_is_done = 1;
            }
        }
    }
}

int CLobbyTutorial::GetId() const {
    if (m_list != nullptr && m_list->m_page858 != nullptr) return m_list->m_page858->m_id1f4;
    return m_id;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
