#include "Game/Menu/MenuPad.h"
#include "Game/Common/Pad/CSystem.h"

namespace XG {
namespace Game {
namespace Menu {

namespace Pad = Common::Pad;

// Declared by address; their bodies were not read.
unsigned int sub_1402b93c0();  // pad button that cancels
unsigned int sub_1402b93e0();  // pad button that confirms
int sub_1402ed9e0(int key);
int sub_1402eda30(int value);
int sub_1402eda50(int value);
int sub_1402eda70(int value);
int sub_1402edb00();
int sub_1402edb60(int value);
int sub_1402edbe0();
int sub_1402edc30(int value);
int sub_1402edcb0();
int sub_1402edd00(int value);
int sub_1402edd90();

namespace {

// The key codes are those of DirectInput.
enum {
    KEY_ESCAPE = 0x01,
    KEY_BACK = 0x0e,
    KEY_RETURN = 0x1c,
    KEY_X = 0x2d,
    KEY_SPACE = 0x39,
    KEY_UP = 0xc8,
    KEY_LEFT = 0xcb,
    KEY_RIGHT = 0xcd,
    KEY_END = 0xcf,
    KEY_DOWN = 0xd0,
    KEY_PAGE_DOWN = 0xd1,
    KEY_DELETE = 0xd3
};

}  // namespace

int IsCancelPressed() { return Pad::IsCancelPressed() || sub_1402eda30(0); }

int IsDecidePressed() { return Pad::IsDecidePressed() || sub_1402eda50(0); }

int IsDownPressed() { return Pad::IsDownPressed() || sub_1402ed9e0(KEY_DOWN) || sub_1402eda70(0); }

int IsDownRepeated() { return Pad::IsDownRepeated() || sub_1402edb00(); }

int IsCancelButtonPressed() { return Pad::IsPressed(sub_1402b93c0()) || sub_1402ed9e0(KEY_ESCAPE); }

int IsDecideButtonPressed() { return Pad::IsPressed(sub_1402b93e0()) || sub_1402ed9e0(KEY_RETURN); }

int IsPreviousPressed() { return Pad::IsPressed(0x100000) || sub_1402ed9e0(KEY_DELETE); }

int IsCancelOrSpacePressed() { return Pad::IsCancelPressed() || sub_1402ed9e0(KEY_SPACE) || sub_1402ed9e0(KEY_BACK); }

int IsLeftPressed() { return Pad::IsLeftPressed() || sub_1402ed9e0(KEY_LEFT) || sub_1402edb60(0); }

int IsLeftRepeated() { return Pad::IsLeftRepeated() || sub_1402edbe0(); }

int IsNextPressed() { return Pad::IsPressed(0x200000) || sub_1402ed9e0(KEY_PAGE_DOWN); }

int IsRightPressed() { return Pad::IsRightPressed() || sub_1402ed9e0(KEY_RIGHT) || sub_1402edc30(0); }

int IsRightRepeated() { return Pad::IsRightRepeated() || sub_1402edcb0(); }

int IsButton800000Pressed(int key) { return Pad::IsPressed(0x800000) || sub_1402ed9e0(key); }

int IsUpPressed() { return Pad::IsUpPressed() || sub_1402ed9e0(KEY_UP) || sub_1402edd00(0); }

int IsUpRepeated() { return Pad::IsUpRepeated() || sub_1402edd90(); }

int IsButton40000Pressed() { return Pad::IsPressed(0x40000) || sub_1402ed9e0(KEY_X); }

int IsButton80000Pressed() { return Pad::IsPressed(0x80000) || sub_1402ed9e0(KEY_END); }

}  // namespace Menu
}  // namespace Game
}  // namespace XG
