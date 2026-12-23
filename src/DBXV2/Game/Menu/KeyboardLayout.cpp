#include "Game/Menu/KeyboardLayout.h"
#include "Game/Menu/OggyBase.h"
#include "Game/Common/InputMgr.h"
#include <cwchar>
#include <windows.h>

// Some SDK header defines this as struct.
#undef interface

namespace XG { namespace Game { namespace Menu {
extern Common::InputMgr* g_141568158;

// Not read. By its calls it compares the name of the keyboard layout with texts.
int sub_140698a20(KeyboardLayout* self);

int KeyboardLayout::GetKind() {
    wchar_t name[KL_NAMELENGTH];
    GetKeyboardLayoutNameW(name);
    if (std::wcsstr(name, L"15") == name + 6) return kKind6;
    return sub_140698a20(this);
}

void KeyboardLayout::UpdateIcons(Common::OggyUiPrefix* ui, int* kind) {
    if (!ui) return;
    enum { kArgumentNumber = 4, kArgumentCount = 6 };
    enum { kControlPad = 1, kControlKeyboard = 2 };
    enum { kPadType4 = 4, kPadType5 = 5 };
    enum { kFirstIcon = 15 };

    Common::OggyUiNumberPrefix arguments[kArgumentCount];
    arguments[0].type = kArgumentNumber;
    arguments[1].type = kArgumentNumber;
    for (int i = 2; i < kArgumentCount; ++i) {
        arguments[i].type = kArgumentNumber;
        arguments[i].number = -1.0;
    }

    int pad_type = g_141568158->GetCurrentPadType();
    if (pad_type == kPadType5) pad_type = kPadType4;
    arguments[0].number = g_141568158->GetControlType();
    arguments[1].number = pad_type;
    if (*kind < 0) *kind = sub_140698a20(this);

    switch (g_141568158->GetControlType()) {
    case kControlPad: {
        const int pad = g_141568158->GetCurrentPad();
        arguments[2].number = g_141568158->GetPadConfig(0, pad).buttons[4] - kFirstIcon;
        arguments[3].number = g_141568158->GetPadConfig(0, pad).buttons[8] - kFirstIcon;
        arguments[4].number = g_141568158->GetPadConfig(0, pad).buttons[6] - kFirstIcon;
        arguments[5].number = g_141568158->GetPadConfig(0, pad).buttons[7] - kFirstIcon;
        break;
    }
    case kControlKeyboard:
        for (int i = 2; i < kArgumentCount; ++i) arguments[i].number = *kind;
        break;
    }
    const std::uintptr_t method = ui->interface->lookup(ui, "UpdateIcons");
    ui->interface->set_member(ui, method, nullptr, kArgumentCount, arguments);
}
}}}  // namespace XG::Game::Menu
