#include "Game/Lobby/Command.h"
#include <string.h>
#include "Drv/Drv.h"
#include "Drv/Pad/PadModule.h"
#include "Game/Common/KeyboardSystem.h"
#include "Game/Common/Pad/CSystem.h"

namespace XG {
namespace Game {
namespace Lobby {

extern int dat_141588284;                  // one bit for each action map in use
extern const LobbyPadMasks dat_141084200;  // the standard masks

namespace {

enum Key {  // DirectInput codes
    DIK_ESCAPE = 0x01,
    DIK_LEFT = 0xcb,
    DIK_RIGHT = 0xcd
};

}  // namespace

inline void LobbyCommandPad::Release() {
    if (m_action_map[0] != 0) {
        Drv::DeleteActionMap(m_action_map);
        memset(m_action_map, 0, sizeof(m_action_map));
    }
    if (m_index >= 0) {
        dat_141588284 &= ~(1 << m_index);
    }
    m_index = -1;
}

LobbyCommandPad::~LobbyCommandPad() {
    Release();
}

int LobbyCommandPad::sub_1403c2110() {
    return m_buttons[8]->vf05();
}

int LobbyCommandPad::sub_1403c2120() {
    return m_buttons[16] != nullptr ? m_buttons[16]->vf06() : 0;
}

int LobbyCommandPad::sub_1403c2140() {
    if (Common::Pad::GetInput().pressed & 0x100000u) {
        return 1;
    }
    return m_buttons[14] != nullptr ? m_buttons[14]->vf06() : 0;
}

int LobbyCommandPad::sub_1403c2180() {
    if (Common::Pad::GetInput().pressed & 0x400000u) {
        return 1;
    }
    return m_buttons[15] != nullptr ? m_buttons[15]->vf06() : 0;
}

int LobbyCommandPad::sub_1403c21c0() {
    if (Common::Pad::GetInput().pressed & 0x200000u) {
        return 1;
    }
    return m_buttons[13] != nullptr ? m_buttons[13]->vf06() : 0;
}

int LobbyCommandPad::sub_1403c2200() {
    if (Common::Pad::GetInput().buttons & 0x8000000u) {
        return 1;
    }
    return m_buttons[12] != nullptr ? m_buttons[12]->vf05() : 0;
}

int LobbyCommandPad::sub_1403c2240() {
    return Common::Keyboard::IsPressed(DIK_LEFT) || (Common::Pad::GetInput().pressed & 4) != 0;
}

int LobbyCommandPad::sub_1403c2270() {
    return Common::Keyboard::IsPressed(DIK_RIGHT) || (Common::Pad::GetInput().pressed & 8) != 0;
}

int LobbyCommandPad::sub_1403c22a0() {
    return (Common::Pad::GetInput().pressed & 0x800000u) != 0 || Common::Keyboard::IsPressed(DIK_ESCAPE);
}

int LobbyCommandPad::sub_1403c22d0() {
    if (Common::Pad::IsPressed(2)) {
        return 1;
    }
    if (m_buttons[17] == nullptr) {
        return 0;
    }
    return m_buttons[17]->vf06();
}

int LobbyCommandPad::sub_1403c2320() {
    return Common::Pad::IsPressed(1) || (m_buttons[19] != nullptr && m_buttons[19]->vf06());
}

int LobbyCommandPad::sub_1403c2370() {
    if (Common::Pad::GetInput().buttons & 0x8000000u) {
        return 1;
    }
    return m_buttons[18] != nullptr ? m_buttons[18]->vf05() : 0;
}

int LobbyCommandPad::sub_1403c23c0() {
    if (Common::Pad::GetInput().repeated & 0x8000000u) {
        return 1;
    }
    return m_buttons[18] != nullptr ? m_buttons[18]->vf08() : 0;
}

void LobbyCommandPad::KeepStick() {
    m_kept_stick = m_move_stick;
    m_paused = 0;
    m_unk154 = m_unk150;
}

void LobbyCommandPad::ClearSticks() {
    m_move_stick = Eva::EmMathConst::vZero;
    m_camera_stick = Eva::EmMathConst::vZero;
    m_paused = 0;
    m_kept_stick = Eva::EmMathConst::vZero;
    m_unk150 = 0;
    m_unk154 = 0;
}

void LobbyCommandPad::sub_1403c24a0(unsigned int kind, int arg2) {
    if (kind > 0 || m_index < 0) {
        return;
    }
    m_kind13c = kind;
    sub_1403c1b50(m_index, arg2, 0, nullptr);
}

void LobbyCommandPad::Update() {
    if (m_paused == 0 && m_update) {
        m_update();
    }
}

void LobbyCommandPad::Init() {
    Release();
    for (int i = 0; i < BUTTON_COUNT; ++i) {
        m_buttons[i] = nullptr;
    }
    for (int i = 0; i < 6; ++i) {
        m_unka0[i] = nullptr;
    }
    m_masks = dat_141084200;
    m_move_stick = Eva::EmMathConst::vZero;
    m_camera_stick = Eva::EmMathConst::vZero;
    m_paused = 0;
    m_kept_stick = Eva::EmMathConst::vZero;
    m_unk150 = 0;
    m_unk154 = 0;
    m_update = std::bind(&LobbyCommandPad::sub_1403c2760, this);
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
