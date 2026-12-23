#pragma once
#include <functional>
#include <vector>
#include "Game/Lobby/AiOrderParam.h"

namespace XG {
namespace Game {
namespace Lobby {

class IAiBehavior;
class ILobbyChara;

// Holds the behavior that carries out the order of an AI character. GUESS: all names.
class AiBehaviorControl {
public:
    enum Kind {
        KIND_NONE = -1,
        KIND_FW = 0,
        KIND_MOVE = 1,
        KIND_ACTION = 2,
        KIND_RUN = 3,
        KIND_NPC_MOVE = 4,
    };

    AiBehaviorControl();   // 0x140480610
    ~AiBehaviorControl();  // 0x140480660

    // Creates the behavior of this kind; the current one stays if it has the kind and has not finished.
    void Change(int kind, int result);                                              // 0x140480690
    int Update(float elapsed, const AiOrderParam& order, ILobbyChara* chara);       // 0x140480810, -1: nothing done

private:
    IAiBehavior* m_behavior;  // +0x00
    int m_unk08;              // +0x08, 1 after a change
    AiOrderParam m_order;     // +0x10
    int m_kind;               // +0x70
};
static_assert(sizeof(AiBehaviorControl) == 0x80, "AiBehaviorControl size");

// GUESS: name. One place on the way of an AI character; allocated for each one.
struct AiRoutePoint {
    Eva::EmVector m_position;  // +0x00
    float m_yaw;               // +0x10
    int m_action;              // +0x14
    int m_state;               // +0x18
    unsigned char m_pad1c[0x8];
    int m_unk24;               // +0x24, -1: keep the value of the order
    int m_slow_near;           // +0x28, the rest as in AiOrderParam
    float m_near_distance;     // +0x2c
    float m_near_speed;        // +0x30
    float m_near_speed_rate;   // +0x34
    // GUESS: size
};

// Moves a lobby character without the input of a player: along a route, after the player or as an NPC.
// ILobbyChara +0x608. The class name comes from the RTTI of its std::bind objects; the names of the
// methods and members are GUESSES.
class CharaAi {
public:
    enum Mode {
        MODE_STOP = 0,
        MODE_ROUTE = 1,
        MODE_RUN_TO_PLAYER = 2,
        MODE_MOVE_TO_PLAYER = 3,
        MODE_NPC = 4,
    };

    explicit CharaAi(ILobbyChara* chara);  // 0x140494680
    ~CharaAi();                            // 0x140494750

    void Reset(int mode);                         // 0x140494800
    Eva::EmVector sub_1401a69a0();                // 0x1401a69a0 (folded) the direction to move in
    float sub_140494860();                        // 0x140494860 a factor for the speed
    void Start(int mode);                         // 0x140494880
    void sub_140494900();                         // 0x140494900 the AI stops moving the character
    void sub_140494910(Eva::EmVector direction);  // 0x140494910 the AI sets the direction
    void SetSpeedFactor(float factor);            // 0x140494920
    void sub_140494950(int arg);                  // 0x140494950 the AI brakes
    void sub_140494960(float speed);              // 0x140494960 the AI sets the speed near the place

private:
    void ClearRoute();                 // 0x140494c00
    void PopRoute();                   // 0x140494c80
    int IsRoutePointOrdered();         // 0x140494d30
    void SetMode(int mode);            // 0x140494df0

    // The updates of the modes.
    void UpdateMoveToPlayer(float elapsed);  // 0x140494f10
    void UpdateRunToPlayer(float elapsed);   // 0x140494fa0
    void UpdateRoute(float elapsed);         // 0x140495070
    void UpdateNpc(float elapsed);           // 0x1404951f0

    void sub_1404952b0();      // 0x1404952b0 not read
    void OrderToPlayer();      // 0x140495580
    void OrderNextPoint();     // 0x140495610
    void OrderNextJump();      // 0x140495830

    void ChangeBehavior(int kind) {
        if (m_control != nullptr) {
            m_control->Change(kind, m_result);
        }
    }

    int m_mode;                               // +0x000
    ILobbyChara* m_chara;                     // +0x008
    Eva::EmVector m_unk10;                    // +0x010
    Eva::EmVector m_direction;                // +0x020
    int m_unk30;                              // +0x030
    int m_unk34;                              // +0x034
    int m_unk38;                              // +0x038
    float m_speed_factor;                     // +0x03c
    int m_result;                             // +0x040, an AiConst::BehaviorResultType or -1
    AiBehaviorControl* m_control;             // +0x048
    AiOrderParam m_order;                     // +0x050
    std::vector<AiRoutePoint*> m_route;       // +0x0b0
    int m_unkc8;                              // +0x0c8
    std::function<void(float)> m_update;      // +0x0d0
    float m_near_speed;                       // +0x110
    int m_brake;                              // +0x114
};
static_assert(sizeof(CharaAi) == 0x120, "CharaAi size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
