#pragma once
#include "Eva/EmCamera.h"
#include "Eva/EmRandom.h"
#include "XG/Heap.h"
#include <stddef.h>

namespace XG { namespace Game { namespace Battle {
class Mob;

// RTTI base. Its constructor and destructor are inlined everywhere.
class CameraBaseLayoutFixer {
public:
    virtual ~CameraBaseLayoutFixer() {}
};

// One value moving over time. Times are in seconds, angles in radians.
struct CameraTrack {
    CameraTrack() : value(0.0f), elapsed(0.0f), duration(0.0f) {}
    void Start(float v, int frames) {
        value = v;
        elapsed = 0.0f;
        duration = frames ? frames * (1.0f / 60.0f) : 0.0f;
    }
    float GetValue() const {
        float length = duration;
        *reinterpret_cast<int*>(&length) &= 0x7fffffff;
        if (length > 1.1920929e-07f) return elapsed / duration * value;
        return value;
    }
    float value;
    float elapsed;
    float duration;
};

// Camera entry of a move (GUESS: BAC type 10), names included. The track order is
// taken from CameraBase::vf18, which passes entry i to track i.
struct CameraActionEntry {
    unsigned short startFrame00;
    unsigned short frames02;
    int unk04;
    unsigned short kind08;       // 0 to 26
    unsigned short bone0a;       // these for a camera animation
    unsigned short animation0c;
    unsigned short frame0e;
    unsigned short unk10;
    unsigned short blendFrames12;
    float values14[9];
    unsigned short frames38[9];
    unsigned short flags4a;  // 0x80: the tracks are used
};

// Smoothed camera for vf55.
struct CameraFollow {
    void Reset() {
        m_started00 = 0;
        m_position10 = Eva::EmMathConst::vZero;
        m_interest20 = Eva::EmMathConst::vZero;
    }
    int m_started00;
    Eva::EmVector m_position10;
    Eva::EmVector m_interest20;
};

// Slow shake (vf43): moves from one random offset to the next.
struct CameraSway {
    void Reset() {
        m_time00 = 0.0f;
        m_next10 = Eva::EmMathConst::vZero;
        m_previous20 = Eva::EmMathConst::vZero;
        m_current30 = Eva::EmMathConst::vZero;
    }
    float m_time00;
    Eva::EmVector m_next10;
    Eva::EmVector m_previous20;
    Eva::EmVector m_current30;
};

// Base of the battle cameras. vfNN names give the vtable slot. The fields
// from 0xe0 on without a described use keep neutral names. The size is a lower
// bound: the derived classes start their own fields at 0x3a0.
class CameraBase : public CameraBaseLayoutFixer {
public:
    CameraBase();
    virtual ~CameraBase();
    virtual void vf01();
    virtual void vf02(float arg1, unsigned __int64 arg2, void* arg3);
    virtual void vf03(unsigned __int64 arg1);
    // Starts one of the effects vf38 to vf59 for a time; not above 0 ends it.
    virtual void vf04(int effect, float time, int flags, const struct CameraActionParam* action,
                      const struct CameraFixedView* view);
    virtual void vf05(int resetTracks);
    virtual void vf06(unsigned int frames);
    virtual void vf07(unsigned int frames);
    virtual void vf08(float value, int frames);
    virtual void vf09(float value, int frames);
    virtual void vf10(float value, int frames);
    virtual void vf11(float value, int frames);
    virtual void vf12(float value, int frames);
    virtual void vf13(float value, int frames);
    virtual void vf14(float value, int frames);
    virtual void vf15(float value, int frames);
    virtual void vf16(float value, int frames);
    virtual void vf17(int enable);
    virtual void vf18(const CameraActionEntry* entry, unsigned int frames);
    virtual void vf19();
    virtual void vf20(int value);
    virtual void vf21();
    virtual void vf22(const Eva::EmVector* arg1, const Eva::EmVector* arg2);
    virtual void vf23(const Eva::EmVector* arg);
    virtual Eva::EmCamera* vf24();
    virtual int vf25();
    virtual void vf26(int value);
    virtual int vf27();
    virtual int vf28();
    virtual void vf29(CameraBase* other);
    virtual void vf30();
    virtual void vf31();
    virtual void vf32();
    virtual void vf33();
    virtual void vf34();
    virtual Mob* vf35();
    virtual void vf36(float dt);
    virtual void vf37(float dt);
    virtual void vf38(float dt);
    virtual void vf39(float dt);
    virtual void vf40(float dt);
    virtual void vf41(float dt);
    virtual void vf42(float dt);
    virtual int vf43(float dt, float strength, float period);
    virtual void vf44(float dt);
    virtual void vf45(float dt);
    virtual void vf46(float dt);
    virtual void vf47(float dt);
    virtual void vf48(float dt);
    virtual void vf49(float dt);
    virtual void vf50(float dt);
    virtual void vf51(float dt);
    virtual void vf52(float dt);
    virtual void vf53(float dt);
    virtual void vf54(float dt);
    virtual void vf55(float dt, float rate);
    virtual void vf56(float dt);
    virtual void vf57(float dt);
    virtual void vf58(float dt);
    virtual void vf59(float dt);
    virtual void vf60(float dt);
    virtual void vf61(float dt);
    virtual void vf62(void* out, Mob* subject);
    virtual void vf63(Eva::EmVector* out, Mob* mob);
    virtual void vf64();
    virtual void vf65();

    // Copies position, interest, roll, FOV, aspect and clip planes.
    void CopyCamera(Eva::EmCamera* dst, const Eva::EmCamera* src);  // 0x14009c740
    // Take the target view at once instead of a share of the way.
    void SnapRates(int arg);         // 0x140098560 (GUESS: name)
    float GetWallDistance(int arg);  // 0x140098e10 (GUESS: name)
    Mob* GetLinkedMob();             // 0x140098f20 (GUESS: name); the one of m_mobIndex2f4
    int IsEffectRunning(int effect) const;  // 0x140098f60 (GUESS: name)
    void GetVector030(Eva::EmVector* out) const;  // 0x1400a2210 (GUESS: name)
    int UpdateTracks(float dt);      // 0x14009b350 (GUESS: name)
    void HideNearMobs();             // 0x1400a1390 (GUESS: name)
    void ShowMob(Mob* mob);          // 0x14009cbd0 (GUESS: name)

    Eva::EmCamera* m_camera008;
    Eva::EmCamera* m_prevCamera010;  // last frame's result; the blends start from it
    Eva::EmRandom m_random018;
    union {
        Eva::EmVector m_vector030;     // z is the roll
        unsigned __int64 m_word030;    // view used by CameraLocal
    };
    float m_positionRate040;           // share of the way to the target per update
    float m_interestRate044;
    float m_fovY048;
    int m_word04c;
    float m_blendInElapsed050;         // vf06
    float m_blendInDuration054;
    float m_blendOutElapsed058;        // vf07
    float m_blendOutDuration05c;
    CameraTrack m_tracks060[9];        // vf08-vf16
    int m_tracksEnabled0cc;            // vf17
    float m_positionBoost0d0;          // extra rate, fades out as the timer goes to 1
    float m_positionBoostTime0d4;
    float m_interestBoost0d8;
    float m_interestBoostTime0dc;
    unsigned int m_flags0e0;           // 0x20: effects wait for camera input
    unsigned int m_effectFlags0e4;     // running shakes and other effects
    float m_shakeTime0e8;
    float m_hitViewTime0ec;            // vf48
    int m_word0f0;
    float m_hitValue0f4;
    Eva::EmVector m_hitOffset100;
    Eva::EmVector m_hitVelocity110;
    float m_fixedTime120;              // vf49: camera set from outside until this runs out
    int m_fixedAll124;                 // 1: also up vector, roll, FOV, aspect and clip planes
    Eva::EmVector m_fixedPosition130;
    Eva::EmVector m_fixedInterest140;
    Eva::EmVector m_fixedUp150;
    float m_fixedRoll160;
    float m_fixedFovY164;
    float m_fixedAspect168;
    float m_fixedNearClip16c;
    float m_fixedFarClip170;
    float m_throwTime174;              // UpdateThrowView
    Eva::EmVector m_throwPosition180;
    float m_backViewTime190;           // vf52
    int m_backViewTurn194;             // in steps of -45 degrees
    float m_backViewBlend198;
    Eva::EmVector m_backViewOffset1a0;
    Eva::EmVector m_backViewVelocity1b0;
    float m_warpTime1c0;               // vf53
    float m_frontTime1c4;              // vf54
    float m_behindTime1c8;             // vf55
    int m_pad1cc;
    CameraFollow m_follow1d0;
    float m_behindTargetTime200;       // vf56
    float m_sideTime204;               // vf57, vf58
    Eva::EmVector m_sideTo210;
    Eva::EmVector m_sideFrom220;
    Eva::EmVector m_sideInterest230;
    CameraSway m_sway240;
    // Camera of the running skill (vf44-vf46), relative to a bone of the mob.
    Eva::EmVector m_skillPositionOffset280;
    Eva::EmVector m_skillInterestOffset290;
    Eva::EmVector m_skillCenter2a0;
    Eva::EmVector m_skillPosition2b0;
    Eva::EmVector m_skillInterest2c0;
    Mob* m_skillMob2d0;
    int m_skillBone2d8;                // 0x18: the mob's position
    int m_skillStep2dc;
    const struct CameraSkillData* m_skillData2e0;
    int m_skillType2e8;
    int m_pad2ec;
    float m_inputTime2f0;              // seconds left since the last camera input
    int m_mobIndex2f4;                 // vf60, vf61; -1 for none
    int m_word2f8;
    int m_word2fc;
    Eva::EmVector m_targetOffset300;   // vf20
    unsigned int m_word310;
    int m_followManagerMob314;         // vf35: take the camera manager's mob
    int m_actionStarted318;            // vf59
    int m_actionEndless31c;
    float m_actionTime320;
    int m_actionFlags324;              // CameraActionFlag
    unsigned short m_actionBone328;
    Eva::EmVector m_actionOffset330;
    Eva::EmVector m_actionPosition340;
    Eva::EmVector m_actionInterest350;
    int m_word360;
    int m_word364;
    Eva::EmVector m_vector370;
    Eva::EmVector m_vector380;
    Eva::EmVector m_vector390;

private:
    void ResetTracks();
    int UpdateThrowView(float dt);  // 0x14009ab50 (GUESS: name); 0 when done
    void LoadSkillCamera();         // 0x140098fe0 (GUESS: name)
    void Approach(Eva::EmVector* value, const Eva::EmVector* previous, float limit);  // 0x14009cbe0 (GUESS: name)
    void Shake(float dt, float scale, unsigned int flag);
};
static_assert(offsetof(CameraBase, m_word030) == 0x30, "observed raw caller word");
static_assert(offsetof(CameraBase, m_tracksEnabled0cc) == 0xcc, "tracks");
static_assert(offsetof(CameraBase, m_word310) == 0x310, "observed raw caller word");
static_assert(sizeof(CameraBase) == 0x3a0, "derived fields start here");
}}}
