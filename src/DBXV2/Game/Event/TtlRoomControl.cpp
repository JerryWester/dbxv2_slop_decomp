#include "Game/Event/TtlRoomControl.h"
#include "Game/Menu/MenuListenerJob.h"
#include "XG/Heap.h"
#include <string.h>

// The slot array uses the shared out-of-line string constructor and destructor.
namespace std {
extern template basic_string<wchar_t>::~basic_string();
}

namespace XG {
namespace Game {
namespace Event {

extern void* g_1415681f0;

// GUESS: names. Top-menu manager (dat_1415681d0) with a controller at +0x630.
struct TtlRoomController {
    void Func8D4810(int enabled);  // sub_1408d4810
};
struct TtlRoomMenuMain {
    unsigned char m_pad00[0x630];
    TtlRoomController* m_controller630;  // +0x630
};
extern TtlRoomMenuMain* g_1415681d0;  // dat_1415681d0
extern void sub_140656490(RoomOwnedObj* obj, int a, int b, int c);
extern void sub_140363bf0(void* handle);
extern void sub_140364350(void* mgr, int id);

TtlRoomControl::TtlRoomControl() {
    m_ptrs398[0] = nullptr;
    m_ptrs398[1] = nullptr;
    m_ptrs398[2] = nullptr;
    m_ptrs398[3] = nullptr;
    m_unk3d0 = 0;
    memset(m_name3d4, 0, sizeof(m_name3d4));
    m_unk468 = nullptr;
    m_unk5b8 = nullptr;
    m_unk470 = nullptr;
    m_slots.Reset();
    memset(m_unk500, 0, sizeof(m_unk500));
    m_unk518 = nullptr;
    m_unk520 = nullptr;
    m_unk580 = nullptr;
    m_unk570 = 0;
    m_unk578 = nullptr;
    m_unk588 = 0;
    m_unk58c = 0;
    m_unk590 = 0;
    m_unk594 = 0;
    m_unk598 = nullptr;
    m_unk5d0 = 0;
    if (Menu::sub_14076b3f0() && !Menu::sub_14076ac50()->vf10() && Menu::sub_14076ac50()->vf39()) {
        Menu::RoomPlayerList* players = Menu::sub_14076ac50()->vf41();
        wchar_t name[0x81];
        Menu::sub_1402aaf50(name, 0x81, players->GetPlayer(players->GetLocalIndex())->GetName(), 0);
        m_sub550 = name;
    }
    m_unk5e8 = nullptr;
    SetState(&TtlRoomControl::StateStart);
    if (m_unk598 != nullptr) {
        delete m_unk598;
        m_unk598 = nullptr;
    }
    m_unk5a0 = 0;
    m_unk5a8 = 0;
    m_unk5b0 = 1;
    m_unk5b4 = 1;
    m_unk5c4 = 0;
    m_unk5c8 = nullptr;
    Menu::RoomSession* session = Menu::g_141568310->GetSession();
    if (!session->TestFlag(0x20) && g_1415681d0->m_controller630 != nullptr) {
        g_1415681d0->m_controller630->Func8D4810(1);
    }
    if (g_1415886d0 != nullptr) {
        delete g_1415886d0;
        g_1415886d0 = nullptr;
    }
    GetTtlVoice();
    GetTtlVoice()->Func3EB300();
    GetTtlVoice()->m_flag14 = 1;
    GetTtlVoice()->Load();
    m_jobs5d8[0] = AddJob(Menu::sub_1402c8c40(Menu::g_141568168, 0x13), this, &TtlRoomControl::UpdateJob, this);
    m_jobs5d8[1] = AddJob(Menu::sub_1402c8c40(Menu::g_141568168, 0x17), this, &TtlRoomControl::DrawJob, this);
}

TtlRoomControl::~TtlRoomControl() {
    Clear();
    memset(m_jobs5d8, 0, sizeof(m_jobs5d8));
    if (m_unk588 != 0) {
        m_unk58c = 0;
        m_unk590 = 0;
        m_unk594 = 0;
        if (m_unk470 != nullptr) {
            sub_140656490(m_unk470, 0, 0, 0);
        }
        m_unk588 = 0;
    }
    Finalize();
    if (m_unk520 != nullptr) {
        delete m_unk520;
        m_unk520 = nullptr;
    }
    if (m_unk598 != nullptr) {
        delete m_unk598;
        m_unk598 = nullptr;
    }
    m_unk5a0 = 0;
    m_unk5a8 = 0;
    m_unk5b0 = 1;
    m_unk5b4 = 1;
    if (m_unk5c8 != nullptr) {
        sub_140363bf0(m_unk5c8);
        m_unk5c8 = nullptr;
    }
    if (m_unk5c4 != 0) {
        sub_140364350(g_1415681f0, 0x20);
        m_unk5c4 = 0;
    }
    if (g_1415886d0 != nullptr) {
        delete g_1415886d0;
        g_1415886d0 = nullptr;
    }
    if (m_unk468 != nullptr) {
        delete m_unk468;
        m_unk468 = nullptr;
    }
    if (m_unk470 != nullptr) {
        delete m_unk470;
        m_unk470 = nullptr;
    }
    if (m_unk5b8 != nullptr) {
        delete m_unk5b8;
        m_unk5b8 = nullptr;
    }
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
