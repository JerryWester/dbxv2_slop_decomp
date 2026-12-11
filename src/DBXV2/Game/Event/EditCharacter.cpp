#include "Game/Event/EditCharacter.h"
#include "XG/Heap.h"
#include "Game/Lobby/CharaPet.h"
#include "Game/Common/FrameTiming.h"
#include "Game/System/UserLog.h"

namespace XG {
namespace Game {
namespace Event {

struct EditGlobalMgr1D0 {
    unsigned char m_pad00[0x38];
    void* m_unk38;
};

extern EditGlobalMgr1D0* g_1415681d0;
extern void* g_1415681f0;
extern void* g_141568230;

extern void sub_140363bf0(void* handle);
extern void sub_140668640(EditGlobalMgr1D0* mgr);
extern void sub_140669700(EditGlobalMgr1D0* mgr, float x, float y, float z);
extern void sub_140668700(EditGlobalMgr1D0* mgr);
extern void sub_140668790(EditGlobalMgr1D0* mgr);
extern void sub_1402c9b80(Common::Message::File* msg);
extern void sub_1404fe860();
extern int sub_140043140(void* mgr);
extern void sub_14017ab20(void* mgr, int val);
extern void sub_140364350(void* mgr, int flag);

EditCharacter::~EditCharacter() {
    if (m_unk68 != nullptr) {
        delete m_unk68;
        m_unk68 = nullptr;
    }
    if (m_unk58 != nullptr) {
        delete m_unk58;
        m_unk58 = nullptr;
    }
    if (m_unk50 != nullptr) {
        delete m_unk50;
        m_unk50 = nullptr;
    }
    if (m_unk38 != nullptr) {
        delete m_unk38;
        m_unk38 = nullptr;
    }
    if (m_unk78 != nullptr) {
        delete m_unk78;
        m_unk78 = nullptr;
    }
    if (m_unk80 != nullptr) {
        delete m_unk80;
        m_unk80 = nullptr;
    }
    if (m_unk40 != nullptr) {
        delete m_unk40;
        m_unk40 = nullptr;
    }
    if (m_unk48 != nullptr) {
        delete m_unk48;
        m_unk48 = nullptr;
    }
    sub_140363bf0(m_unk90);
    sub_140363bf0(m_unk98);
    EditGlobalMgr1D0* mgr = g_1415681d0;
    mgr->m_unk38 = nullptr;
    sub_140668640(mgr);
    sub_140669700(mgr, 0.0f, 0.0f, 0.0f);
    sub_140668700(mgr);
    sub_140668790(mgr);
    Battle::ReleaseCharacterFiles(&m_files);
    sub_1402c9b80(&m_msg_d8);
    sub_1402c9b80(&m_msg_e8);
    sub_1404fe860();
    void* mgr2 = g_141568230;
    if (sub_140043140(mgr2) != 0) {
        sub_14017ab20(mgr2, m_unka8);
    }
    sub_140364350(g_1415681f0, 0x20);
}


// GUESS: the global edit/customize system (g_141568310); GetSub is the folded `this + 8` getter.
struct EditSystemSub {
    void Reset(int index);  // sub_140835160
    // Inline accessor boundary (same object and call shape as TitleMenu::OnList):
    // retail sets up the argument before moving the receiver.
    void ResetTo(int index) { Reset(index); }  // GUESS name
};
struct EditSystem {
    EditSystemSub* GetSub();  // ICF 0x14004b9b0
};
// GUESS: global services whose refresh hook is an empty, folded member (0x14001f580).
struct EditService {
    void Refresh();
};
extern EditSystem* g_141568310;
extern EditService* g_141568330;
extern EditService* g_141568338;
extern bool g_141587e04;

extern void sub_1402ad4c0();
extern int sub_1408282e0();
extern void sub_140828650(int arg);
extern void* sub_140828270();
extern void sub_14007d6e0(void* obj, int arg);
extern int sub_1402b9ad0();
extern void* sub_1404fe960();
extern void sub_1404ff050(void* obj, float delta);

}  // namespace Event

namespace Lobby {
class CLobbyNetServer {
public:
    CLobbyNetServer();  // 0x14047d320
    static CLobbyNetServer* GetInstance() {
        if (s_instance == nullptr) {
            s_instance = XG_NEW CLobbyNetServer();
        }
        return s_instance;
    }
    void Start();  // sub_14047e990
    static CLobbyNetServer* s_instance;
    unsigned char m_data[0xf8];
};
}  // namespace Lobby

namespace Event {

void EditCharacter::Start() {
    g_141568310->GetSub()->ResetTo(-1);
    m_state = &EditCharacter::StateStart;
    System::UserLog::Send(0xe, 0, 0, 0);
    g_141568338->Refresh();
    g_141568330->Refresh();
}

void EditCharacter::Update() {
    (this->*m_state)();
    if (m_unk50 != nullptr) m_unk50->Update(Common::GetFrameDelta());
    if (m_unk58 != nullptr) m_unk58->Update(Common::GetFrameDelta());
    if (m_unk68 != nullptr) m_unk68->Update(Common::GetFrameDelta());
    if (m_unk38 != nullptr) m_unk38->Update(Common::GetFrameDelta());
    if (m_unk78 != nullptr) m_unk78->Update(Common::GetFrameDelta());
    if (m_unk80 != nullptr) m_unk80->Update(Common::GetFrameDelta());
    if (m_unk40 != nullptr) m_unk40->Update(Common::GetFrameDelta());
    if (m_unk48 != nullptr) m_unk48->Update(Common::GetFrameDelta());
    if (sub_1404fe960() != nullptr) {
        sub_1404ff050(sub_1404fe960(), Common::GetFrameDelta());
    }
    EventEditBase08::Update();
}

int EditCharacter::IsFinished() {
    return m_state == &EditCharacter::StateIdle;
}

void EditCharacter::Finish() {
    g_141587e04 = false;
    sub_1402ad4c0();
    if (sub_1408282e0()) {
        sub_140828650(0);
        sub_14007d6e0(sub_140828270(), 0);
    }
}

// GUESS: controller hook name is unknown; retain the observed call ABI.
extern "C" void sub_14046e4b0(Lobby::CLobbyNetControl* controller);

void EditCharacter::SetMenu(int menu, int arg) {
    m_menu = menu;
    m_menu_arg = arg;
    g_141568310->GetSub()->ResetTo(0);
    m_next_state = &EditCharacter::StateMenuNext;
    m_state = &EditCharacter::StateMenu;
    sub_14046e4b0(Lobby::CLobbyNetControl::GetInstance());
}

void EditCharacter::OnSelect(int index) {
    if (m_unk48 != nullptr) {
        delete m_unk48;
        m_unk48 = nullptr;
    }
    if (index == 9) {
        Lobby::CLobbyNetServer::GetInstance()->Start();
        m_state = &EditCharacter::StateNetwork;
        return;
    }
    int menu;
    if (index == 2) {
        const int menus[4] = {9, 10, 11, 12};
        menu = menus[sub_1402b9ad0()];
    } else {
        const int menus[9] = {3, 14, 9, 13, 3, 8, 21, 15, 15};
        menu = 15;
        if (index <= 8) menu = menus[index];
    }
    SetMenu(menu, 0);
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
