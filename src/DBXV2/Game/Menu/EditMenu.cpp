#include "XG/Heap.h"
#include "Game/Menu/EditMenu.h"
#include "Game/Lobby/LobbyCharaEntry.h"
#include "Game/Menu/ButtonGuide.h"
#include "Game/Menu/CmnBg.h"
#include "Game/Menu/CmnDialog.h"
#include "Game/Menu/EditChara.h"
#include "Game/Menu/TitleCmn.h"
#include <cstring>

namespace XG { namespace Game {
namespace Lobby {
extern LobbyCharaTable* g_141568240;
}
namespace Menu {
// GUESS: names. The shorts of a LobbyCharaEntry this menu reads.
struct EditMenuCharaParts {
    int unknown00;
    int value04;
    int unknown08;
    short parts0c[10];
    short value20;
    short unknown22[8];
    short colors32[32];
};

// GUESS: names. Look of a figure, taken from the entry of the character table.
struct EditMenuLook {
    EditMenuLook() {
        for (int i = 0; i < sizeof(parts) / sizeof(parts[0]); ++i) {
            parts[i] = -1;
        }
        std::memset(colors, 0, sizeof(colors));
    }
    int parts[10];
    int value28;
    int colors[32];
    int valueac;
};
static_assert(sizeof(EditMenuLook) == 0xb0, "local of RefreshFigure");

struct EditMenuFigure {
    int sub_14029df90();
    int sub_14065bb10();  // id in the character table
    void sub_14065cf60(const EditMenuLook* look, int first, int second, int third);
};
struct EditMenuService {
    EditMenuFigure* sub_140668c10(int figure);
    CmnBg* sub_140668c60();
    TitleCmn* sub_140668cc0();
};
extern EditMenuService* g_1415681d0;

struct EditMenuCamera {
    void sub_140659090(float duration, int figure, int first, int second);
};
extern EditMenuCamera* g_141587e10;

int sub_140618350(int value);
void sub_14061a570(int chara_id, int value);
void sub_140656490(ButtonGuide* guide, int index, int first, int second);
void sub_14066dbd0(OggyBase* menu);

EditMenu::~EditMenu() {
    if (m_mode1f0 == kModeOwn || m_mode1f0 == kModeCopy) {
        if (!GetMenuFlag1()) sub_140505cf0();
    }
    if (m_edit230) {
        delete m_edit230;
        m_edit230 = nullptr;
    }
    if (m_dialog238) {
        delete m_dialog238;
        m_dialog238 = nullptr;
    }
    if (m_mode1f0 != kModeOther && m_mode1f0 != kModeCopy) {
        EditMenuFigure* figure = g_1415681d0->sub_140668c10(m_figure218);
        if (figure) {
            int chara_id = figure->sub_14065bb10();
            sub_14061a570(chara_id, sub_140618350(figure->sub_14029df90()));
        }
    }
    if (m_guide228) {
        delete m_guide228;
        m_guide228 = nullptr;
    }
    sub_14066dbd0(this);
}

void EditMenu::vf15(const OggyEventPrefix* event) {
    OggyBaseSe::vf15(event);
    sub_140505cf0();
    RefreshFigure();
    g_1415681d0->sub_140668cc0()->SetTitleEnd();
    sub_140656490(m_guide228, 0, 0, 0);
    CmnBg* bg = g_1415681d0->sub_140668c60();
    if (!bg) return;
    int node = bg->GetNode(1, 0);
    if (node & 1) return;
    bg->SetLayerEnabled(1, 1);
    bg->SetNode(1, 0, node + 1);
    bg->SetFrame(1, 0.0f, 0);
}

void EditMenu::vf14(const OggyEventPrefix* event) {
    OggyBaseSe::vf14(event);
    if (m_mode1f0 == kModeCopy) g_1415681d0->sub_140668cc0()->SetTitleEnd();
    sub_140656490(m_guide228, 0, 0, 0);
    g_141587e10->sub_140659090(0.5f, m_figure218, 1, 1);
    ShowBackground();
}

// Movie event 0 opens the editor of an item, event 1 its dialog.
void EditMenu::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) return;
    int type = static_cast<int>(event->first_number);
    int item = static_cast<int>(reinterpret_cast<const EventNumbersPrefix*>(event)->second_number);
    switch (type) {
    case 0: {
        if (item != 0 && item != 1) break;
        if (m_edit230) {
            delete m_edit230;
            m_edit230 = nullptr;
        }
        int kind = kEditOwn;
        EditMenuAvatar* avatar = nullptr;
        if (item == 0) {
            if (m_mode1f0 != kModeOwn) {
                if (m_mode1f0 == kModeCopy) {
                kind = kEditCopy;
                avatar = reinterpret_cast<EditMenuAvatar*>(m_avatar240);
                } else {
                    kind = kEditOther;
                }
            }
        } else if (item == 1) {
            kind = m_mode1f0 == kModeOwn ? kEditOwnSecond : kEditOtherSecond;
        } else {
            return;
        }
        m_edit230 = new (nullptr, -1, nullptr) EditChara(kind, m_figure218, 0, avatar);
        sub_140656490(m_guide228, 0, 0, 0);
        break;
    }
    case 1:
        sub_1405054b0(item);
        break;
    }
}

void EditMenu::vf11(Eva::EmDrawContext* ctx) {
    OggyBaseSe::vf11(ctx);
    m_guide228->vf11(ctx);
    if (m_edit230) m_edit230->vf11(ctx);
    if (m_dialog238) m_dialog238->vf11(ctx);
}

// Moves the second layer of the background on by one node.
void EditMenu::ShowBackground() {
    CmnBg* bg = g_1415681d0->sub_140668c60();
    if (!bg) return;
    int node = bg->GetNode(1, 0);
    if (node & 1) return;
    bg->SetLayerEnabled(1, 1);
    bg->SetNode(1, 0, node + 1);
    bg->SetFrame(1, 0.0f, 0);
}

// Gives the figure the look its entry of the character table has.
void EditMenu::RefreshFigure() {
    if (m_mode1f0 == kModeCopy) return;
    EditMenuFigure* figure = g_1415681d0->sub_140668c10(m_figure218);
    if (!figure) return;
    Lobby::LobbyCharaTable* table = Lobby::g_141568240;
    Lobby::LobbyCharaEntry entry;
    table->Get(&entry, figure->sub_14065bb10());
    EditMenuLook look;
    const EditMenuCharaParts& parts = reinterpret_cast<const EditMenuCharaParts&>(entry);
    for (int i = 0; i < sizeof(look.parts) / sizeof(look.parts[0]); ++i) {
        look.parts[i] = parts.parts0c[i];
    }
    look.value28 = parts.value20;
    for (int i = 0; i < sizeof(look.colors) / sizeof(look.colors[0]); ++i) {
        look.colors[i] = parts.colors32[i];
    }
    look.valueac = parts.value04;
    figure->sub_14065cf60(&look, 0, 0, 0);
}
}}}  // namespace XG::Game::Menu
