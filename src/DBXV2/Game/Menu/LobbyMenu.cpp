#include "XG/Heap.h"
#include "Game/Menu/LobbyMenu.h"
#include "Game/Menu/ButtonGuide.h"

// The original temporary calls the shared null-terminated assign overload.
namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
extern template basic_string<wchar_t>::~basic_string();
}

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names and opaque service types. Bodies stay external.
extern const char* const g_lobby_menu_resources[2];
extern void* g_menu_singleton_141568158;
extern void* g_1415681d0;
extern void* g_14158d110;
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_14066d620(OggyBase* self, const char* path, int flags);
void sub_14066d830(OggyBase* self, int first, int second);
void sub_14066dbd0(OggyBase* self);
void sub_1402f36d0(void* manager);
void* sub_140668cc0(void* manager);
void sub_1406970e0(void* service);
void sub_14057c9d0(LobbyMenu* self, int value);
void sub_14057bc90(LobbyMenu* self);
void sub_14057be90(LobbyMenu* self);
void sub_1406a3b90();
void sub_1406a3f20();
int sub_140730d10(void* save);

// GUESS: nominal guard name. Original constructor unwind cleanup calls its
// out-of-line destructor; acquire/release providers own the shared reference.
struct LobbySaveReference {
    LobbySaveReference() { sub_1406a3b90(); }
    ~LobbySaveReference() { sub_1406a3f20(); }
};

LobbyMenu::LobbyMenu(int first, int second)
    : OggyBaseSe(2, 11), m_value1f0(-1), m_value1f4(first),
      m_value1f8(second == 0), m_value1fc(5), m_unknown200(nullptr),
      m_child208(nullptr), m_background210(nullptr), m_hud218(nullptr),
      m_guide220(nullptr), m_record228(nullptr), m_buttons230(nullptr),
      m_value238(0), m_child240(nullptr), m_value248(0), m_job250(nullptr),
      m_value258(0), m_child260(nullptr) {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_lobby_menu_resources[i], 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    sub_14066d620(this, "data/msg/lobby_menu_text", 1);
    OggyBase::vf05();
    sub_14066d830(this, 8, 1);
    m_background210 = XG_NEW LobbyMenuBg();
    m_hud218 = XG_NEW LobbyMenuHud();
    m_guide220 = XG_NEW CmnGuideWindow(0, std::wstring(L""));
    m_record228 = XG_NEW RecordStatus([]() -> const char* {
        int has_name;
        {
            LobbySaveReference reference;
            has_name = sub_140730d10(g_14158d110);
        }
        if (!has_name) {
            return "";
        }
        const char* name;
        {
            LobbySaveReference reference;
            name = static_cast<const char*>(g_14158d110) + 0x6499;
        }
        return name;
    }());
    m_buttons230 = XG_NEW ButtonGuide();
    sub_14057bc90(this);
}

LobbyMenu::~LobbyMenu() {
    sub_1402f36d0(g_menu_singleton_141568158);
    if (m_child208 != nullptr) { delete m_child208; m_child208 = nullptr; }
    if (m_background210 != nullptr) { delete m_background210; m_background210 = nullptr; }
    if (m_hud218 != nullptr) { delete m_hud218; m_hud218 = nullptr; }
    if (m_guide220 != nullptr) { delete m_guide220; m_guide220 = nullptr; }
    if (m_record228 != nullptr) { delete m_record228; m_record228 = nullptr; }
    if (m_buttons230 != nullptr) { delete m_buttons230; m_buttons230 = nullptr; }
    sub_14066dbd0(this);
    auto job = m_job250;
    if (job != nullptr) {
        job->Detach();
        m_list08.remove(job);
    }
    m_job250 = nullptr;
    if (m_child240 != nullptr) { delete m_child240; m_child240 = nullptr; }
}

void LobbyMenu::vf13() {
    m_value1f0 = m_value1f4;
}

void LobbyMenu::vf14(const OggyEventPrefix* event) {
    if (event->value_count >= 1 && event->value_type == 4) {
        m_value1f4 = static_cast<int>(event->first_number);
        sub_14057be90(this);
    }
}

void LobbyMenu::vf15() {
    m_value1f4 = -2;
    sub_1406970e0(sub_140668cc0(g_1415681d0));
    sub_14057c9d0(this, 0);
}

void LobbyMenu::vf11(Eva::EmDrawContext* context) {
    m_background210->vf11(context);
    OggyBase::vf11(context);
    if (m_child208 != nullptr) { m_child208->vf11(context); }
    m_guide220->vf11(context);
    m_record228->vf11(context);
    m_hud218->vf11(context);
    m_buttons230->vf11(context);
    if (m_child260 != nullptr) { m_child260->vf11(context); }
}
}}}  // namespace XG::Game::Menu
