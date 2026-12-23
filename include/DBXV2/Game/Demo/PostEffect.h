#pragma once
#include "Eva/EmMath.h"
#include "PostFx/PostFxState.h"

namespace XG {
class SingletonObjList;
namespace Game {
namespace Vfx { class IVfxOwner; }
namespace Demo {
struct FileHeader;

// GUESS: all names of this header; there is no RTTI. The parameters are parts
// of PostFxState_Yebis, see the offsets there.

// Depth of field.
struct DofParam {
    DofParam() { Reset(); }
    void Reset();  // 0x14037b250

    int m_enable;      // +0x00 state 0x02
    float m_rangeNear; // +0x04 state 0x28
    float m_value2c;   // +0x08
    int m_mode;        // +0x0c state 0x30
    int m_value34;     // +0x10
};
static_assert(sizeof(DofParam) == 0x14, "DofParam size");

// Color correction.
struct ColorParam {
    ColorParam() { Reset(); }
    void Reset();  // 0x14037b220

    int m_enable;     // +0x00 state 0x07
    float m_value70;  // +0x04
    float m_value74, m_value78, m_value7c;
    float m_value80, m_value84, m_value88, m_value8c;
    float m_value90, m_value94, m_value98, m_value9c;
    float m_valuea0;  // +0x34
    float m_red;      // +0x38 state 0xb0
    float m_green, m_blue, m_alpha;
};
static_assert(sizeof(ColorParam) == 0x48, "ColorParam size");

// Shafts of light from one point.
struct LightShaftParam {
    LightShaftParam() { Reset(); }
    void Reset();  // 0x14037b260

    int m_enable;             // +0x00 state 0x0e
    Eva::EmVector m_position; // +0x10 state 0xe0
    int m_valuef0;            // +0x20
    Eva::EmColor m_color;     // +0x30 state 0x100
    float m_value110, m_value114, m_value118, m_value11c;  // +0x40
    float m_value120, m_value124;                          // +0x50
};
static_assert(sizeof(LightShaftParam) == 0x60, "LightShaftParam size");

// Each effect keeps the values from before the scene and moves the state of the
// screen from one set of values to another within a number of frames.
class Dof {
public:
    Dof();

    void SetEnable(int enable);                       // 0x14037aea0
    void Restore();                                   // 0x14037b0b0
    void Save();                                      // 0x14037b360
    void Start(const DofParam& param, int frames);    // 0x14037b640
    void Update(float seconds);

private:
    DofParam m_saved;    // +0x00
    DofParam m_from;     // +0x14
    DofParam m_to;       // +0x28
    float m_restFrames;  // +0x3c
    float m_frames;      // +0x40
    int m_isActive;      // +0x44
};
static_assert(sizeof(Dof) == 0x48, "Dof size");

class ColorCorrection {
public:
    ColorCorrection();

    void SetEnable(int enable);                       // 0x14037ae30
    void Restore();                                   // 0x14037aff0
    void Save();                                      // 0x14037b2c0
    void Start(const ColorParam& param, int frames);  // 0x14037b490
    void Update(float seconds);                       // 0x14037bc80

private:
    ColorParam m_saved;  // +0x00
    ColorParam m_from;   // +0x48
    ColorParam m_to;     // +0x90
    float m_restFrames;  // +0xd8
    float m_frames;      // +0xdc
    int m_isActive;      // +0xe0
};
static_assert(sizeof(ColorCorrection) == 0xe4, "ColorCorrection size");

class LightShaft {
public:
    LightShaft();

    void SetEnable(int enable);                            // 0x14037af10
    void SetValuef0(int enable);                           // 0x14037b8d0
    void Restore();                                        // 0x14037b150
    void Save();                                           // 0x14037b3e0
    void Start(const LightShaftParam& param, int frames);  // 0x14037b740
    void Update(float seconds);                            // 0x14037c150

private:
    LightShaftParam m_saved;  // +0x00
    LightShaftParam m_from;   // +0x60
    LightShaftParam m_to;     // +0xc0
    float m_restFrames;       // +0x120
    float m_frames;           // +0x124
    int m_isActive;           // +0x128
};
static_assert(sizeof(LightShaft) == 0x130, "LightShaft size");

// The post effects of a cutscene, a member of its player. It creates the
// manager of the screen effects if there is none.
class PostEffect {
public:
    PostEffect();   // 0x14037a500
    ~PostEffect();  // 0x14037aad0

    void StopOwner(Vfx::IVfxOwner* owner);  // 0x14037adf0
    void Reset();                           // 0x14037ae10
    int IsLoaded() const;                   // 0x14037af80
    void Load(const FileHeader* file);      // 0x14037afb0
    void Release();                         // 0x14037afd0
    void Start();                           // 0x14037b940 keeps the state of the screen
    void Update(float seconds);             // 0x14037ba80

private:
    void CreateManager();

public:  // the commands use the three effects
    SingletonObjList* m_singletons;                // +0x00 the manager if it was created here
    PostFx::PostFxState_Yebis m_state;             // +0x10 from before the scene
    PostFx::PostFxColorFilterState_Yebis m_filter; // +0x180
    Dof m_dof;                                     // +0x1d0
    ColorCorrection m_color;                       // +0x218
    LightShaft m_lightShaft;                       // +0x300
    int m_velocityEnable;                          // +0x430 state 0x03
};
static_assert(sizeof(PostEffect) == 0x440, "PostEffect size");

}  // namespace Demo
}  // namespace Game
}  // namespace XG
