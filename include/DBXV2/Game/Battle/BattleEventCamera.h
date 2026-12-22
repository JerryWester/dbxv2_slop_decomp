#pragma once
#include "Game/Battle/CameraBase.h"

namespace XG { namespace Game { namespace Battle {
struct CameraMobView;

// One camera move of a battle event. Names are GUESSES.
struct BattleEventCameraData {
    unsigned short startFrame00;
    unsigned short endFrame02;
    short frames04;           // how long the camera moves; not above 0: up to the end frame
    short unk06;
    int target08;             // Gate: the stage, FixedLook: the view
    int part0c;               // part of the mob, see GetMobPosition; Gate: the area
    float interest10[3];
    float interestEnd1c[3];
    float position28[3];
    float positionEnd34[3];   // Rotate: turn per frame and the lean of the up vector
    float params40[3];        // angles, or what the kind of camera needs
    float fovY4c;             // degrees
    float extra50[4];
};

// RTTI base; the misspelling is the game's own.
class BattleEventCamera_baseLaoyoutFixer {
public:
    virtual ~BattleEventCamera_baseLaoyoutFixer() {}  // 0x1400a7af0
};

// Moves camera 4 of the camera manager for a while. Method names are GUESSES.
class BattleEventCamera_base : public BattleEventCamera_baseLaoyoutFixer {
public:
    explicit BattleEventCamera_base(const BattleEventCameraData* data);  // 0x1400a7670
    virtual ~BattleEventCamera_base();                                   // 0x1400a7810
    virtual void Start() = 0;
    virtual void Update() = 0;
    virtual void End() {}

protected:
    // The way for one frame.
    Eva::EmVector GetStep(const Eva::EmVector& from, const Eva::EmVector& to) const;  // 0x1400a7b80
    // One of four parts of a mob; without the mob the origin.
    Eva::EmVector GetMobPosition(int mobIndex, int part) const;  // 0x1400a82e0
    int LoadPoints();   // 0x1400a8400; 0 when neither the position nor the interest moves
    void StartTimer();  // 0x1400a8520

    void Stop() {
        m_time10 = 0.0f;
        m_duration14 = 0.0f;
    }
    void Tick();
    void TurnPoints(const Eva::EmMatrix& world, const Eva::EmMatrix& turn);

    const BattleEventCameraData* m_data08;
    float m_time10;           // frames left
    float m_duration14;
    Eva::EmVector m_step20;
    Eva::EmVector m_interestStep30;
    float m_oldFovY40;        // -1 when it was not changed
    Eva::EmVector m_interest50;
    Eva::EmVector m_interestEnd60;
    Eva::EmVector m_position70;
    Eva::EmVector m_positionEnd80;
    Eva::EmCamera* m_camera90;
    int m_startFrame98;
    int m_endFrame9c;
    int m_mobIndexa0;
    unsigned int m_mobFlagsa4;  // 0x800: Rotate keeps the center
};

// Moves in a straight line or, with kinds 1 to 3, along a curve.
class BattleEventCamera_Original : public BattleEventCamera_base {
public:
    explicit BattleEventCamera_Original(const BattleEventCameraData* data);  // 0x1400a7380
    void Start() override;   // 0x1400aa1c0
    void Update() override;  // 0x1400abac0
    float m_kindb0;
};

// Looks at the mob and moves in a straight line.
class BattleEventCamera_TargetFix : public BattleEventCamera_base {
public:
    explicit BattleEventCamera_TargetFix(const BattleEventCameraData* data);  // 0x1400a7590
    void Start() override;   // 0x1400aaee0
    void Update() override;  // 0x1400ac480
};

// Position and interest move in parallel.
class BattleEventCamera_Linear : public BattleEventCamera_base {
public:
    explicit BattleEventCamera_Linear(const BattleEventCameraData* data);  // 0x1400a7260
    void Start() override;   // 0x1400a9490
    void Update() override;  // 0x1400ab790
};

// Looks at the mob from an offset that moves.
class BattleEventCamera_MobOffset : public BattleEventCamera_base {
public:
    explicit BattleEventCamera_MobOffset(const BattleEventCameraData* data);  // 0x1400a7330
    void Start() override;   // 0x1400aa100
    void Update() override;  // 0x1400aba10
    Eva::EmVector m_offsetb0;
    Eva::EmVector m_movedc0;
};

// As Linear, relative to the mob and turned with it.
class BattleEventCamera_MobLinear : public BattleEventCamera_base {
public:
    explicit BattleEventCamera_MobLinear(const BattleEventCameraData* data);  // 0x1400a72e0
    void Start() override;   // 0x1400a9bb0
    void Update() override;  // 0x1400ab950
    Eva::EmVector m_movedb0;
    Eva::EmVector m_unkc0;
};

// Position and interest have their own ways.
class BattleEventCamera_MobLinear2 : public BattleEventCamera_base {
public:
    explicit BattleEventCamera_MobLinear2(const BattleEventCameraData* data);  // 0x1400a7290
    void Start() override;   // 0x1400a9520
    void Update() override;  // 0x1400ab880
    Eva::EmVector m_movedb0;
    Eva::EmVector m_interestMovedc0;
};

// Turns around the mob.
class BattleEventCamera_Rotate : public BattleEventCamera_base {
public:
    explicit BattleEventCamera_Rotate(const BattleEventCameraData* data);  // 0x1400a74d0
    void Start() override;   // 0x1400aa7a0
    void Update() override;  // 0x1400ac1c0
    Eva::EmVector m_unkb0;
    float m_anglec0;
    Eva::EmVector m_centerd0;
};

// As MobLinear2 for a gate of the stage.
class BattleEventCamera_Gate : public BattleEventCamera_base {
public:
    BattleEventCamera_Gate(const BattleEventCameraData* data, int stage, int area);  // 0x1400a71f0
    void Start() override;   // 0x1400a8ef0
    void Update() override;  // 0x1400ab670
private:
    Eva::EmVector GetGatePosition();  // 0x1400a81f0
    Eva::EmVector m_movedb0;
    Eva::EmVector m_interestMovedc0;
    int m_staged0;
    int m_aread4;
    Eva::EmMatrix m_worlde0;
};

// Looks at a place where a mob enters.
class BattleEventCamera_Point : public BattleEventCamera_base {
public:
    BattleEventCamera_Point(const BattleEventCameraData* data, int point);  // 0x1400a73b0
    void Start() override;   // 0x1400aa300
    void Update() override;  // 0x1400abf70
    int m_pointb0;           // from 1000 on the places of the masters (GUESS)
    Eva::EmVector m_frontc0;
    Eva::EmVector m_centerd0;
    Eva::EmVector m_dire0;
    Eva::EmVector m_movedf0;
    Eva::EmVector m_interestMoved100;
    Eva::EmMatrix m_world110;
};

// Random offsets around a fixed view.
class BattleEventCamera_Vibrate : public BattleEventCamera_base {
public:
    explicit BattleEventCamera_Vibrate(const BattleEventCameraData* data);  // 0x1400a75c0
    ~BattleEventCamera_Vibrate() override {}
    void Start() override;   // 0x1400aafb0
    void Update() override;  // 0x1400ac540
    void End() override {    // 0x1400a81b0
        m_camera90->SetInterest(m_interest50);
        m_camera90->SetPosition(m_position70);
    }
    float m_strengthb0;
    float m_strengthStepb4;
    int m_intervalb8;
    Eva::EmRandom m_randomc0;
};

// Swings out in one direction and back.
class BattleEventCamera_Shake : public BattleEventCamera_base {
public:
    explicit BattleEventCamera_Shake(const BattleEventCameraData* data);  // 0x1400a7530
    void Start() override;   // 0x1400aacf0
    void Update() override;  // 0x1400ac3a0
    void End() override {    // 0x1400a81b0
        m_camera90->SetInterest(m_interest50);
        m_camera90->SetPosition(m_position70);
    }
    struct Spring {
        Spring() : offset00(Eva::EmMathConst::vW), velocity10(Eva::EmMathConst::vW), pull20(0.0f), keep24(0.0f) {}
        Eva::EmVector offset00;
        Eva::EmVector velocity10;
        float pull20;
        float keep24;
    } m_springb0;
};

class BattleEventCamera_Roll : public BattleEventCamera_base {
public:
    explicit BattleEventCamera_Roll(const BattleEventCameraData* data);  // 0x1400a7480
    ~BattleEventCamera_Roll() override;
    void Start() override;   // 0x1400aa780
    void Update() override;  // 0x1400aa780
    void End() override;     // 0x1400a8190
    float m_oldRollb0;
};

// As MobLinear2 or along a curve, and shaking.
class BattleEventCameraEx_MobLinear2Interp : public BattleEventCamera_base {
public:
    explicit BattleEventCameraEx_MobLinear2Interp(const BattleEventCameraData* data);  // 0x1400a70c0
    ~BattleEventCameraEx_MobLinear2Interp() override {}
    void Start() override;   // 0x1400a8720
    void Update() override;  // 0x1400ab070
    int m_kindb0;            // 1 to 3: a curve
    Eva::EmVector m_movedc0;
    Eva::EmVector m_interestMovedd0;
    float m_strengthe0;
    float m_strengthStepe4;
    int m_intervale8;
    Eva::EmRandom m_randomf0;
};

// Takes one of the views stored with the stage.
class BattleEventCameraPreset_FixedLook : public BattleEventCamera_base {
public:
    explicit BattleEventCameraPreset_FixedLook(const BattleEventCameraData* data);  // 0x1400a71c0
    void Start() override;   // 0x1400a8db0
    void Update() override {}
};
}}}
