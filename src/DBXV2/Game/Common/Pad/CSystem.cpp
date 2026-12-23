#include "Game/Common/Pad/CSystem.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/InputMgr.h"
#include "XG/Heap.h"
#include <cmath>
#include <numeric>

namespace XG {
namespace Drv { namespace Pad {

inline Motion::Motion()
    : unk00(0.0f), unk04(0.0f), unk08(0.0f), rotation_w(1.0f), rotation_x(0.0f), rotation_y(0.0f), rotation_z(0.0f),
      unk1c(0.0f), unk20(0.0f), unk24(0.0f) {}

inline Input::Input()
    : left_x(0.0f), left_y(0.0f), left_trigger(0.0f), right_x(0.0f), right_y(0.0f), right_trigger(0.0f), buttons(0),
      pressed(0), released(0), repeated(0) {
    for (int i = 0; i < 32; ++i) timers[i] = 0.0f;
}

}}  // namespace Drv::Pad

namespace Game { namespace Common {

unsigned int sub_1402b93c0();  // pad button that cancels
unsigned int sub_1402b93e0();  // pad button that confirms

namespace Pad {

namespace {
const unsigned int kMenuButton = 0x20000;  // GUESS: the name
}  // namespace

CSystem::CSystem() : m_shared(XG_NEW Shared()) {
    Clear(&m_shared->players[0]);
    Clear(&m_shared->players[1]);
    Clear(&m_shared->none);
    m_shared->uses_all_pads = 1;
    m_shared->takes_menu_button = 0;
    m_shared->pad = -1;
}

void CSystem::SetButtons(Drv::Pad::Input* input, unsigned int buttons, unsigned int last_buttons, unsigned int) {
    input->buttons = buttons;
    input->pressed = (buttons ^ last_buttons) & buttons;
    input->released = (buttons ^ last_buttons) & last_buttons;
    input->repeated = 0;
    const unsigned int changed = input->pressed | input->released;
    for (int i = 0; i < 32; ++i) {
        const unsigned int button = 1 << i;
        if (changed & button) {
            input->timers[i] = -0.5f;
            if (input->pressed & button) input->repeated |= button;
        }
        if (input->buttons & button) {
            const float last = input->timers[i];
            input->timers[i] += GetFrameDelta();
            if (input->timers[i] >= 0.0f && last < 0.0f) {
                input->repeated |= button;
                input->timers[i] = -1.0f / 12.0f;
            }
        }
    }
}

unsigned int CSystem::GetCancelButton() {
    return sub_1402b93c0();
}

unsigned int CSystem::GetDecideButton() {
    return sub_1402b93e0();
}

void CSystem::Clear(Drv::Pad::Input* input) {
    *input = Drv::Pad::Input();
}

void CSystem::SetMode(int uses_all_pads, int takes_menu_button) {
    m_shared->uses_all_pads = uses_all_pads;
    m_shared->takes_menu_button = takes_menu_button;
    m_shared->pad = -1;
}

void CSystem::SetPad(int pad) {
    m_shared->pad = pad;
    m_shared->takes_menu_button = 0;
    m_shared->uses_all_pads = 0;
}

void CSystem::Update() {
    unsigned int buttons = 0;
    InputMgr::GetInstancePtr()->ClearChanged();
    unsigned int count = Drv::GetDeviceNum(Drv::MODULE_PAD);
    for (unsigned int i = 0; i < count; ++i) {
        if (Drv::Pad::GetStatus(i) == kConnected && static_cast<int>(Drv::Pad::GetInput(i).buttons) > 0) {
            InputMgr::GetInstancePtr()->SetCurrentPad(i);
        }
    }

    if (m_shared->pad > -1) {
        m_shared->players[0].left_x = 0.0f;
        m_shared->players[0].left_y = 0.0f;
        m_shared->players[0].left_trigger = 0.0f;
        m_shared->players[0].right_x = 0.0f;
        m_shared->players[0].right_y = 0.0f;
        m_shared->players[0].right_trigger = 0.0f;
        if (Drv::Pad::GetStatus(m_shared->pad) == kConnected) {
            const Drv::Pad::Input& input = Drv::Pad::GetInput(m_shared->pad);
            buttons = input.buttons;
            if (m_shared->players[0].left_x == 0.0f && input.left_x != 0.0f) m_shared->players[0].left_x = input.left_x;
            if (m_shared->players[0].left_y == 0.0f && input.left_y != 0.0f) m_shared->players[0].left_y = input.left_y;
            if (m_shared->players[0].left_trigger == 0.0f && input.left_trigger != 0.0f) m_shared->players[0].left_trigger = input.left_trigger;
            if (m_shared->players[0].right_x == 0.0f && input.right_x != 0.0f) m_shared->players[0].right_x = input.right_x;
            if (m_shared->players[0].right_y == 0.0f && input.right_y != 0.0f) m_shared->players[0].right_y = input.right_y;
            if (m_shared->players[0].right_trigger == 0.0f && input.right_trigger != 0.0f) m_shared->players[0].right_trigger = input.right_trigger;
        }
    } else if (m_shared->uses_all_pads != 0) {
        m_shared->players[0].left_x = 0.0f;
        m_shared->players[0].left_y = 0.0f;
        m_shared->players[0].left_trigger = 0.0f;
        m_shared->players[0].right_x = 0.0f;
        m_shared->players[0].right_y = 0.0f;
        m_shared->players[0].right_trigger = 0.0f;
        count = Drv::GetDeviceNum(Drv::MODULE_PAD);
        for (unsigned int i = 0; i < count; ++i) {
            if (Drv::Pad::GetStatus(i) == kConnected) {
                const Drv::Pad::Input& input = Drv::Pad::GetInput(i);
                buttons |= input.buttons;
                if (m_shared->players[0].left_x == 0.0f && input.left_x != 0.0f) m_shared->players[0].left_x = input.left_x;
                if (m_shared->players[0].left_y == 0.0f && input.left_y != 0.0f) m_shared->players[0].left_y = input.left_y;
                if (m_shared->players[0].left_trigger == 0.0f && input.left_trigger != 0.0f) m_shared->players[0].left_trigger = input.left_trigger;
                if (m_shared->players[0].right_x == 0.0f && input.right_x != 0.0f) m_shared->players[0].right_x = input.right_x;
                if (m_shared->players[0].right_y == 0.0f && input.right_y != 0.0f) m_shared->players[0].right_y = input.right_y;
                if (m_shared->players[0].right_trigger == 0.0f && input.right_trigger != 0.0f) m_shared->players[0].right_trigger = input.right_trigger;
            }
        }
    } else if (m_shared->takes_menu_button != 0) {
        count = Drv::GetDeviceNum(Drv::MODULE_PAD);
        for (unsigned int i = 0; i < count; ++i) {
            if (Drv::Pad::GetStatus(i) == kConnected && (Drv::Pad::GetInput(i).buttons & kMenuButton)) {
                buttons |= kMenuButton;
            }
        }
    } else {
        return;
    }
    SetButtons(&m_shared->players[0], buttons, m_shared->players[0].buttons, m_shared->players[0].pressed);
    Clear(&m_shared->players[1]);
}

namespace {
// The raw input counts up to 32767 in each direction; the right stick of the
// types 4 and 5 is left out by a limit that it cannot reach.
inline bool IsMoved(float value, bool is_unused) {
    if (!is_unused) return std::fabs(value) > 32000.0f;
    return std::fabs(value) > 64000.0f;
}
inline int GetDirection(float value) { return value <= 0.0f ? -0x7fff : 0x7fff; }
}  // namespace

int FindMovedAxis(const std::vector<int>& pads, int* value) {
    for (std::vector<int>::const_iterator it = pads.begin(); it != pads.end(); ++it) {
        const int pad = *it;
        const int type = Drv::Pad::GetCapabilities(pad).type;
        const bool has_no_right_stick = type == 4 || type == 5;
        if (Drv::Pad::GetStatus(pad) != kConnected) continue;
        const Drv::Pad::Input& input = Drv::Pad::GetRawInput(pad);
        if (IsMoved(input.left_x, false)) {
            *value = GetDirection(input.left_x);
            return 0;
        }
        if (IsMoved(input.left_y, false)) {
            *value = GetDirection(input.left_y);
            return 1;
        }
        if (IsMoved(input.left_trigger, false)) {
            *value = GetDirection(input.left_trigger);
            return 2;
        }
        if (IsMoved(input.right_x, has_no_right_stick)) {
            *value = GetDirection(input.right_x);
            return 3;
        }
        if (IsMoved(input.right_y, has_no_right_stick)) {
            *value = GetDirection(input.right_y);
            return 4;
        }
        if (IsMoved(input.right_trigger, false)) {
            *value = GetDirection(input.right_trigger);
            return 5;
        }
        break;
    }
    return -1;
}

int IsAnythingUsed() {
    static std::vector<int> s_pads(10);
    std::iota(s_pads.begin(), s_pads.end(), 0);
    int value;
    const int axis = FindMovedAxis(s_pads, &value);
    const int button = FindPressedButton(s_pads);
    return axis == -1 && button == -1 ? -1 : 0;
}

const Drv::Pad::Input& GetInput(int player) {
    return CSystem::GetInstancePtr()->sub_1402ee5d0(player);
}

const Drv::Pad::Input& GetInput() {
    return CSystem::GetInstancePtr()->sub_1402ee5d0(0);
}

int FindConnectedPad() {
    const unsigned int count = Drv::GetDeviceNum(Drv::MODULE_PAD);
    for (unsigned int i = 0; i < count; ++i) {
        if (Drv::Pad::GetStatus(i) == kConnected) return i;
    }
    return -1;
}

int IsHeld(unsigned int buttons) {
    return (CSystem::GetInstancePtr()->sub_1402ee5d0(0).buttons & buttons) != 0;
}

int IsPressed(int player, unsigned int buttons) {
    return (CSystem::GetInstancePtr()->sub_1402ee5d0(player).pressed & buttons) != 0;
}

int IsPressed(unsigned int buttons) {
    return (CSystem::GetInstancePtr()->sub_1402ee5d0(0).pressed & buttons) != 0;
}

int FindPadPressed(unsigned int buttons) {
    const unsigned int count = Drv::GetDeviceNum(Drv::MODULE_PAD);
    for (unsigned int i = 0; i < count; ++i) {
        if (Drv::Pad::GetStatus(i) == kConnected && (Drv::Pad::GetInput(i).pressed & buttons)) return i;
    }
    return -1;
}

int IsRepeated(unsigned int buttons) {
    return (CSystem::GetInstancePtr()->sub_1402ee5d0(0).repeated & buttons) != 0;
}

int FindPadHeld(unsigned int buttons) {
    const unsigned int count = Drv::GetDeviceNum(Drv::MODULE_PAD);
    for (unsigned int i = 0; i < count; ++i) {
        if (Drv::Pad::GetStatus(i) == kConnected && (Drv::Pad::GetInput(i).buttons & buttons)) return i;
    }
    return -1;
}

int IsCancelPressed(int player) {
    const unsigned int button = CSystem::GetInstancePtr()->GetCancelButton();
    return (CSystem::GetInstancePtr()->sub_1402ee5d0(player).pressed & button) != 0;
}

int IsCancelPressed() {
    const unsigned int button = CSystem::GetInstancePtr()->GetCancelButton();
    return (CSystem::GetInstancePtr()->sub_1402ee5d0(0).pressed & button) != 0;
}

int IsDecidePressed(int player) {
    const unsigned int button = CSystem::GetInstancePtr()->GetDecideButton();
    return (CSystem::GetInstancePtr()->sub_1402ee5d0(player).pressed & button) != 0;
}

int IsDecidePressed() {
    const unsigned int button = CSystem::GetInstancePtr()->GetDecideButton();
    return (CSystem::GetInstancePtr()->sub_1402ee5d0(0).pressed & button) != 0;
}

int IsDownPressed() {
    return (CSystem::GetInstancePtr()->sub_1402ee5d0(0).pressed & Drv::Pad::BUTTON_ANY_DOWN) != 0;
}

int IsDownRepeated() {
    return (CSystem::GetInstancePtr()->sub_1402ee5d0(0).repeated & Drv::Pad::BUTTON_ANY_DOWN) != 0 &&
           (CSystem::GetInstancePtr()->sub_1402ee5d0(0).buttons & Drv::Pad::BUTTON_ANY_UP) == 0;
}

int IsLeftHeld() {
    return (CSystem::GetInstancePtr()->sub_1402ee5d0(0).buttons & Drv::Pad::BUTTON_ANY_LEFT) != 0;
}

int IsLeftPressed() {
    return (CSystem::GetInstancePtr()->sub_1402ee5d0(0).pressed & Drv::Pad::BUTTON_ANY_LEFT) != 0;
}

int IsLeftRepeated() {
    return (CSystem::GetInstancePtr()->sub_1402ee5d0(0).repeated & Drv::Pad::BUTTON_ANY_LEFT) != 0 &&
           (CSystem::GetInstancePtr()->sub_1402ee5d0(0).buttons & Drv::Pad::BUTTON_ANY_RIGHT) == 0;
}

int IsRightHeld() {
    return (CSystem::GetInstancePtr()->sub_1402ee5d0(0).buttons & Drv::Pad::BUTTON_ANY_RIGHT) != 0;
}

int IsRightPressed() {
    return (CSystem::GetInstancePtr()->sub_1402ee5d0(0).pressed & Drv::Pad::BUTTON_ANY_RIGHT) != 0;
}

int IsRightRepeated() {
    return (CSystem::GetInstancePtr()->sub_1402ee5d0(0).repeated & Drv::Pad::BUTTON_ANY_RIGHT) != 0 &&
           (CSystem::GetInstancePtr()->sub_1402ee5d0(0).buttons & Drv::Pad::BUTTON_ANY_LEFT) == 0;
}

int IsUpPressed() {
    return (CSystem::GetInstancePtr()->sub_1402ee5d0(0).pressed & Drv::Pad::BUTTON_ANY_UP) != 0;
}

int IsUpRepeated() {
    return (CSystem::GetInstancePtr()->sub_1402ee5d0(0).repeated & Drv::Pad::BUTTON_ANY_UP) != 0 &&
           (CSystem::GetInstancePtr()->sub_1402ee5d0(0).buttons & Drv::Pad::BUTTON_ANY_DOWN) == 0;
}

}  // namespace Pad
}}}  // namespace XG::Game::Common
