#include "Game/Common/KeyboardSystem.h"
#include "Drv/Drv.h"
#include "Game/Common/InputMgr.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Common {
namespace Keyboard {

enum {
    KEY_ESCAPE = 0x01,
    KEY_RETURN = 0x1c,
    KEY_UP = 0xc8,
    KEY_LEFT = 0xcb,
    KEY_RIGHT = 0xcd,
    KEY_DOWN = 0xd0,
    KEY_NUM = 0x100,
};
enum { PAD_KEYBOARD = 8 };
// Places in InputMgr::KeyConfig.
enum { ACTION_UP, ACTION_DOWN, ACTION_LEFT, ACTION_RIGHT };

CSystem::CSystem() {
    m_unk10 = 1;
    m_decide_key = KEY_RETURN;
    m_cancel_key = KEY_ESCAPE;
}

void SelectWhenUsed() {
    const int event_num = Drv::Keybd::GetEventNum(0);
    const Drv::Mouse::Input& input = Drv::Mouse::GetInput(0);
    if (event_num > 0 || input.buttons != 0 || input.movement.x != 0 || input.movement.y != 0) {
        Singleton<InputMgr>::GetInstancePtr()->SetCurrentPad(PAD_KEYBOARD);
    }
}

int GetPressedKey() {
    const int wheel = Drv::Mouse::GetInput(0).wheel;
    int pressed = wheel ? WM_MOUSEWHEEL : 0;
    if (wheel == 0) {
        pressed = -1;
        for (unsigned int key = 0; key < KEY_NUM; ++key) {
            if (Drv::Keybd::IsKeyDown(key)) {
                pressed = key;
                break;
            }
        }
    }
    return pressed;
}

int IsHeld(int key) { return Drv::Keybd::GetKeyState(key) != 0; }

int IsPressed(int key) { return Drv::Keybd::IsKeyDown(key); }

int IsPressed(int, int key) { return Drv::Keybd::IsKeyDown(key); }

int GetPadOfPressed(int key) { return Drv::Keybd::IsKeyDown(key) ? PAD_KEYBOARD : -1; }

int IsRepeated(int key) { return Drv::Keybd::IsKeyDownRepeat(key); }

int IsCancelPressed(int) { return Drv::Keybd::IsKeyDown(CSystem::GetInstancePtr()->GetCancelKey()); }

int IsDecidePressed(int) { return Drv::Keybd::IsKeyDown(CSystem::GetInstancePtr()->GetDecideKey()); }

int IsDownPressed(int player) {
    InputMgr::KeyConfig config;
    Singleton<InputMgr>::GetInstancePtr()->ReadScanKeys(player, config);
    return Drv::Keybd::IsKeyDown(config.keys[ACTION_DOWN]) || Drv::Keybd::IsKeyDown(KEY_DOWN);
}

int IsDownPressed() { return IsDownPressed(0); }

int IsDownRepeated() {
    static InputMgr::KeyConfig config;
    Singleton<InputMgr>::GetInstancePtr()->ReadScanKeys(0, config);
    const unsigned int key = config.keys[ACTION_DOWN];
    return Drv::Keybd::IsKeyDownRepeat(KEY_DOWN) || Drv::Keybd::IsKeyDownRepeat(key);
}

int GetSystemUnk10() { return CSystem::GetInstancePtr()->GetUnk10(); }

int IsLeftPressed(int player) {
    InputMgr::KeyConfig config;
    Singleton<InputMgr>::GetInstancePtr()->ReadScanKeys(player, config);
    return Drv::Keybd::IsKeyDown(config.keys[ACTION_LEFT]) || Drv::Keybd::IsKeyDown(KEY_LEFT);
}

int IsLeftRepeated() {
    static InputMgr::KeyConfig config;
    Singleton<InputMgr>::GetInstancePtr()->ReadScanKeys(0, config);
    const unsigned int key = config.keys[ACTION_LEFT];
    return Drv::Keybd::IsKeyDownRepeat(KEY_LEFT) || Drv::Keybd::IsKeyDownRepeat(key);
}

int IsRightPressed(int player) {
    InputMgr::KeyConfig config;
    Singleton<InputMgr>::GetInstancePtr()->ReadScanKeys(player, config);
    return Drv::Keybd::IsKeyDown(config.keys[ACTION_RIGHT]) || Drv::Keybd::IsKeyDown(KEY_RIGHT);
}

int IsRightRepeated() {
    static InputMgr::KeyConfig config;
    Singleton<InputMgr>::GetInstancePtr()->ReadScanKeys(0, config);
    const unsigned int key = config.keys[ACTION_RIGHT];
    return Drv::Keybd::IsKeyDownRepeat(KEY_RIGHT) || Drv::Keybd::IsKeyDownRepeat(key);
}

int IsUpPressed(int player) {
    InputMgr::KeyConfig config;
    Singleton<InputMgr>::GetInstancePtr()->ReadScanKeys(player, config);
    return Drv::Keybd::IsKeyDown(config.keys[ACTION_UP]) || Drv::Keybd::IsKeyDown(KEY_UP);
}

int IsUpPressed() { return IsUpPressed(0); }

int IsUpRepeated() {
    static InputMgr::KeyConfig config;
    Singleton<InputMgr>::GetInstancePtr()->ReadScanKeys(0, config);
    const unsigned int key = config.keys[ACTION_UP];
    return Drv::Keybd::IsKeyDownRepeat(KEY_UP) || Drv::Keybd::IsKeyDownRepeat(key);
}

}  // namespace Keyboard
}  // namespace Common
}  // namespace Game
}  // namespace XG
