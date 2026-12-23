#pragma once
#include "Eva/EmMath.h"

namespace XG {
namespace Game {
namespace Lobby {

// What the AI wants a character to do. The name comes from RTTI, those of the members are GUESSES.
class AiOrderParam {
public:
    AiOrderParam() {
        m_type = 0;
        m_position = Eva::EmMathConst::vZero;
        m_yaw = 0.0f;
        m_action = -1;
        m_state = -1;
        m_unk2c = 1;
        m_keep_height = 0;
        m_unk34 = 0;
        m_unk38 = 0;
        m_unk3c = 0;
        m_slow_near = 0;
        m_near_speed_rate = 0.0f;
        m_no_brake = 0;
        m_near_distance = 0.0f;
        m_near_speed = 0.0f;
    }

    // No order: stay where you are.
    void Clear() {
        m_position = Eva::EmMathConst::vZero;
        m_yaw = 0.0f;
        m_action = -1;
        m_state = -1;
        m_type = 0;
        m_unk2c = 1;
        m_keep_height = 0;
    }

    void Set(Eva::EmVector position, float yaw, int action, int state, int arg = -1) {
        m_position = position;
        m_yaw = yaw;
        m_action = action;
        m_state = state;
        m_type = 1;
        m_unk2c = 0;
        m_keep_height = 0;
        m_unk34 = 0;
        m_unk38 = 0;
        if (arg != -1) {
            m_unk3c = arg;
        }
        m_near_speed_rate = 0.0f;
        m_no_brake = 0;
        m_slow_near = 0;
        m_near_distance = 0.0f;
        m_near_speed = 0.0f;
    }

    void SetSlowNear(float distance, float speed, float rate) {
        m_slow_near = 1;
        m_near_distance = distance;
        m_near_speed = speed;
        m_near_speed_rate = rate;
    }

    int m_type;                   // +0x00, 0: no order
    unsigned char m_pad04[0xc];
    Eva::EmVector m_position;     // +0x10
    float m_yaw;                  // +0x20, radians
    int m_action;                 // +0x24, see ILobbyChara::PlayAction
    int m_state;                  // +0x28, a LobbyCharaStateId
    int m_unk2c;                  // +0x2c
    int m_keep_height;            // +0x30, no rising and falling while walking
    int m_unk34;                  // +0x34
    int m_unk38;                  // +0x38
    int m_unk3c;                  // +0x3c, kept when a new order does not give it
    int m_slow_near;              // +0x40, change the speed near the place
    float m_near_distance;        // +0x44
    float m_near_speed;           // +0x48
    float m_near_speed_rate;      // +0x4c, added for each second
    int m_no_brake;               // +0x50, 1: stop at once at the place
    unsigned char m_pad54[0xc];
};
static_assert(sizeof(AiOrderParam) == 0x60, "AiOrderParam size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
