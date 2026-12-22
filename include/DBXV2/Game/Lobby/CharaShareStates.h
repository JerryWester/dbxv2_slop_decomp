#pragma once
#include <string.h>
#include <functional>
#include <vector>
#include "Game/Lobby/CharaStateShareBase.h"
#include "Game/Lobby/CharaShareStateBoostDash.h"

// The lobby states that do not have their own unit yet. The members come from
// the constructors, which the factory CharaStateShareBase::Create expands;
// their meaning is not recovered.

namespace XG {
namespace Game {
namespace Sound {
class Handle;
}

namespace Lobby {

class CharaShareStateFw : public CharaStateShareBase {
public:
    explicit CharaShareStateFw(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_FW, -1), m_unknown38(0), m_action3c(-1), m_time40(0.0f), m_idleAction44(-1), m_idleAction48(-1) {}
    ~CharaShareStateFw() override {}  // 0x1404a2240 (deleting)
    void vf01() override;              // 0x1404b6ab0
    int vf03(float elapsed) override;  // 0x1404b6cf0

private:
    void PlayStandAction();                 // 0x1404b6e70
    void UpdateIdle(float elapsed);         // 0x1404b6f80
    void UpdateIdleMotion(float elapsed);   // 0x1404b7120

    int m_unknown38;
    int m_action3c;                      // -1, or the action to leave when it has ended
    float m_time40;
    int m_idleAction44;                  // start of the idle motion
    int m_idleAction48;                  // its second part
    std::vector<int> m_idleMotions50;    // the motions to choose from
    std::function<void(float)> m_update;  // 0x68
};
static_assert(sizeof(CharaShareStateFw) == 0xa8, "CharaShareStateFw size");

class CharaShareStateWalk : public CharaStateShareBase {
public:
    explicit CharaShareStateWalk(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_WALK, -1), m_moving38(0), m_rising3c(0), m_falling40(0), m_unknown44(0), m_unknown48(0), m_unknown4c(0), m_unknown50(0), m_time54(0.0f), m_previousAction58(-1), m_unknown60(nullptr), m_toRun68(0) {}
    ~CharaShareStateWalk() override { StopSound(); }  // 0x1404a2670 (deleting)
    void vf01() override;              // 0x1404bb5f0
    void vf02() override;              // 0x1404b9e90 (folded with Run)
    int vf03(float elapsed) override;  // 0x1404bb750
    float vf05() override;             // 0x14011b7e0 (folded)

private:
    void StopSound();                // 0x1404ba750 (folded with Run)
    void UpdateVerticalInput();      // 0x1404bbe30
    int UpdateAction(int entering);  // 0x1404bbad0
    void UpdateVerticalMove();       // 0x1404ba800 (folded with Run)
    void UpdateSound(int action);
    void PlayLoopSound();
    void StopLoopSound();
    int IsLoopSoundPlaying();
    long long IsFlightWanted();

    int m_moving38;          // 1 on the ground or after half a second
    int m_rising3c;
    int m_falling40;
    int m_unknown44;
    int m_unknown48;
    int m_unknown4c;
    int m_unknown50;
    float m_time54;          // seconds
    int m_previousAction58;
    void* m_unknown60;
    int m_toRun68;  // the next state is run, which keeps the sound
};
static_assert(sizeof(CharaShareStateWalk) == 0x70, "CharaShareStateWalk size");

class CharaShareStateRun : public CharaStateShareBase {
public:
    explicit CharaShareStateRun(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_RUN, -1), m_moving38(0), m_rising3c(0), m_falling40(0), m_unknown44(0), m_unknown48(0), m_unknown4c(0), m_unknown50(0), m_time54(0.0f), m_previousAction58(-1), m_unknown60(nullptr), m_toWalk68(0) {}
    ~CharaShareStateRun() override { StopSound(); }  // 0x1404a25a0 (deleting)
    void vf01() override;              // 0x1404b9f40
    void vf02() override;              // 0x1404b9e90 (folded with Walk)
    int vf03(float elapsed) override;  // 0x1404ba0a0
    float vf05() override;             // 0x1404b9f00
    float vf06() override;             // 0x1404b9f20

private:
    void StopSound();                // 0x1404ba750 (folded with Walk)
    void UpdateVerticalInput();      // 0x1404ba770
    int UpdateAction(int entering);  // 0x1404ba3f0
    void UpdateVerticalMove();       // 0x1404ba800 (folded with Walk)
    void UpdateSound(int action);
    void PlayLoopSound();
    void StopLoopSound();
    int IsLoopSoundPlaying();
    long long IsFlightWanted();

    int m_moving38;          // 1 on the ground or after half a second
    int m_rising3c;
    int m_falling40;
    int m_unknown44;
    int m_unknown48;
    int m_unknown4c;
    int m_unknown50;
    float m_time54;          // seconds
    int m_previousAction58;
    void* m_unknown60;
    int m_toWalk68;  // the next state is walk, which keeps the sound
};
static_assert(sizeof(CharaShareStateRun) == 0x70, "CharaShareStateRun size");

class CharaShareStateJump : public CharaStateShareBase {
public:
    explicit CharaShareStateJump(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_JUMP, -1), m_held38(0), m_fromAir3c(0), m_unknown40(0), m_startY44(0.0f), m_heldTime48(0.0f) {}
    void vf01() override;               // 0x1404b7210
    int vf03(float elapsed) override;   // 0x1404b7410
    void vf04(float elapsed) override;  // 0x1404b73b0

private:
    void Land(int action);

    int m_held38;        // the jump button is held
    int m_fromAir3c;
    int m_unknown40;
    float m_startY44;    // height at the start
    float m_heldTime48;  // seconds
};
static_assert(sizeof(CharaShareStateJump) == 0x50, "CharaShareStateJump size");

class CharaShareStateRise : public CharaStateShareBase {
public:
    explicit CharaShareStateRise(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_RISE, -1), m_started38(0) {}
    void vf01() override;              // 0x1404b9c80
    void vf02() override;              // 0x1404b9c30
    int vf03(float elapsed) override;  // 0x1404b9ce0
    float vf05() override;             // 0x14011b7e0 (folded)

private:
    int m_started38;  // the rise action plays
};
static_assert(sizeof(CharaShareStateRise) == 0x40, "CharaShareStateRise size");

class CharaShareStateFall : public CharaStateShareBase {
public:
    explicit CharaShareStateFall(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_FALL, -1) {}
    void vf01() override;              // 0x1404b63c0
    void vf02() override;              // 0x1404b6390 (folded with SuiteHeight)
    int vf03(float elapsed) override;  // 0x1404b6450
};
static_assert(sizeof(CharaShareStateFall) == 0x38, "CharaShareStateFall size");

class CharaShareStateFreeFall : public CharaStateShareBase {
public:
    explicit CharaShareStateFreeFall(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_FREE_FALL, -1), m_held38(0), m_fromAir3c(0), m_unknown40(0), m_startY44(0.0f), m_heldTime48(0.0f) {}
    void vf01() override;               // 0x1404b65e0
    int vf03(float elapsed) override;   // 0x1404b67a0
    void vf04(float elapsed) override;  // 0x1404b6740

private:
    void Land(int action);

    int m_held38;        // the jump button is held
    int m_fromAir3c;
    int m_unknown40;
    float m_startY44;    // height at the start
    float m_heldTime48;  // seconds
};
static_assert(sizeof(CharaShareStateFreeFall) == 0x50, "CharaShareStateFreeFall size");

class CharaShareStateSuiteHeight : public CharaStateShareBase {
public:
    explicit CharaShareStateSuiteHeight(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_SUITE_HEIGHT, -1) {}
    void vf01() override;              // 0x1404bab80
    void vf02() override;              // 0x1404b6390 (folded with Fall)
    int vf03(float elapsed) override;  // 0x1404bac20
};
static_assert(sizeof(CharaShareStateSuiteHeight) == 0x38, "CharaShareStateSuiteHeight size");

class CharaShareStateRideStart : public CharaStateShareBase {
public:
    explicit CharaShareStateRideStart(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_FW, -1), m_delay38(0.0f) {}
    void vf01() override;              // 0x1404b9a20
    int vf03(float elapsed) override;  // 0x1404b9b70

private:
    float m_delay38;  // seconds before the state looks at the action
};
static_assert(sizeof(CharaShareStateRideStart) == 0x40, "CharaShareStateRideStart size");

class CharaShareStateRideFw : public CharaStateShareBase {
public:
    explicit CharaShareStateRideFw(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_FW, -1), m_unknown38(0), m_action3c(-1), m_time40(0.0f), m_idleAction44(-1), m_idleAction48(-1) {}
    ~CharaShareStateRideFw() override {}  // 0x1404a2430 (deleting)
    void vf01() override;               // 0x1404b91c0
    int vf03(float elapsed) override;   // 0x1404b9310
    void vf04(float elapsed) override;  // 0x1404b8650 (folded with RideBoost)

private:
    void UpdateNone(float elapsed);     // 0x14001f580 (folded, empty)

    int m_unknown38;
    int m_action3c;                      // -1, or the action to leave when it has ended
    float m_time40;
    int m_idleAction44;                  // start of the idle motion
    int m_idleAction48;                  // its second part
    std::vector<int> m_idleMotions50;    // the motions to choose from
    std::function<void(float)> m_update;  // 0x68
};
static_assert(sizeof(CharaShareStateRideFw) == 0xa8, "CharaShareStateRideFw size");

class CharaShareStateRideRun : public CharaStateShareBase {
public:
    explicit CharaShareStateRideRun(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_RUN, -1), m_unknown38(0), m_unknown3c(0), m_unknown40(0), m_unknown44(0), m_unknown48(0), m_unknown4c(0), m_unknown50(0), m_time54(0.0f), m_unknown58(-1), m_sound60(nullptr) {}
    ~CharaShareStateRideRun() override { vf02(); }  // 0x1404a2550 (deleting)
    void vf01() override;                           // 0x1404b9640
    void vf02() override;                           // 0x1404b9590
    int vf03(float elapsed) override;               // 0x1404b9810
    void vf04(float elapsed) override;              // 0x1404b8650 (folded with RideBoost)
    float vf05() override;                          // 0x1404b95e0
    float vf06() override;                          // 0x1404b9600

private:
    void UpdateSound();

    int m_unknown38;
    int m_unknown3c;
    int m_unknown40;
    int m_unknown44;
    int m_unknown48;
    int m_unknown4c;
    int m_unknown50;
    float m_time54;     // seconds since the action started
    int m_unknown58;    // the last action
    Sound::Handle* m_sound60;
};
static_assert(sizeof(CharaShareStateRideRun) == 0x68, "CharaShareStateRideRun size");

class CharaShareStateRideReboost : public CharaStateShareBase {
public:
    explicit CharaShareStateRideReboost(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_FW, -1), m_unknown38(0), m_action3c(-1), m_time40(0.0f) {}
    ~CharaShareStateRideReboost() override {}  // 0x1404a24c0 (deleting)
    void vf01() override;
    int vf03(float elapsed) override;
    void vf04(float elapsed) override;

private:
    int m_unknown38;
    int m_action3c;
    float m_time40;
    std::vector<int> m_idleMotions48;
    std::function<void(float)> m_update;  // 0x60
};
static_assert(sizeof(CharaShareStateRideReboost) == 0xa0, "CharaShareStateRideReboost size");

class CharaShareStateRideBrake : public CharaStateShareBase {
public:
    explicit CharaShareStateRideBrake(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_FW, -1), m_unknown38(0), m_action3c(-1), m_time40(0.0f) {}
    ~CharaShareStateRideBrake() override {}  // 0x1404a2310 (deleting)
    void vf01() override;
    int vf03(float elapsed) override;
    void vf04(float elapsed) override;

private:
    int GetBrakeAction();

    int m_unknown38;
    int m_action3c;
    float m_time40;
    std::vector<int> m_idleMotions48;
    std::function<void(float)> m_update;  // 0x60
};
static_assert(sizeof(CharaShareStateRideBrake) == 0xa0, "CharaShareStateRideBrake size");

class CharaShareStateRideCrash : public CharaStateShareBase {
public:
    explicit CharaShareStateRideCrash(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_FW, -1), m_unknown38(0) {}
    ~CharaShareStateRideCrash() override {}  // 0x1404a23a0 (deleting)
    void vf01() override;
    int vf03(float elapsed) override;

private:
    int m_unknown38;
    std::vector<int> m_idleMotions40;
    std::function<void(float)> m_update;  // 0x58
};
static_assert(sizeof(CharaShareStateRideCrash) == 0x98, "CharaShareStateRideCrash size");

class CharaShareStateRideEnd : public CharaStateShareBase {
public:
    explicit CharaShareStateRideEnd(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_FW, -1) {}
    void vf01() override;              // 0x1404b8e70
    int vf03(float elapsed) override;  // 0x1404b8fa0
};
static_assert(sizeof(CharaShareStateRideEnd) == 0x38, "CharaShareStateRideEnd size");

class CharaShareStateTeleport : public CharaStateShareBase {
public:
    explicit CharaShareStateTeleport(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_TELEPORT, -1) {
        m_func = nullptr;
        m_petWaiting78 = 0;
    }
    ~CharaShareStateTeleport() override {}  // 0x1404a25f0 (deleting)
    void vf01() override;              // 0x1404bb160
    void vf02() override;              // 0x1404bb150
    int vf03(float elapsed) override;  // 0x1404bb2a0

private:
    int UpdateLeave(float elapsed);   // 0x1404bb450
    int UpdateArrive(float elapsed);  // 0x1404bb320
    int SelectAction(int action, int walkOnly, int ride, int ride3);

    std::function<int(float)> m_func;  // 0x38
    int m_petWaiting78;                // the pet of the ride starts again after the teleport
};
static_assert(sizeof(CharaShareStateTeleport) == 0x80, "CharaShareStateTeleport size");

class CharaShareStateTalk : public CharaStateShareBase {
public:
    explicit CharaShareStateTalk(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_TALK, -1), m_unknown38(0), m_action3c(-1) {}
    void vf01() override;              // 0x1404bad70
    int vf03(float elapsed) override;  // 0x1404baed0

private:
    int m_unknown38;
    int m_action3c;  // -1, or the action to leave when it has ended
};
static_assert(sizeof(CharaShareStateTalk) == 0x40, "CharaShareStateTalk size");

class CharaShareStateEmotion : public CharaStateShareBase {
public:
    explicit CharaShareStateEmotion(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_EMOTION, -1), m_unknown38(0), m_unknown3c(-1), m_action40(-1), m_endAction44(-1) {}
    void vf01() override;              // 0x1404b6260
    int vf03(float elapsed) override;  // 0x1404b62a0

private:
    int m_unknown38;
    int m_unknown3c;
    int m_action40;     // the emotion
    int m_endAction44;  // the action that ends it, the next id
};
static_assert(sizeof(CharaShareStateEmotion) == 0x48, "CharaShareStateEmotion size");

class CharaShareStateScript : public CharaStateShareBase {
public:
    explicit CharaShareStateScript(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_SCRIPT, -1), m_unknown38(0), m_unknown3c(-1) {}
    void vf01() override;              // 0x1404ba910
    void vf02() override;              // 0x1404ba8c0
    int vf03(float elapsed) override;  // 0x1404ba9d0
    float vf05() override;             // 0x14011b7e0 (folded)

private:
    int m_unknown38;
    int m_unknown3c;
};
static_assert(sizeof(CharaShareStateScript) == 0x40, "CharaShareStateScript size");

// Its constructor is in the unit of the state.
class CharaShareStateNone : public CharaStateShareBase {
public:
    explicit CharaShareStateNone(ILobbyChara* chara);  // 0x1404b7840
    ~CharaShareStateNone() override {}                 // 0x1404b78b0 (deleting)
    void vf01() override;                              // 0x1404b7930
    int vf03(float elapsed) override;                  // 0x1404b7be0
    void vf04(float elapsed) override;                 // 0x1404b7b70

private:
    int UpdateJump(float elapsed);    // 0x1404b7c70
    int UpdateArrive(float elapsed);  // 0x1404b7e10
    int UpdateLeave(float elapsed);   // 0x1404b7ec0
    int UpdateStand(float elapsed);   // 0x1404b8090

    int m_previousAction38;           // the action before this state
    int m_loopAction3c;               // the chosen waiting motion
    int m_endAction40;                // and the one that follows it
    float m_startY44;                 // height at the start
    std::function<int(float)> m_func;  // 0x48
};
static_assert(sizeof(CharaShareStateNone) == 0x88, "CharaShareStateNone size");

class CharaShareStateRideBoost : public CharaStateShareBase {
public:
    explicit CharaShareStateRideBoost(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_BOOST_DASH, -1) {
        memset(m_effects, 0, sizeof(m_effects));
        m_vec40 = Eva::EmMathConst::vW;
        m_unknown50 = 0;
        m_unknown54 = 0;
        m_unknown58 = 0;
        m_timer5c.m_value = 0;
        m_unknown60 = 0;
        m_unknown64 = -1;
        m_unknown68 = 0.0f;
        m_timer190.m_value = 0;
    }
    ~CharaShareStateRideBoost() override;  // 0x1404b8330
    void vf01() override;                  // 0x1404b8470
    void vf02() override;                  // 0x1404b83b0
    int vf03(float elapsed) override;      // 0x1404b8660
    void vf04(float elapsed) override;     // 0x1404b8650 (folded with RideFw and RideRun)
    float vf05() override;                 // 0x1404b8410
    float vf06() override;                 // 0x1404b8430

private:
    int GetStartAction();
    int GetLoopAction();
    int IsReadyToBoost();
    void StopEffects();
    void MarkBoosting();

    Eva::EmVector m_vec40;  // 0x40
    int m_unknown50;
    int m_unknown54;
    int m_unknown58;
    LobbyFrameTimer m_timer5c;
    int m_unknown60;
    int m_unknown64;
    float m_unknown68;
    int m_pad6c;
    Sound::Handle* m_effects[36];  // 0x70
    LobbyFrameTimer m_timer190;
};
static_assert(sizeof(CharaShareStateRideBoost) == 0x1a0, "CharaShareStateRideBoost size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
