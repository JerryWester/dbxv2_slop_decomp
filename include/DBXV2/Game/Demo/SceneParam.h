#pragma once

namespace XG {
class SingletonObjList;
namespace Game {
namespace Demo {

struct FileHeader;

// The settings of the scene that a cutscene changes.
//
// GUESS: all names; there is no RTTI.

// Common::ShimmerDOFParam.
struct ShimmerDofSetting {
    ShimmerDofSetting() {}
    ShimmerDofSetting(int enable_, float unknown04_) : enable(enable_), unknown04(unknown04_) {}
    void Reset();  // 0x1403800f0
    void Apply();  // 0x140380050
    void Read();   // takes the setting of the scene
    void ApplyImpl();

    int enable;
    float unknown04;
};

// Five numbers of Common::ShadowParam.
struct ShadowSetting {
    ShadowSetting() {}  // GUESS: with it cl leaves out the stack cookie of CommandShadow, as the game does
    ShadowSetting(int perspective_, float shadow_far_, float unknown08_, float unknown0c_, float unknown10_,
                  float ortho_proj_scale_)
        : perspective(perspective_), shadow_far(shadow_far_), unknown08(unknown08_), unknown0c(unknown0c_),
          unknown10(unknown10_), ortho_proj_scale(ortho_proj_scale_) {}
    void Reset();  // 0x1403800c0
    void Apply();  // 0x14037ff40
    void Read();   // takes the setting of the scene
    void ApplyImpl();

    int perspective;
    float shadow_far;
    float unknown08;  // ShadowParam +0x40
    float unknown0c;  // ShadowParam +0x44
    float unknown10;  // ShadowParam +0x48
    float ortho_proj_scale;
};

// Fades the shadow of the scene from one setting to another.
class ShadowFade {
public:
    ShadowFade()
        : m_saved(1, 35.0f, 0.9f, 0.01f, 0.01f, 20.0f), m_from(1, 35.0f, 0.9f, 0.01f, 0.01f, 20.0f),
          m_to(1, 35.0f, 0.9f, 0.01f, 0.01f, 20.0f), m_rest(0.0f), m_frames(0.0f), m_active(0) {}
    void SetPerspective(int perspective);                 // 0x140380340
    // Takes the setting at once if `frames` is not above 0.
    void Start(const ShadowSetting& setting, int frames);  // 0x140380160
    void Update(float delta);                             // 0x1403804b0, seconds

    ShadowSetting m_saved;   // from before the cutscene
    ShadowSetting m_from;  // +0x18
    ShadowSetting m_to;    // +0x30
    float m_rest;          // +0x48, frames of 1/60 second
    float m_frames;        // +0x4c
    int m_active;          // +0x50
};

// Changes the setting of the scene.
class ShimmerDof {
public:
    ShimmerDof() : m_saved(0, 0.0f) {}
    void SetEnable(int enable);                  // 0x140380100
    void Set(const ShimmerDofSetting& setting);  // 0x1403802d0

    ShimmerDofSetting m_saved;  // from before the cutscene
};

class SceneParam {
public:
    // Reads the settings to put back later, and creates Battle::SceneCtrl if there is none.
    SceneParam();                                         // 0x14037f990
    ~SceneParam();                                        // 0x14037fc30
    int IsLoaded();                                       // 0x14037fdd0
    void Load(const FileHeader* file);                    // 0x14037fe00, requests the stage of the file
    void ReleaseStage();                                  // 0x14037fef0
    void ReleaseStageImpl();
    void RestoreStage();                                  // 0x140380440, the settings of the stage
    void Update(float delta);                             // 0x140380460, seconds

    int m_hasStage;  // Load has asked for one
    SingletonObjList* m_singletons;  // +0x08, set if SceneCtrl is ours
    ShadowFade m_shadow;      // +0x10
    ShimmerDof m_shimmerDof;  // +0x64
};
static_assert(sizeof(SceneParam) == 0x70, "SceneParam size");

}  // namespace Demo
}  // namespace Game
}  // namespace XG
