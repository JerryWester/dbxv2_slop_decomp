#include "XG/Heap.h"
#include "Game/Menu/MenuOption.h"
#include "Game/Menu/MenuOptionHud.h"
#include "Game/Menu/CmnDialog.h"
#include "Game/Menu/ButtonGuide.h"
#include "Game/Menu/LobbyMenu.h"

namespace XG {
namespace Game {
namespace Menu {

void sub_140587e60(MenuOption* self, void* settings);
void sub_1405873d0(MenuOption* self, int mode);
void sub_140583cc0(MenuOption* self, int page);
void sub_140586fe0(MenuOption* self);
void sub_140670bc0(MenuOptionHud* menu, int page, int mode);
void sub_140671020(MenuOptionHud* menu, void* settings);
void sub_140670510(MenuOptionHud* menu, int page);
int sub_140670ab0(MenuOptionHud* menu);
void sub_140656490(ButtonGuide* menu, int index, int first, int second);
MenuOptionChild* sub_140668cc0(void* manager);
void sub_1406971d0(MenuOptionChild* menu, int category, int cue);
void sub_140696f70(MenuOptionChild* menu);
extern void* dat_1415681d0;
int sub_140587820(MenuOption* self);
const wchar_t* sub_140670b40(MenuOptionHud* menu, int* index);
void sub_14065f710(CmnGuideWindow* menu, const std::wstring& text);
void sub_140585b40(MenuOption* self, float elapsed);
int sub_140670e40(MenuOptionHud* menu);
void sub_140587fb0(MenuOption* self);
int sub_140670ec0(MenuOptionHud* menu);
void sub_140670af0(MenuOptionHud* menu, MenuOptionValues* values);
void sub_140670f90(MenuOptionHud* menu);
int sub_1402e9490();
int sub_140670e50(MenuOptionHud* menu);
void sub_140670f70(MenuOptionHud* menu);
void sub_140671120(MenuOptionHud* menu);
int sub_140670e30(MenuOptionHud* menu);
void sub_140670f20(MenuOptionHud* menu);
void sub_140587b90(MenuOption* self);
void sub_14066d830(OggyBase* self, int first, int second);
void sub_140670f80(MenuOptionHud* menu);
extern int dat_14158cf08;   // text language
extern bool dat_14158cf10;  // help text needs a reset

// Borrowed view of the identified subobject; no original accessor spelling is assumed.
inline OptionHudSub458& HudHelp(MenuOptionHud* hud) {
    return *reinterpret_cast<OptionHudSub458*>(reinterpret_cast<unsigned char*>(hud) + 0x458);
}

// GUESS: argument names for external game helpers; implementations remain outside this claim.
extern "C" void sub_140584d90(int category, int index, float value);
void sub_14066d620(OggyBase* self, const char* path, int flags);
void sub_140671090(MenuOptionHud* hud, ButtonGuide* buttons);
extern "C" const float dat_140f62c5c;
extern "C" const char* dat_1414bc4d8;

MenuOption::MenuOption(int kind, int mode)
    : OggyBaseSe(3, 10), m_mode(0), m_unk290(nullptr), m_unk298(0),
      m_unk2a0(nullptr), m_unk2a8(nullptr), m_unk2b0(nullptr), m_unk2b8(nullptr),
      m_unk2c0(nullptr), m_unk2c8(-1), m_unknown2cc(-1), m_unk2d0(-1),
      m_unknown2d4(-1), m_unknown300(0), m_unknown304(-1), m_unk308(nullptr),
      m_unk310(nullptr), m_unk318(nullptr), m_unk320(0), m_unknown324(0),
      m_unknown328(0), m_unk330(nullptr) {
    m_unk290 = XG_NEW MenuOptionHud(this);
    m_unk310 = XG_NEW CmnDialog();
    m_unk2b0 = XG_NEW ButtonGuide();
    m_unk2b8 = XG_NEW CmnGuideWindow(0, std::wstring(L""));
    vf18(kind, mode);
    sub_140584d90(24, 0, dat_140f62c5c);
    sub_14066d620(this, dat_1414bc4d8, 1);
    OggyBase::vf05();
    m_pages[0] = 0;
    m_pages[1] = 1;
    m_pages[2] = 2;
    m_pages[3] = 3;
    m_pages[4] = 4;
    m_pages[6] = 5;
    m_pages[7] = 6;
    m_pages[8] = 7;
    m_pages[9] = 8;
    m_pages[10] = 9;
    m_pages[11] = 10;
    if (m_unk290 && m_unk2b0) sub_140671090(m_unk290, m_unk2b0);
}

MenuOption::~MenuOption() {
    if (m_unk290) {
        delete m_unk290;
        m_unk290 = nullptr;
    }
    if (m_unk310) {
        delete m_unk310;
        m_unk310 = nullptr;
    }
    if (m_unk2a8) {
        delete m_unk2a8;
        m_unk2a8 = nullptr;
    }
    if (m_unk2b0) {
        delete m_unk2b0;
        m_unk2b0 = nullptr;
    }
    if (m_unk2b8) {
        delete m_unk2b8;
        m_unk2b8 = nullptr;
    }
    if (m_unk318) {
        delete m_unk318;
        m_unk318 = nullptr;
    }
    if (m_unk2c0) {
        delete m_unk2c0;
        m_unk2c0 = nullptr;
    }
    if (m_unk308) {
        delete m_unk308;
        m_unk308 = nullptr;
    }
    if (m_unk330) {
        delete m_unk330;
        m_unk330 = nullptr;
    }
    m_unk2a0 = nullptr;
}

void MenuOption::vf11(Eva::EmDrawContext* arg) {
    if (m_unk318) {
        m_unk318->vf11(arg);
    }
    m_unk290->vf11(arg);
    if (m_unk2c0) {
        m_unk2c0->vf11(arg);
    }
    if (m_unk2a8) {
        m_unk2a8->vf11(arg);
    }
    if (m_unk2b0) {
        m_unk2b0->vf11(arg);
    }
    if (m_unk2b8) {
        m_unk2b8->vf11(arg);
    }
    if (m_unk310) {
        m_unk310->vf11(arg);
    }
}

inline void MenuOption::closeList() {
    if (m_unk290) m_unk290->vf12();
    m_unk298 = 0;
    if (m_unk290) sub_140670f80(m_unk290);
}

void MenuOption::vf09(float elapsed) {
    MenuOptionValues saved;
    MenuOptionValues current;
    if (m_unk290) m_unk290->vf09(elapsed);
    m_unk2b0->vf09(elapsed);
    m_unk2b8->vf09(elapsed);
    if (!sub_140587820(this)) return;
    if (m_unk2b8->vf07()) {
        if (dat_14158cf10) {
            HudHelp(m_unk290).Reset();
            dat_14158cf10 = false;
        }
        int index = 0;
        const wchar_t* text = m_unk290 ? sub_140670b40(m_unk290, &index) : L"";
        if (index != m_unk2d0) {
            m_unk2d0 = index;
            switch (dat_14158cf08) {
            case 1: {
                std::wstring help = HudHelp(m_unk290).GetText();
                if (help.c_str()[0] == L'\0')
                    sub_14065f710(m_unk2b8, help);
                else
                    sub_14065f710(m_unk2b8, std::wstring(HudHelp(m_unk290).GetText().c_str()));
                break;
            }
            case 15:
                sub_14065f710(m_unk2b8, std::wstring(L""));
                break;
            default:
                sub_14065f710(m_unk2b8, std::wstring(text));
                break;
            }
        }
    }
    if (m_mode != 3)
        sub_140585b40(this, elapsed);
    else if (m_unk290 && sub_140670e40(m_unk290))
        sub_140587fb0(this);
    if (m_unk290 && sub_140670ec0(m_unk290) && m_unk298 == 0) {
        sub_140670af0(m_unk290, &current);
        sub_140587e60(this, &saved);
        if (dat_14158cf08 == 3) sub_140670f90(m_unk290);
        bool changed = true;
        do {
            for (int i = 0; i < 14; ++i)
                if (saved.m_values00[i] != current.m_values00[i]) goto compared;
            for (int i = 0; i < 3; ++i)
                if (saved.m_values1c[i] != current.m_values1c[i]) goto compared;
            for (int i = 0; i < 1; ++i)
                if (saved.m_value22[i] != current.m_value22[i]) goto compared;
            for (int i = 0; i < 1; ++i)
                if (saved.m_value24[i] != current.m_value24[i]) goto compared;
            for (int i = 0; i < 4; ++i)
                if (saved.m_values26[i] != current.m_values26[i]) goto compared;
            sub_1402e9490();
            for (int i = 0; i < 7; ++i)
                if (saved.m_values2e[i] != current.m_values2e[i]) goto compared;
            changed = false;
        } while (false);
    compared:
        if (!changed) {
            if (sub_140670e50(m_unk290)) {
                sub_140670f70(m_unk290);
                changed = true;
            } else {
                m_unk290->vf12();
                m_unk298 = 0;
                sub_140670f80(m_unk290);
            }
        }
        if (changed) {
            sub_140671120(m_unk290);
            m_unk298 = sub_140670e30(m_unk290) ? 2 : 1;
            m_unk320 = 1;
        }
    }
    if (m_unk320) {
        if (m_unk290) sub_140670f20(m_unk290);
        m_unk320 = 0;
        sub_140587b90(this);
        if (m_mode == 0) sub_14066d830(this, 1, 1);
        closeList();
    }
}

void MenuOption::vf12() { m_unk290->vf12(); }

void MenuOption::vf18(int first, int second) {
    sub_140587e60(this, &m_values);
    if (!m_unk290) return;
    sub_140670bc0(m_unk290, first, second);
    sub_140671020(m_unk290, &m_values);
    m_mode = second;
    m_unk320 = 0;
    m_unk2d8 = 0;
    sub_1405873d0(this, second);
    if (second == 0) {
        if (first != 7)
            sub_140583cc0(this, first);
        else
            sub_140586fe0(this);
        return;
    }
    if (second == 3) {
        if (first == 10) {
            sub_140670510(m_unk290, first);
            sub_140656490(m_unk2b0, sub_140670ab0(m_unk290), 0, 0);
            if (m_mode != 1)
                sub_1406971d0(sub_140668cc0(dat_1415681d0), 0x10, 0x7c);
            else if (m_unk2c0)
                sub_1406971d0(m_unk2c0, 0x10, 0x7c);
        } else {
            sub_140670510(m_unk290, 9);
            sub_140656490(m_unk2b0, sub_140670ab0(m_unk290), 0, 0);
            if (m_mode != 1)
                sub_1406971d0(sub_140668cc0(dat_1415681d0), 0x10, 0x67);
            else if (m_unk2c0)
                sub_1406971d0(m_unk2c0, 0x10, 0x67);
        }
        return;
    }
    m_unk2a8 = XG_NEW CmnList(static_cast<int>(m_unk230.size()));
    if (m_mode != 2) m_unk318 = XG_NEW CmnMenuFade();
    if (m_mode == 1) {
        m_unk2c0 = XG_NEW TitleCmn(0, 1);
        sub_140696f70(m_unk2c0);
    }
    m_unk2c8 = 0;
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
