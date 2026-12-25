#include "XG/Heap.h"
#include <cstdint>
#include "Game/Menu/LobbyMenu.h"
#include "Game/Menu/ButtonGuide.h"
#include "Game/Common/FrameTiming.h"

// The original temporary calls the shared null-terminated assign overload.
// The destructor stays inlinable: retail vf17 inlines it in this TU (#573).
namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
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
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
void sub_14066d890(OggyBase* self, int first, int second, int third);
void sub_1406971d0(void* menu, int category, int cue);
void sub_14065f710(CmnGuideWindow* guide, const std::wstring& text);
void sub_14065f670(CmnGuideWindow* guide);
void sub_1404c2070(LobbyMenuBg* background);
void sub_14057bb80(LobbyMenu* self);
void sub_14057c760(LobbyMenu* self);
void sub_14057cae0(LobbyMenu* self);
void sub_14057c930(LobbyMenu* self);
void sub_14057cf00(LobbyMenu* self, float elapsed);
void sub_14057cb20(LobbyMenu* self, float elapsed);
void sub_1402c83d0(OggyBase* self, int enable);
void sub_1402c83c0(OggyBase* self, int enable);
// GUESS: 4-byte colour record passed by address.
struct LobbyMenuColor {
    unsigned char r, g, b, a;
};
void sub_1402c8410(OggyBase* self, const LobbyMenuColor* color);
void* sub_1402c7ce0(OggyBase* self);  // shared_vfunc_1402C7CE0: returns the 3D view
void sub_1407916c0(void* view, float value);
void sub_1407916a0(void* view, float value);
void sub_1407917b0(void* view, float first, float second);
void sub_140791790(void* view, float first, float second);
void sub_140791680(void* view, float first, float second);
void sub_1407916e0(void* view, float first, float second, float third);
void sub_140790d50(void* view, Common::OggyUiPrefix* ui);
void sub_1403638f0(int first, int second, int third, int fourth, void* fifth, void* sixth, void* seventh,
                   float eighth, int ninth, int tenth, int eleventh);
// GUESS: the fade service at dat_141568230 (see SelectFadeSys).
struct LobbyMenuFade {
    int GetUserId();                 // ICF-folded with ao::CAccount::GetUserId
    void Func2C52F0(float seconds);  // sub_1402c52f0
    void Func2C5330();               // sub_1402c5330
    int Func2C50D0();                // sub_1402c50d0
    void Func7D760(int arg);         // shared_vfunc_14007D760
    void Func17AB80(int arg);        // sub_14017ab80
};
extern LobbyMenuFade* g_lobby_fade_8230;          // dat_141568230
extern const wchar_t* const g_lobby_guide_keys[]; // dat_1414bc2d0: MNU_TXT_* keys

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

void LobbyMenu::vf13(const OggyEventPrefix*) {
    m_value1f0 = m_value1f4;
}

void LobbyMenu::vf14(const OggyEventPrefix* event) {
    if (event->value_count >= 1 && event->value_type == 4) {
        m_value1f4 = static_cast<int>(event->first_number);
        sub_14057be90(this);
    }
}

void LobbyMenu::vf15(const OggyEventPrefix*) {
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
void LobbyMenu::vf09(float elapsed) {
    m_guide220->vf09(elapsed);
    if (m_ui40 == nullptr) {
        if (!OggyBase::vf07()) return;
        if (!m_background210->vf07()) return;
        if (!m_hud218->vf07()) return;
        if (!m_guide220->vf07()) return;
        if (!m_record228->vf07()) return;
        if (!m_buttons230->vf07()) return;
        OggyBase::vf08(1, -1, -1);
        m_ui40->interface->refresh_slot31(m_ui40);
        sub_14066d890(this, 3, 1, 0);
        if (m_ui40 != nullptr) {
            sub_1402c83d0(this, 1);
            void* view = sub_1402c7ce0(this);
            sub_1407916c0(view, -0.4712388813495636f);
            sub_1407916a0(view, 0.7504915595054626f);
            sub_1407917b0(view, -70.0f, 20.0f);
            sub_140791790(view, -83.0f, -96.0f);
            sub_140791680(view, 416.0f, 395.0f);
            sub_1407916e0(view, -0.6800000071525574f, 0.949999988079071f, -0.25999999046325684f);
            sub_140790d50(view, m_ui40);
            LobbyMenuColor color;
            color.g = 0x7e;
            color.b = 0x66;
            color.r = 0x99;
            color.a = 0;
            sub_1402c8410(this, &color);
            sub_1402c83c0(this, 0);
        }
        sub_14057c760(this);
        sub_1406971d0(sub_140668cc0(g_1415681d0), 0xb, 6);
        LobbyMenuFade* fade = g_lobby_fade_8230;
        if (fade->GetUserId()) {
            fade->Func2C52F0(Common::GetNominalFrameRate() * 0.5f);
            fade->Func2C5330();
        }
        sub_1404c2070(m_background210);
        m_hud218->ResetValue();
        sub_14065f670(m_guide220);
        sub_14057cae0(this);
        sub_14057c930(this);
        sub_1403638f0(0x20, 0x18, -1, 0, nullptr, nullptr, nullptr, -1.0f, 0, 0, 0);
        return;
    }
    OggyBase::vf09(elapsed);
    sub_14057cf00(this, elapsed);
    sub_14057cb20(this, elapsed);
    LobbyMenuFade* fade = g_lobby_fade_8230;
    if (fade->GetUserId() && fade->Func2C50D0()) {
        fade->Func7D760(0);
        fade->Func17AB80(m_value238);
    }
    m_background210->vf09(elapsed);
    m_hud218->vf09(elapsed);
    m_record228->vf09(elapsed);
    m_buttons230->vf09(elapsed);
}

// NON_MATCHING: identical apart from the register holding the guide index
// (retail edx, this build r8d) (#573).
void LobbyMenu::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) return;
    int kind = static_cast<int>(event->first_number);
    int index = static_cast<int>(reinterpret_cast<const EventNumbersPrefix*>(event)->second_number);
    switch (kind) {
    case 0:
        sub_14057bb80(this);
        break;
    case 1:
        if (index >= 0) {
            const wchar_t* key = g_lobby_guide_keys[index];
            std::wstring text(key != nullptr ? sub_14066d170(this, key, kind, 0) : L"!NoMessageId!");
            sub_14065f710(m_guide220, text);
        }
        break;
    }
}
}}}  // namespace XG::Game::Menu
