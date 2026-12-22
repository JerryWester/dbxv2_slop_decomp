#pragma once
#include <string.h>
#include <functional>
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
    explicit CharaShareStateFw(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_FW, -1), m_unknown38(0), m_unknown3c(-1), m_unknown40(0), m_unknown44(-1), m_unknown48(-1), m_unknown50(0), m_unknown54(0), m_unknown58(0), m_unknown5c(0), m_unknown60(0), m_unknown64(0) {}
    void vf01() override;
    int vf03(float elapsed) override;

private:
    int m_unknown38;
    int m_unknown3c;
    int m_unknown40;
    int m_unknown44;
    int m_unknown48;
    int m_pad4c;
    int m_unknown50;
    int m_unknown54;
    int m_unknown58;
    int m_unknown5c;
    int m_unknown60;
    int m_unknown64;
    std::function<void(float)> m_func;  // 0x68
};
static_assert(sizeof(CharaShareStateFw) == 0xa8, "CharaShareStateFw size");

class CharaShareStateWalk : public CharaStateShareBase {
public:
    explicit CharaShareStateWalk(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_WALK, -1), m_unknown38(0), m_unknown3c(0), m_unknown40(0), m_unknown44(0), m_unknown48(0), m_unknown4c(0), m_unknown50(0), m_unknown54(0), m_unknown58(-1), m_unknown60(0), m_unknown64(0), m_unknown68(0) {}
    void vf01() override;
    void vf02() override;
    int vf03(float elapsed) override;
    float vf05() override;

private:
    int m_unknown38;
    int m_unknown3c;
    int m_unknown40;
    int m_unknown44;
    int m_unknown48;
    int m_unknown4c;
    int m_unknown50;
    int m_unknown54;
    int m_unknown58;
    int m_pad5c;
    int m_unknown60;
    int m_unknown64;
    int m_unknown68;
};
static_assert(sizeof(CharaShareStateWalk) == 0x70, "CharaShareStateWalk size");

class CharaShareStateRun : public CharaStateShareBase {
public:
    explicit CharaShareStateRun(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_RUN, -1), m_unknown38(0), m_unknown3c(0), m_unknown40(0), m_unknown44(0), m_unknown48(0), m_unknown4c(0), m_unknown50(0), m_unknown54(0), m_unknown58(-1), m_unknown60(0), m_unknown64(0), m_unknown68(0) {}
    void vf01() override;
    void vf02() override;
    int vf03(float elapsed) override;
    float vf05() override;
    float vf06() override;

private:
    int m_unknown38;
    int m_unknown3c;
    int m_unknown40;
    int m_unknown44;
    int m_unknown48;
    int m_unknown4c;
    int m_unknown50;
    int m_unknown54;
    int m_unknown58;
    int m_pad5c;
    int m_unknown60;
    int m_unknown64;
    int m_unknown68;
};
static_assert(sizeof(CharaShareStateRun) == 0x70, "CharaShareStateRun size");

class CharaShareStateJump : public CharaStateShareBase {
public:
    explicit CharaShareStateJump(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_JUMP, -1), m_unknown38(0), m_unknown3c(0), m_unknown40(0), m_unknown44(0), m_unknown48(0) {}
    void vf01() override;
    int vf03(float elapsed) override;
    void vf04(float elapsed) override;

private:
    int m_unknown38;
    int m_unknown3c;
    int m_unknown40;
    int m_unknown44;
    int m_unknown48;
};
static_assert(sizeof(CharaShareStateJump) == 0x50, "CharaShareStateJump size");

class CharaShareStateRise : public CharaStateShareBase {
public:
    explicit CharaShareStateRise(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_RISE, -1), m_unknown38(0) {}
    void vf01() override;
    void vf02() override;
    int vf03(float elapsed) override;
    float vf05() override;

private:
    int m_unknown38;
};
static_assert(sizeof(CharaShareStateRise) == 0x40, "CharaShareStateRise size");

class CharaShareStateFall : public CharaStateShareBase {
public:
    explicit CharaShareStateFall(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_FALL, -1) {}
    void vf01() override;
    void vf02() override;
    int vf03(float elapsed) override;
};
static_assert(sizeof(CharaShareStateFall) == 0x38, "CharaShareStateFall size");

class CharaShareStateFreeFall : public CharaStateShareBase {
public:
    explicit CharaShareStateFreeFall(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_FREE_FALL, -1), m_unknown38(0), m_unknown3c(0), m_unknown40(0), m_unknown44(0), m_unknown48(0) {}
    void vf01() override;
    int vf03(float elapsed) override;
    void vf04(float elapsed) override;

private:
    int m_unknown38;
    int m_unknown3c;
    int m_unknown40;
    int m_unknown44;
    int m_unknown48;
};
static_assert(sizeof(CharaShareStateFreeFall) == 0x50, "CharaShareStateFreeFall size");

class CharaShareStateSuiteHeight : public CharaStateShareBase {
public:
    explicit CharaShareStateSuiteHeight(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_SUITE_HEIGHT, -1) {}
    void vf01() override;
    void vf02() override;
    int vf03(float elapsed) override;
};
static_assert(sizeof(CharaShareStateSuiteHeight) == 0x38, "CharaShareStateSuiteHeight size");

class CharaShareStateRideStart : public CharaStateShareBase {
public:
    explicit CharaShareStateRideStart(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_FW, -1), m_unknown38(0) {}
    void vf01() override;
    int vf03(float elapsed) override;

private:
    int m_unknown38;
};
static_assert(sizeof(CharaShareStateRideStart) == 0x40, "CharaShareStateRideStart size");

class CharaShareStateRideFw : public CharaStateShareBase {
public:
    explicit CharaShareStateRideFw(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_FW, -1), m_unknown38(0), m_unknown3c(-1), m_unknown40(0), m_unknown44(-1), m_unknown48(-1), m_unknown50(0), m_unknown54(0), m_unknown58(0), m_unknown5c(0), m_unknown60(0), m_unknown64(0) {}
    void vf01() override;
    int vf03(float elapsed) override;
    void vf04(float elapsed) override;

private:
    int m_unknown38;
    int m_unknown3c;
    int m_unknown40;
    int m_unknown44;
    int m_unknown48;
    int m_pad4c;
    int m_unknown50;
    int m_unknown54;
    int m_unknown58;
    int m_unknown5c;
    int m_unknown60;
    int m_unknown64;
    std::function<void(float)> m_func;  // 0x68
};
static_assert(sizeof(CharaShareStateRideFw) == 0xa8, "CharaShareStateRideFw size");

class CharaShareStateRideRun : public CharaStateShareBase {
public:
    explicit CharaShareStateRideRun(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_RUN, -1), m_unknown38(0), m_unknown3c(0), m_unknown40(0), m_unknown44(0), m_unknown48(0), m_unknown4c(0), m_unknown50(0), m_unknown54(0), m_unknown58(-1), m_unknown60(0), m_unknown64(0) {}
    void vf01() override;
    void vf02() override;
    int vf03(float elapsed) override;
    void vf04(float elapsed) override;
    float vf05() override;
    float vf06() override;

private:
    int m_unknown38;
    int m_unknown3c;
    int m_unknown40;
    int m_unknown44;
    int m_unknown48;
    int m_unknown4c;
    int m_unknown50;
    int m_unknown54;
    int m_unknown58;
    int m_pad5c;
    int m_unknown60;
    int m_unknown64;
};
static_assert(sizeof(CharaShareStateRideRun) == 0x68, "CharaShareStateRideRun size");

class CharaShareStateRideReboost : public CharaStateShareBase {
public:
    explicit CharaShareStateRideReboost(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_FW, -1), m_unknown38(0), m_unknown3c(-1), m_unknown40(0), m_unknown48(0), m_unknown4c(0), m_unknown50(0), m_unknown54(0), m_unknown58(0), m_unknown5c(0) {}
    void vf01() override;
    int vf03(float elapsed) override;
    void vf04(float elapsed) override;

private:
    int m_unknown38;
    int m_unknown3c;
    int m_unknown40;
    int m_pad44;
    int m_unknown48;
    int m_unknown4c;
    int m_unknown50;
    int m_unknown54;
    int m_unknown58;
    int m_unknown5c;
    std::function<void(float)> m_func;  // 0x60
};
static_assert(sizeof(CharaShareStateRideReboost) == 0xa0, "CharaShareStateRideReboost size");

class CharaShareStateRideBrake : public CharaStateShareBase {
public:
    explicit CharaShareStateRideBrake(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_FW, -1), m_unknown38(0), m_unknown3c(-1), m_unknown40(0), m_unknown48(0), m_unknown4c(0), m_unknown50(0), m_unknown54(0), m_unknown58(0), m_unknown5c(0) {}
    void vf01() override;
    int vf03(float elapsed) override;
    void vf04(float elapsed) override;

private:
    int m_unknown38;
    int m_unknown3c;
    int m_unknown40;
    int m_pad44;
    int m_unknown48;
    int m_unknown4c;
    int m_unknown50;
    int m_unknown54;
    int m_unknown58;
    int m_unknown5c;
    std::function<void(float)> m_func;  // 0x60
};
static_assert(sizeof(CharaShareStateRideBrake) == 0xa0, "CharaShareStateRideBrake size");

class CharaShareStateRideCrash : public CharaStateShareBase {
public:
    explicit CharaShareStateRideCrash(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_FW, -1), m_unknown38(0), m_unknown40(0), m_unknown44(0), m_unknown48(0), m_unknown4c(0), m_unknown50(0), m_unknown54(0) {}
    void vf01() override;
    int vf03(float elapsed) override;

private:
    int m_unknown38;
    int m_pad3c;
    int m_unknown40;
    int m_unknown44;
    int m_unknown48;
    int m_unknown4c;
    int m_unknown50;
    int m_unknown54;
    std::function<void(float)> m_func;  // 0x58
};
static_assert(sizeof(CharaShareStateRideCrash) == 0x98, "CharaShareStateRideCrash size");

class CharaShareStateRideEnd : public CharaStateShareBase {
public:
    explicit CharaShareStateRideEnd(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_FW, -1) {}
    void vf01() override;
    int vf03(float elapsed) override;
};
static_assert(sizeof(CharaShareStateRideEnd) == 0x38, "CharaShareStateRideEnd size");

class CharaShareStateTeleport : public CharaStateShareBase {
public:
    explicit CharaShareStateTeleport(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_TELEPORT, -1) {
        m_func = nullptr;
        m_unknown78 = 0;
    }
    void vf01() override;
    void vf02() override;
    int vf03(float elapsed) override;

private:
    std::function<int(float)> m_func;  // 0x38
    int m_unknown78;
};
static_assert(sizeof(CharaShareStateTeleport) == 0x80, "CharaShareStateTeleport size");

class CharaShareStateTalk : public CharaStateShareBase {
public:
    explicit CharaShareStateTalk(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_TALK, -1), m_unknown38(0), m_unknown3c(-1) {}
    void vf01() override;
    int vf03(float elapsed) override;

private:
    int m_unknown38;
    int m_unknown3c;
};
static_assert(sizeof(CharaShareStateTalk) == 0x40, "CharaShareStateTalk size");

class CharaShareStateEmotion : public CharaStateShareBase {
public:
    explicit CharaShareStateEmotion(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_EMOTION, -1), m_unknown38(0), m_unknown3c(-1), m_unknown40(-1), m_unknown44(-1) {}
    void vf01() override;
    int vf03(float elapsed) override;

private:
    int m_unknown38;
    int m_unknown3c;
    int m_unknown40;
    int m_unknown44;
};
static_assert(sizeof(CharaShareStateEmotion) == 0x48, "CharaShareStateEmotion size");

class CharaShareStateScript : public CharaStateShareBase {
public:
    explicit CharaShareStateScript(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_SCRIPT, -1), m_unknown38(0), m_unknown3c(-1) {}
    void vf01() override;
    void vf02() override;
    int vf03(float elapsed) override;
    float vf05() override;

private:
    int m_unknown38;
    int m_unknown3c;
};
static_assert(sizeof(CharaShareStateScript) == 0x40, "CharaShareStateScript size");

// Its constructor and destructor are in the unit of the state (0x1404b7840).
class CharaShareStateNone : public CharaStateShareBase {
public:
    explicit CharaShareStateNone(ILobbyChara* chara);
    ~CharaShareStateNone() override;
    void vf01() override;
    int vf03(float elapsed) override;
    void vf04(float elapsed) override;

private:
    unsigned char m_unknown38[0x50];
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
        m_unknown68 = 0;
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
    int m_unknown68;
    int m_pad6c;
    Sound::Handle* m_effects[36];  // 0x70
    LobbyFrameTimer m_timer190;
};
static_assert(sizeof(CharaShareStateRideBoost) == 0x1a0, "CharaShareStateRideBoost size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
