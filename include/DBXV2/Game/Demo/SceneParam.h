#pragma once

namespace XG {
namespace Game {
namespace Demo {

// The settings of the scene that a cutscene changes.
//
// GUESS: all names; there is no RTTI.

// Common::ShimmerDOFParam.
struct ShimmerDofSetting {
    void Reset();  // 0x1403800f0
    void Apply();  // 0x140380050

    int enable;
    float unknown04;
};

// Five numbers of Common::ShadowParam.
struct ShadowSetting {
    ShadowSetting() {}  // GUESS: with it cl leaves out the stack cookie of CommandShadow, as the game does
    void Reset();  // 0x1403800c0

    int enable;  // GUESS: only written here
    float shadow_far;
    float unknown08;  // ShadowParam +0x40
    float unknown0c;  // ShadowParam +0x44
    float unknown10;  // ShadowParam +0x48
    float ortho_proj_scale;
};

// Fades the shadow of the scene from one setting to another.
class ShadowFade {
public:
    void SetPerspective(int perspective);                 // 0x140380340
    // Takes the setting at once if `frames` is not above 0.
    void Start(const ShadowSetting& setting, int frames);  // 0x140380160
    void Update(float delta);                             // 0x1403804b0, seconds
    void sub_14037ff40();  // not read; GUESS: puts m_unknown00 back

    ShadowSetting m_unknown00;
    ShadowSetting m_from;  // +0x18
    ShadowSetting m_to;    // +0x30
    float m_rest;          // +0x48, frames of 1/60 second
    float m_frames;        // +0x4c
    int m_active;          // +0x50
};

// Changes the setting of the scene.
class ShimmerDof {
public:
    void SetEnable(int enable);                  // 0x140380100
    void Set(const ShimmerDofSetting& setting);  // 0x1403802d0

    ShimmerDofSetting m_saved;  // GUESS: from before the cutscene, a command applies it
};

class SceneParam {
public:
    void RestoreStage();                                  // 0x140380440, the settings of the stage
    void Update(float delta);                             // 0x140380460, seconds

    int m_changed;  // GUESS: RestoreStage does something only if it is set
    unsigned char m_unknown04[0xc];
    ShadowFade m_shadow;      // +0x10
    ShimmerDof m_shimmerDof;  // +0x64
};

}  // namespace Demo
}  // namespace Game
}  // namespace XG
