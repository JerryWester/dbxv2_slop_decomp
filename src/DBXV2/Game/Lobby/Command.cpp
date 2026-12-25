#include "Game/Lobby/Command.h"
#include <cmath>
#include <cstring>
#include "Afx/IFramework.h"
#include "Drv/Pad/PadModule.h"
#include "Eva/EmCamera.h"
#include "Game/Battle/FpfMath.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Lobby/ILobbyChara.h"
#include "ao/System.h"

extern int dat_141588274;  // frames a boost press stays valid
extern int dat_141588280;  // frames between the presses of a double tap

namespace XG {

namespace Drv {
namespace Pad {
XGCORE_API const Input& GetInput(unsigned int device);
}  // namespace Pad
}  // namespace Drv

namespace Game {

namespace Battle {
void MatrixFromQuat(Eva::EmMatrix* out, const Eva::EmQuat* quat);  // 0x140096e50
}  // namespace Battle

namespace Lobby {

namespace {

inline float LengthSquared(const Eva::EmVector& v) {
    float x = v.x;
    float y = v.y;
    float z = v.z;
    return x * x + y * y + z * z;
}

inline float Abs(float value) {
    *reinterpret_cast<unsigned int*>(&value) &= 0x7fffffffu;
    return value;
}

inline Eva::EmVector UnitOf(const Eva::EmVector& q) {
    float lengthSquared = q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w;
    if (lengthSquared == 0.0f) {
        Eva::EmVector identity;
        identity.v = Eva::EmMathConst::qIdentity.v;
        return identity;
    }
    Eva::EmVector length;
    length.v = _mm_set1_ps(sqrtf(lengthSquared));
    return q / length;
}

inline Eva::EmMatrix MatrixOf(const Eva::EmVector& rotation) {
    Eva::EmMatrix matrix;
    Battle::MatrixFromQuat(&matrix, reinterpret_cast<const Eva::EmQuat*>(&rotation));
    return matrix;
}

inline Eva::EmMatrix Multiply(const Eva::EmMatrix& a, const Eva::EmMatrix& b) {
    Eva::EmMatrix r = a;
    return *Battle::PostMultiplyMatrix(&r, &b);
}

inline float VecX(const Eva::EmVector& v) { return _mm_cvtss_f32(v.v); }
inline float VecY(const Eva::EmVector& v) { return _mm_cvtss_f32(_mm_shuffle_ps(v.v, v.v, 0x55)); }
inline float VecZ(const Eva::EmVector& v) { return _mm_cvtss_f32(_mm_shuffle_ps(v.v, v.v, 0xaa)); }

inline Eva::EmVector Turn(const Eva::EmVector& v, const Eva::EmMatrix& m) {
    Eva::EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(m.r[0], _mm_shuffle_ps(v.v, v.v, 0x00)),
                                _mm_mul_ps(m.r[1], _mm_set1_ps(VecY(v)))),
                     _mm_mul_ps(m.r[2], _mm_set1_ps(VecZ(v))));
    return r;
}

inline Eva::EmVector Cross(const Eva::EmVector& a, const Eva::EmVector& b) {
    return Eva::EmVector(b.z * a.y - b.y * a.z, b.x * a.z - b.z * a.x, b.y * a.x - b.x * a.y, a.w);
}

inline float Dot(const Eva::EmVector& a, const Eva::EmVector& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

}  // namespace

inline int Command::CheckStandEdge(int index, unsigned int mask, int ignoreConsumed) {
    if (m_enabled == 0) {
        return 0;
    }
    CheckStandEdgeFunc func;
    return CheckEdge(index, mask, ignoreConsumed, &func);
}

inline void Command::ClearRing() {
    std::memset(m_ring, 0, sizeof(m_ring));
    m_head = 0;
    m_next = 0;
    m_consumed = -1;
    std::memset(m_ring_times, 0, sizeof(m_ring_times));
    m_move_stick = Eva::EmMathConst::vZero;
    m_prev_move_stick = Eva::EmMathConst::vZero;
    m_stick_tilt = 0.0f;
    m_prev_stick_tilt = 0.0f;
    std::memset(&m_locked, 0, sizeof(m_locked));
}

inline void Command::ClearScript() {
    m_unk500 = 0;
    m_unk5a0 = 0;
}

Command::Command(LobbyCommandPad* pad)
    : m_chara(nullptr), m_enabled(0), m_mode(0), m_pad(pad) {
    ClearScript();
    ClearRing();
    m_unk5a4 = 0;
    m_injected = 0;
}

int Command::CheckStandEdgeFunc::Check(Command* command, int index, unsigned int mask, int ignoreConsumed) {
    if (command->m_enabled == 0) {
        return 0;
    }
    CheckStandEdgeFunc func;
    return command->CheckEdge(index, mask, ignoreConsumed, &func);
}

void Command::SetEnabled(int enabled) {
    m_enabled = enabled;
    if (enabled == 0) {
        Reset();
    }
}

inline int Command::IsHeld(int index, unsigned int mask, int ignoreConsumed) {
    if (m_enabled == 0) {
        return 0;
    }
    unsigned int buttons = m_ring[index].m_buttons;
    if (ignoreConsumed == 0 && (buttons & LOBBY_BTN_CONSUMED) != 0) {
        return 0;
    }
    if ((buttons & mask) == mask) {
        return 1;
    }
    return 0;
}

int Command::IsBoostDash() {
    if (m_enabled == 0) {
        return 0;
    }
    return IsHeld(m_head, LOBBY_BTN_BOOST, 0);
}

int Command::IsRideBoostPressed() {
    if (m_enabled == 0) {
        return 0;
    }
    int index = m_head;
    int window = GetTimeWindowFrames(dat_141588274);
    for (int i = 0; i < window; ++i) {
        if (CheckStandEdge(index, LOBBY_BTN_BOOST, 0) != 0) {
            m_consumed = (index - 1) & RING_MASK;
            return 1;
        }
        index = (index - 1) & RING_MASK;
    }
    return 0;
}

int Command::IsButton08Pressed() {
    if (m_enabled == 0) {
        return 0;
    }
    return CheckStandEdge(m_head, LOBBY_BTN_08, 0) != 0;
}

int Command::IsFallHeld() {
    if (m_enabled == 0) {
        return 0;
    }
    if (IsHeld(m_head, LOBBY_BTN_FALL, 1) != 0) {
        return 1;
    }
    return 0;
}

int Command::IsFallPressed() {
    if (m_enabled == 0) {
        return 0;
    }
    if (CheckStandEdge(m_head, LOBBY_BTN_FALL, 0) != 0) {
        return 1;
    }
    int index = m_head;
    if (CheckStandEdge(index, LOBBY_BTN_JUMP, 0) != 0) {
        index = (index - 1) & RING_MASK;
        int window = GetTimeWindowFrames(dat_141588280);
        for (int i = 0; i < window; ++i) {
            if (CheckStandEdge(index, LOBBY_BTN_JUMP, 1) != 0) {
                return 1;
            }
            index = (index - 1) & RING_MASK;
        }
    }
    return 0;
}

int Command::IsRiseHeld() {
    if (m_enabled == 0) {
        return 0;
    }
    return IsHeld(m_head, LOBBY_BTN_JUMP, 1);
}

int Command::IsJumpPressed() {
    if (m_enabled == 0) {
        return 0;
    }
    int index = m_head;
    if (CheckStandEdge(index, LOBBY_BTN_JUMP, 0) != 0) {
        m_consumed = (index - 1) & RING_MASK;
        return 1;
    }
    return 0;
}

int Command::IsStickTilted(float threshold) {
    if (m_enabled != 0 && threshold <= m_stick_tilt) {
        return 1;
    }
    return 0;
}

int Command::IsStickPushed(float threshold) {
    if (m_enabled != 0 && threshold <= m_stick_tilt && threshold > m_prev_stick_tilt) {
        return 1;
    }
    return 0;
}

int Command::IsRide() {
    if (m_enabled == 0) {
        return 0;
    }
    int index = m_head;
    if (CheckStandEdge(index, LOBBY_BTN_RIDE, 0) != 0) {
        m_consumed = (index - 1) & RING_MASK;
        return 1;
    }
    return 0;
}

int Command::IsFollowFall() {
    if (m_enabled == 0) {
        return 0;
    }
    if (IsHeld(m_head, LOBBY_BTN_FOLLOW_FALL, 0) != 0) {
        return 1;
    }
    return 0;
}

int Command::IsFollowRise() {
    if (m_enabled == 0) {
        return 0;
    }
    if (IsHeld(m_head, LOBBY_BTN_FOLLOW_RISE, 0) != 0) {
        return 1;
    }
    return 0;
}

int Command::IsSuiteHeight() {
    if (m_enabled == 0) {
        return 0;
    }
    int index = m_head;
    if (CheckStandEdge(index, LOBBY_BTN_JUMP, 0) != 0) {
        index = (index - 1) & RING_MASK;
        int window = GetTimeWindowFrames(dat_141588280);
        for (int i = 0; i < window; ++i) {
            if (CheckStandEdge(index, LOBBY_BTN_JUMP, 1) != 0) {
                m_consumed = (index - 1) & RING_MASK;
                return 1;
            }
            index = (index - 1) & RING_MASK;
        }
    }
    return 0;
}

int Command::IsTeleport() {
    if (m_enabled == 0) {
        return 0;
    }
    return CheckStandEdge(m_head, LOBBY_BTN_TELEPORT, 0) != 0;
}

Eva::EmVector Command::GetMoveStick() { return m_move_stick; }

float Command::GetStickTilt() { return m_stick_tilt; }

Eva::EmVector Command::GetCameraStick() {
    if (m_chara != nullptr && m_pad != nullptr && m_chara->CanMoveCamera() != 0) {
        return m_pad->m_camera_stick;
    }
    return Eva::EmMathConst::vW;
}

inline void Command::AdvanceRing() {
    m_ring_times[m_next] = Afx::IFramework::GetInstance()->DoGetTimer()->GetTotalTime();
    m_head = m_next;
    m_next = (m_next + 1) & RING_MASK;
}

void Command::PostUpdate() {
    if (m_enabled == 0) {
        return;
    }
    if (m_consumed >= 0) {
        int index = m_head;
        for (int i = 0; i < RING_SIZE; ++i) {
            LobbyInputFrame& frame = m_ring[index];
            frame.m_buttons |= LOBBY_BTN_CONSUMED;
            if (m_consumed == index) {
                break;
            }
            index = (index - 1) & RING_MASK;
        }
    }
    m_consumed = -1;
    if ((m_chara->m_flags3c8 & LOBBY_CHARA_NO_INPUT) != 0) {
        m_ring[m_next].m_buttons = 0;
    }
    if (m_injected == 0) {
        AdvanceRing();
    }
    m_injected = 0;
}

void Command::PreUpdate() {
    if (m_enabled == 0) {
        return;
    }
    m_prev_move_stick = m_move_stick;
    m_prev_stick_tilt = m_stick_tilt;
    int kind = m_chara->m_unk39c;
    switch (kind) {
    case 1:
    case 3:
        if (m_mode == 0) {
            m_mode = 1;
            return;
        }
        break;
    }
    if ((kind == 0 || kind == 2) && m_mode != 0) {
        m_mode = 0;
    }
}

void Command::ClearInput() {
    ClearRing();
    m_injected = 0;
}

void Command::Reset() {
    m_enabled = 0;
    ClearScript();
    ClearRing();
    m_unk5a4 = 0;
    m_injected = 0;
}

void Command::InjectButtons(unsigned int buttons) {
    if (m_enabled == 0) {
        return;
    }
    LobbyInputFrame frame;
    frame.m_stick = Eva::EmMathConst::vZero;
    frame.m_buttons = buttons;
    frame.m_unk04 = 0;
    m_ring[m_next] = frame;
    AdvanceRing();
    m_injected = 1;
}

void Command::InjectFrame(unsigned int buttons, unsigned int unk04) {
    if (m_enabled == 0) {
        return;
    }
    LobbyInputFrame frame;
    frame.m_stick = Eva::EmMathConst::vZero;
    frame.m_buttons = buttons;
    frame.m_unk04 = unk04;
    m_ring[m_next] = frame;
    AdvanceRing();
    m_injected = 1;
}

void Command::InjectStick(float x, float y) {
    m_move_stick.v = _mm_setr_ps(x, y, 0.0f, 0.0f);
    float lengthSquared = LengthSquared(m_move_stick);
    if (lengthSquared > 1.0f) {
        float length = sqrtf(lengthSquared);
        if (length != 0.0f) {
            m_move_stick.v = _mm_mul_ps(_mm_set1_ps(1.0f / length), m_move_stick.v);
        }
    }
    if (m_pad == nullptr) {
        m_ring[m_next].m_stick = m_move_stick;
    }
}

void Command::SetStickTilt(float tilt) {
    m_stick_tilt = tilt;
    if (tilt > 1.0f) {
        m_stick_tilt = 1.0f;
    } else if (tilt < 0.0f) {
        m_stick_tilt = 0.0f;
    }
}

void Command::SamplePad() {
    LobbyCommandPad* pad = m_pad;
    if (ao::System::GetInstance()->IsSystemUiActive()) {
        if (m_enabled == 0 && pad != nullptr) {
            m_locked.m_buttons = 0;
            m_locked.m_unk04 = 0;
            m_locked.m_stick = Eva::EmMathConst::vZero;
            return;
        }
        LobbyInputFrame& frame = m_ring[m_next];
        frame.m_buttons = 0;
        frame.m_unk04 = 0;
        frame.m_stick = Eva::EmMathConst::vZero;
        m_move_stick = Eva::EmMathConst::vZero;
        frame.m_stick = m_move_stick;
        m_stick_tilt = 0.0f;
        if (m_unk500 != 0) {
            sub_1403c12c0(&m_move_stick, 0);
        }
        return;
    }
    if (m_enabled == 0) {
        if (pad == nullptr) {
            return;
        }
        m_locked.m_buttons = 0;
        m_locked.m_unk04 = 0;
        m_locked.m_stick = Eva::EmMathConst::vZero;
        if (pad->m_buttons[0]->IsHeld() != 0) {
            m_locked.m_buttons |= LOBBY_BTN_BOOST;
        }
        if (pad->m_buttons[1]->IsHeld() != 0) {
            m_locked.m_buttons |= LOBBY_BTN_JUMP;
        }
        if (pad->m_buttons[2]->IsHeld() != 0) {
            m_locked.m_buttons |= LOBBY_BTN_FALL;
        }
        if (pad->m_buttons[11]->IsHeld() != 0) {
            m_locked.m_buttons |= LOBBY_BTN_08;
        }
        if (pad->m_buttons[3]->IsHeld() != 0) {
            m_locked.m_buttons |= LOBBY_BTN_RIDE;
        }
        return;
    }
    LobbyInputFrame& frame = m_ring[m_next];
    frame.m_buttons = 0;
    frame.m_unk04 = 0;
    frame.m_stick = Eva::EmMathConst::vZero;
    if (m_mode != 0 || pad == nullptr) {
        return;
    }
    if ((m_locked.m_buttons & LOBBY_BTN_BOOST) != 0 && pad->m_buttons[0]->IsHeld() == 0) {
        m_locked.m_buttons &= ~LOBBY_BTN_BOOST;
    }
    if ((m_locked.m_buttons & LOBBY_BTN_JUMP) != 0 && pad->m_buttons[1]->IsHeld() == 0) {
        m_locked.m_buttons &= ~LOBBY_BTN_JUMP;
    }
    if ((m_locked.m_buttons & LOBBY_BTN_FALL) != 0 && pad->m_buttons[2]->IsHeld() == 0) {
        m_locked.m_buttons &= ~LOBBY_BTN_FALL;
    }
    if ((m_locked.m_buttons & LOBBY_BTN_08) != 0 && pad->m_buttons[11]->IsHeld() == 0) {
        m_locked.m_buttons &= ~LOBBY_BTN_08;
    }
    if ((m_locked.m_buttons & LOBBY_BTN_RIDE) != 0 && pad->m_buttons[3]->IsHeld() == 0) {
        m_locked.m_buttons &= ~LOBBY_BTN_RIDE;
    }
    if (m_unk500 != 0) {
        sub_1403c12c0(&m_pad->m_move_stick, 0);
    }
    m_move_stick = pad->m_move_stick;
    frame.m_stick = pad->m_move_stick;
    m_stick_tilt = LengthSquared(pad->m_move_stick);
    for (int i = 0; i < LobbyCommandPad::BUTTON_COUNT; ++i) {
        if (pad->m_buttons[i] == nullptr) {
            return;
        }
    }
    if ((m_locked.m_buttons & LOBBY_BTN_BOOST) == 0 && pad->m_buttons[0]->IsHeld() != 0) {
        frame.m_buttons |= LOBBY_BTN_BOOST;
    }
    if ((m_locked.m_buttons & LOBBY_BTN_JUMP) == 0 && pad->m_buttons[1]->IsHeld() != 0) {
        frame.m_buttons |= LOBBY_BTN_JUMP;
    }
    if ((m_locked.m_buttons & LOBBY_BTN_FALL) == 0 && pad->m_buttons[2]->IsHeld() != 0) {
        frame.m_buttons |= LOBBY_BTN_FALL;
    }
    if ((m_locked.m_buttons & LOBBY_BTN_08) == 0 && pad->m_buttons[11]->IsHeld() != 0) {
        frame.m_buttons |= LOBBY_BTN_08;
    }
    if ((m_locked.m_buttons & LOBBY_BTN_RIDE) == 0 && pad->m_buttons[3]->IsHeld() != 0) {
        frame.m_buttons |= LOBBY_BTN_RIDE;
    }
}

int Command::CheckEdge(int index, unsigned int mask, int ignoreConsumed, CheckEdgeFunc* func) {
    if (m_enabled == 0) {
        return 0;
    }
    if (mask != 0 && (mask & (mask - 1)) != 0) {
        for (int i = 0; i < 32; ++i) {
            unsigned int bit = 1u << i;
            if ((mask & bit) != 0 && func->Check(this, index, bit, ignoreConsumed) == 0) {
                return 0;
            }
        }
        return 1;
    }
    unsigned int current = m_ring[index].m_buttons;
    if (ignoreConsumed == 0 && (current & LOBBY_BTN_CONSUMED) != 0) {
        return 0;
    }
    unsigned int previous = m_ring[(index - 1) & RING_MASK].m_buttons;
    if (ignoreConsumed == 0 && (previous & LOBBY_BTN_CONSUMED) != 0) {
        return 0;
    }
    return func->TestBits(current, previous, mask);
}

int Command::GetTimeWindowFrames(int frames) {
    int index = m_head;
    int count = 0;
    float now = Afx::IFramework::GetInstance()->DoGetTimer()->GetTotalTime();
    float limit = static_cast<float>(frames) / Common::GetNominalFrameRate();
    while (now - m_ring_times[index] <= limit) {
        if (++count >= RING_SIZE) {
            break;
        }
        index = (index - 1) & RING_MASK;
    }
    return count < RING_SIZE ? count + 1 : count;
}

// Tilting the pad down, or shaking it, moves the stick while the player leaves
// it alone.
void Command::sub_1403c12c0(Eva::EmVector* stick, int index) {
    LobbyInputFrame& frame = m_ring[m_next];
    const Eva::EmMatrix& rest = m_motion_rest[index];
    if (stick->x != 0.0f || stick->y != 0.0f) {
        return;
    }
    // GUESS: the last three numbers of a motion are the acceleration, and the
    // first four the rotation (x, y, z, w). The header of xgcore names them
    // after their start values.
    Eva::EmVector acceleration;
    acceleration.v = _mm_set_ps(0.0f, Drv::Pad::GetInput(m_pad->m_index).motions[index].rotation_z,
                                Drv::Pad::GetInput(m_pad->m_index).motions[index].rotation_y,
                                Drv::Pad::GetInput(m_pad->m_index).motions[index].rotation_x);
    float power = Dot(acceleration, acceleration);
    float change = Abs(power - m_motion_power[index]);
    if (change > 0.01f || m_motion_times[index] > 0.0f) {
        if (m_motion_times[index] <= 0.0f) {
            m_motion_times[index] = 0.5f;
        }
        Eva::EmVector rotation;
        rotation.v = _mm_set_ps(Drv::Pad::GetInput(m_pad->m_index).motions[index].rotation_w,
                                Drv::Pad::GetInput(m_pad->m_index).motions[index].unk08,
                                Drv::Pad::GetInput(m_pad->m_index).motions[index].unk04,
                                Drv::Pad::GetInput(m_pad->m_index).motions[index].unk00);
        Eva::EmMatrix turn = Multiply(MatrixOf(UnitOf(rotation)), rest);

        Eva::EmVector down = -Eva::EmMathConst::vUp;
        Eva::EmVector turned = Turn(down, turn);
        Eva::EmVector axis = Cross(turned, down);
        float angle = acosf(Dot(down, turned)) * -57.2957764f;
        if (axis.x < 0.0f) {
            angle = -angle;
        }
        if (angle < -60.0f) {
            if (m_unk5a0 == 0) {
                stick->y = -1.0f;
                ++m_unk5a0;
            }
        } else if (angle > 30.0f) {
            stick->y = 1.0f;
        } else {
            m_unk5a0 = 0;
        }

        if (m_unk5a0 < 1) {
            Eva::EmVector left = -Eva::EmMathConst::vX;
            Eva::EmVector side = Turn(left, turn);
            Eva::EmVector sideAxis = Cross(side, left);
            float sideAngle = acosf(Dot(left, side)) * -57.2957764f;
            if (sideAxis.y < 0.0f) {
                sideAngle = -sideAngle;
            }
            if (sideAngle < -30.0f) {
                stick->x = -1.0f;
            } else if (sideAngle > 30.0f) {
                stick->x = 1.0f;
            }
        }
        if (index == 0 && (m_locked.m_buttons & LOBBY_BTN_08) == 0 && m_unk5a0 >= 1) {
            frame.m_buttons |= LOBBY_BTN_08;
        }
    }
    if (m_motion_times[index] > 0.0f) {
        m_motion_times[index] -= Common::GetFrameDelta();
        if (m_motion_times[index] < 0.0f) {
            m_motion_times[index] = 0.0f;
        }
    }
    m_motion_power[index] = power;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
