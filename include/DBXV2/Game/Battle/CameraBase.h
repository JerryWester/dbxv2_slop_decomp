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
    float value;
    float elapsed;
    float duration;
};

// Camera entry of a move (GUESS: BAC type 10), names included. The track order is
// taken from CameraBase::vf18, which passes entry i to track i.
struct CameraActionEntry {
    unsigned char unk00[0x12];
    unsigned short blendFrames12;
    float values14[9];
    unsigned short frames38[9];
    unsigned short flags4a;  // 0x80: the tracks are used
};

// Three fields that vf01 clears together. GUESS: their use is not known yet.
struct CameraGroup1d0 {
    void Reset() {
        m_word00 = 0;
        m_vector10 = Eva::EmMathConst::vZero;
        m_vector20 = Eva::EmMathConst::vZero;
    }
    int m_word00;
    Eva::EmVector m_vector10;
    Eva::EmVector m_vector20;
};

// Base of the battle cameras. vfNN names give the vtable slot. The fields
// from 0xe0 on without a described use keep neutral names. The size is a lower
// bound: the derived classes start their own fields at 0x3a0.
class CameraBase : public CameraBaseLayoutFixer {
public:
    CameraBase();
    virtual ~CameraBase();
    virtual void vf01();
    virtual void vf02(float arg1, unsigned __int64 arg2, unsigned int arg3);
    virtual void vf03(unsigned __int64 arg1);
    virtual void vf04();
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
    virtual void vf20();
    virtual void vf21();
    virtual void vf22(const Eva::EmVector* arg1, const Eva::EmVector* arg2);
    virtual void vf23(const Eva::EmVector* arg);
    virtual Eva::EmCamera* vf24();
    virtual void vf25();
    virtual void vf26(int value);
    virtual int vf27();
    virtual int vf28();
    virtual void vf29();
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
    virtual void vf43();
    virtual void vf44();
    virtual void vf45();
    virtual void vf46();
    virtual void vf47();
    virtual void vf48();
    virtual void vf49();
    virtual void vf50();
    virtual void vf51();
    virtual void vf52();
    virtual void vf53();
    virtual void vf54();
    virtual void vf55();
    virtual void vf56();
    virtual void vf57();
    virtual void vf58();
    virtual void vf59();
    virtual void vf60();
    virtual void vf61();
    virtual void vf62(void* out, Mob* subject);
    virtual void vf63();
    virtual void vf64();
    virtual void vf65();

    // Copies position, interest, roll, FOV, aspect and clip planes.
    void CopyCamera(Eva::EmCamera* dst, const Eva::EmCamera* src);  // 0x14009c740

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
    int m_word0e0;
    unsigned int m_effectFlags0e4;     // running shakes and other effects
    float m_shakeTime0e8;
    int m_word0ec;
    unsigned __int64 m_word0f0;
    Eva::EmVector m_vector100;
    Eva::EmVector m_vector110;
    unsigned __int64 m_word120;
    Eva::EmVector m_vector130;
    Eva::EmVector m_vector140;
    Eva::EmVector m_vector150;
    unsigned __int64 m_word160;
    unsigned __int64 m_word168;
    unsigned __int64 m_word170;
    Eva::EmVector m_vector180;
    unsigned __int64 m_word190;
    int m_word198;
    Eva::EmVector m_vector1a0;
    Eva::EmVector m_vector1b0;
    unsigned __int64 m_word1c0;
    int m_word1c8;
    int m_pad1cc;
    CameraGroup1d0 m_group1d0;
    unsigned __int64 m_word200;
    Eva::EmVector m_vector210;
    Eva::EmVector m_vector220;
    Eva::EmVector m_vector230;
    int m_word240;
    Eva::EmVector m_vector250;
    Eva::EmVector m_vector260;
    Eva::EmVector m_vector270;
    Eva::EmVector m_vector280;
    Eva::EmVector m_vector290;
    Eva::EmVector m_vector2a0;
    unsigned char m_opaque2b0[0x20];
    unsigned __int64 m_word2d0;
    __int64 m_word2d8;
    unsigned __int64 m_word2e0;
    int m_word2e8;
    int m_pad2ec;
    int m_word2f0;
    int m_word2f4;
    int m_word2f8;
    int m_word2fc;
    Eva::EmVector m_vector300;
    unsigned int m_word310;
    int m_followManagerMob314;         // vf35: take the camera manager's mob
    unsigned __int64 m_word318;
    unsigned __int64 m_word320;
    unsigned short m_word328;
    Eva::EmVector m_vector330;
    Eva::EmVector m_vector340;
    Eva::EmVector m_vector350;
    int m_word360;
    int m_word364;
    Eva::EmVector m_vector370;
    Eva::EmVector m_vector380;
    Eva::EmVector m_vector390;

private:
    void ResetTracks();
    void Shake(float dt, float scale, unsigned int flag);
};
static_assert(offsetof(CameraBase, m_word030) == 0x30, "observed raw caller word");
static_assert(offsetof(CameraBase, m_tracksEnabled0cc) == 0xcc, "tracks");
static_assert(offsetof(CameraBase, m_word310) == 0x310, "observed raw caller word");
static_assert(sizeof(CameraBase) == 0x3a0, "derived fields start here");
}}}
