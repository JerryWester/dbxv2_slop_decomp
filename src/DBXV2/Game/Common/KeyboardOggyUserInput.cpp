#include "Game/Common/KeyboardOggyUserInput.h"
#include "Drv/Keybd/KeybdModule.h"
#include "Game/Common/InputMgr.h"
#include "Game/Common/KeyboardSystem.h"
#include "XG/Heap.h"

namespace XG {

extern bool dat_14158ceac;  // a movie is asking for a name

namespace Game {
namespace Common {
namespace Keyboard {

// The keys that the movies know. GUESS: names.
struct OggyKey {
    enum { ACTION_NONE = InputMgr::KEY_NUM };

    int key;            // scan code
    int virtual_key;    // for the movie
    int action;         // place in InputMgr::KeyConfig
    int is_repeated;
};
enum { OGGY_KEY_NUM = 16, SCAN_ESCAPE = 1 };
static const OggyKey s_oggy_keys[OGGY_KEY_NUM] = {
    {0xc8, VK_UP, 0, 1},
    {0xd0, VK_DOWN, 1, 1},
    {0xcb, VK_LEFT, 2, 1},
    {0xcd, VK_RIGHT, 3, 1},
    {0x1c, VK_RETURN, OggyKey::ACTION_NONE, 0},
    {0x0e, VK_BACK, OggyKey::ACTION_NONE, 0},
    {0x01, VK_ESCAPE, OggyKey::ACTION_NONE, 0},
    {0x01, VK_SPACE, OggyKey::ACTION_NONE, 0},  // so in the game
    {0x39, VK_SPACE, OggyKey::ACTION_NONE, 0},
    {0x2d, 'X', OggyKey::ACTION_NONE, 0},
    {0xcf, VK_END, OggyKey::ACTION_NONE, 0},
    {0xcf, 'Y', OggyKey::ACTION_NONE, 0},
    {0xd2, VK_INSERT, OggyKey::ACTION_NONE, 0},
    {0xd1, VK_NEXT, OggyKey::ACTION_NONE, 0},
    {0xd3, VK_DELETE, OggyKey::ACTION_NONE, 0},
    {0xc9, VK_PRIOR, OggyKey::ACTION_NONE, 0},
};

static COggyUserInput* s_oggy_user_input;         // 0x141584f78
static COggyUserInput* s_second_oggy_user_input;  // 0x141584f80, never asked for

// Inlined in CreateOggyUserInputs, too.
static __forceinline void DeleteInputs() {
    if (s_second_oggy_user_input != nullptr) {
        delete s_second_oggy_user_input;
        s_second_oggy_user_input = nullptr;
    }
    if (s_oggy_user_input != nullptr) {
        delete s_oggy_user_input;
        s_oggy_user_input = nullptr;
    }
}

void CreateOggyUserInputs() {
    DeleteInputs();
    s_oggy_user_input = new (nullptr, -1, nullptr) COggyUserInput(0);
    s_second_oggy_user_input = new (nullptr, -1, nullptr) COggyUserInput(1);
}

void DeleteOggyUserInputs() { DeleteInputs(); }

COggyUserInput* GetOggyUserInput() { return s_oggy_user_input; }

bool COggyUserInput::IsPressed(int index, bool is_text_input) {
    if (Drv::Keybd::IsKeyDown(s_oggy_keys[index].key)) return true;
    if (s_oggy_keys[index].is_repeated && Drv::Keybd::IsKeyDownRepeat(s_oggy_keys[index].key)) return true;

    const InputMgr::KeyConfig& config = Singleton<InputMgr>::GetInstancePtr()->GetScanKeys(0);
    const int action = s_oggy_keys[index].action;
    if (action == OggyKey::ACTION_NONE) return false;
    if (!Drv::Keybd::IsKeyDown(config.keys[action])) return false;
    for (int i = 0; i < OGGY_KEY_NUM; ++i) {
        if (s_oggy_keys[i].key == config.keys[action]) return false;
    }
    return !is_text_input;
}

void COggyUserInput::OnTick(OggyPlayer* player, int* force_tick) {
    Iggy* iggy = player->GetHandle34();
    if (iggy == nullptr) return;

    IggyEventResult result;
    IggyEvent event;
    const unsigned char left_alt = Drv::Keybd::GetModifier().alt >> 4;
    if (GetSystemUnk10() && !left_alt) {
        for (unsigned int i = 0; i < OGGY_KEY_NUM; ++i) {
            // The second question is the same, so a key never goes up here.
            if (IsPressed(i, dat_14158ceac)) {
                IggyMakeEventKey(&event, IGGY_KEY_DOWN, s_oggy_keys[i].virtual_key, 0);
                IggyPlayerDispatchEventRS(iggy, &event, &result);
                *force_tick = 1;
            } else if (IsPressed(i, dat_14158ceac)) {
                IggyMakeEventKey(&event, IGGY_KEY_UP, s_oggy_keys[i].virtual_key, 0);
                IggyPlayerDispatchEventRS(iggy, &event, &result);
                *force_tick = 1;
            }
        }
        for (int i = 0; i < Drv::Keybd::GetEventNum(0); ++i) {
            if (Drv::Keybd::GetEvent(0, i).type == Drv::Keybd::EVENT_CHAR) {
                IggyMakeEventChar(&event, Drv::Keybd::GetEvent(0, i).character);
                IggyPlayerDispatchEventRS(iggy, &event, &result);
                *force_tick = 1;
            }
        }
    } else {
        if (Drv::Keybd::IsKeyDown(SCAN_ESCAPE)) {
            IggyMakeEventKey(&event, IGGY_KEY_DOWN, VK_ESCAPE, 0);
            IggyPlayerDispatchEventRS(iggy, &event, &result);
            *force_tick = 1;
        }
        if (Drv::Keybd::IsKeyUp(SCAN_ESCAPE)) {
            IggyMakeEventKey(&event, IGGY_KEY_UP, VK_ESCAPE, 0);
            IggyPlayerDispatchEventRS(iggy, &event, &result);
            *force_tick = 1;
        }
    }
}

}  // namespace Keyboard
}  // namespace Common
}  // namespace Game
}  // namespace XG
