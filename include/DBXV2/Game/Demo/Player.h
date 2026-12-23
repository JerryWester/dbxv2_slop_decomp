#pragma once
#include <string>
#include "Eva/EmMath.h"
#include "Game/Common/JobManager.h"
#include "Job/Helper.h"
#include "Game/Demo/FileName.h"

namespace XG {
namespace Eva { class EmDrawContext; }
namespace Game {
namespace Battle { class CharacterFileHandle; }
namespace Demo {

class Actor;
class Camera;
class Caption;
class CutMovie;
class CutTexture;
class Effects;
class PostEffect;
class SceneParam;
class SoundPlayer;
class Stage;

// GUESS: all names of this header besides Player, which the RTTI of its job
// functor gives.

// One entry of section +0x28 of the file; only the members the two methods
// below use.
struct CutsceneScene {
    int m_frame00;  // when it starts
    int m_unknown04;  // negative: nothing to run
    unsigned char m_unknown08[0x18];
};
static_assert(sizeof(CutsceneScene) == 0x20, "stride of the scenes");

struct CutsceneFile {
    void sub_140366c60();             // 0x140366c60, called only
    void sub_140366e00(float delta);  // 0x140366e00, called only
    void sub_140366fb0();  // 0x140366fb0, called only
    void SkipEmptyScenes();  // 0x140367130
    void StartNextScene();   // 0x140367210

    void Finish(float time) {
        m_finished08 = 1;
        m_time14 = time;
    }

    unsigned char m_unknown00[8];
    int m_finished08;
    int m_isPaused0c;
    unsigned char m_unknown10[4];
    float m_time14;  // when the current scene starts, or the end
    const FileHeader* m_header;  // +0x18
    int m_scene20;
    int m_unknown24;
    int m_unknown28;
    int m_unknown2c;
    const CutsceneScene* m_next30;
    int m_unknown38;
    int m_jump3c;  // number of the scene to go on with, from 1; 0: the next one, negative: end
};

// Turns a light of the scene from one direction to another.
struct LightMove {
    enum {
        LIGHT_0 = 0,
        LIGHT_1 = 1,
        LIGHT_BACKGROUND = 2,
        LIGHT_NUM = 3
    };

    LightMove() : m_light00(0), m_from10(Eva::EmMathConst::vZero), m_to20(Eva::EmMathConst::vZero),
                  m_frames30(0.0f), m_time34(0.0f) {}

    // Whether the end is reached.
    int Update(float delta);

    int m_light00;
    Eva::EmVector m_from10;
    Eva::EmVector m_to20;
    float m_frames30;
    float m_time34;  // frames of 1/60 second
};
static_assert(sizeof(LightMove) == 0x40, "LightMove size");

// GUESS: the class is not known; 0x14037e590 has it.
struct CutsceneFrameCount {
    int Round() const;  // 0x14037d6d0, to the nearest

    unsigned char m_unknown00[0x28];
    float m_frames28;
};

struct PlayParam;  // GUESS: what to play; Common::CmnDemoPlayer fills it

// Plays a cutscene; the object that MainSystem owns.
class Player {
public:
    explicit Player(const PlayParam& param);  // 0x14037c5d0
    ~Player();                                // 0x14037cac0

    static Player* GetCurrent();  // in Demo/MainSystem.h

    // The job of the physics.
    class CallbackUpdatePhys : public Common::IJobSectionCallback {
    public:
        virtual void Call();  // 0x14037d140

        Player* m_player08;
    };

    // Jobs.
    void QueueDrawActor(Job::HandlePrefix* job);     // 0x14037d1d0
    void DrawCutTexture(Job::HandlePrefix* job);     // 0x14037d260
    void DrawCaption(Job::HandlePrefix* job);        // 0x14037d2b0
    void DrawMovie(Job::HandlePrefix* job);          // 0x14037d300
    void QueueDrawStage(Job::HandlePrefix* job);     // 0x14037d350
    void UpdateActor(Job::HandlePrefix* job);        // 0x14037d9e0
    void UpdateCutTexture(Job::HandlePrefix* job);   // 0x14037dad0
    void Update(Job::HandlePrefix* job);             // 0x14037db00
    void UpdateCaption(Job::HandlePrefix* job);      // 0x14037db90
    void UpdateMovie(Job::HandlePrefix* job);        // 0x14037dc20
    void UpdatePostEffect(Job::HandlePrefix* job);   // 0x14037dc80
    void UpdateSceneParam(Job::HandlePrefix* job);   // 0x14037dce0
    void UpdateStage(Job::HandlePrefix* job);        // 0x14037dd40
    void StepStage(Job::HandlePrefix* job);          // 0x14037dd90
    void Render(Job::HandlePrefix* job);             // 0x14037dde0
    // Procedures of the sub scenes.
    static void PreRender(Eva::EmDrawContext* context);  // 0x14037f4b0
    static void Draw7(Eva::EmDrawContext* context);      // 0x14037f5c0

    void Stop();                                    // 0x14037d390
    void SetPaused(int paused);                     // 0x14037d9d0, folded with other setters
    int RequestFile();                              // 0x14037e020
    void Start();                                   // 0x14037e1a0, folded
    void SetUnknown148(int value);                  // 0x14037e390
    void MoveLight(int light, const LightMove& move);  // 0x14037e3a0
    void SetFlag2(int enable);                      // 0x14037e570
    void UpdateLights(float delta);                 // 0x14037f650

    int IsStopped() const;                          // 0x1401fd680, folded with other getters
    int IsPaused() const;                           // 0x1402df4b0, folded
    int sub_14037d710();                            // not read; GUESS: whether all parts are loaded
    int sub_14037d890();                            // not read; GUESS: loads the parts from the file

    int sub_1402b3150();  // folded with other getters

    // The file has come to its end or the player is stopped.
    bool IsHalted() const { return m_file != nullptr && (m_file->m_finished08 != 0 || m_isStopped != 0); }
    float GetDelta() const;

    // GUESS: getters. The commands test a missing player and then its member
    // once more; cl leaves out the second test when the member is read directly.
    CutsceneFile* GetFile() const { return m_file; }
    Camera* GetCamera() const { return m_camera; }
    Stage* GetStage() const { return m_stage; }
    Actor* GetActor() const { return m_actor; }
    Effects* GetEffects() const { return m_effects; }
    PostEffect* GetPostEffect() const { return m_postEffect; }
    SoundPlayer* GetSound() const { return m_sound; }
    SceneParam* GetSceneParam() const { return m_sceneParam; }
    CutTexture* GetCutTexture() const { return m_cutTexture; }
    Caption* GetCaption() const { return m_caption; }
    CutMovie* GetMovie() const { return m_movie; }

    unsigned char m_unknown00[0x18];
    std::string m_name18;
    unsigned int m_flags38;
    const void* m_givenData40;  // used instead of a file
    unsigned char m_unknown48[0x10];
    int m_isStopped;           // +0x58
    int m_isPaused;            // +0x5c
    unsigned char m_unknown60[0x10];
    Battle::CharacterFileHandle* m_request70;
    const void* m_data78;
    CutsceneFile* m_file;      // +0x80
    Camera* m_camera;          // +0x88
    Stage* m_stage;            // +0x90
    Actor* m_actor;            // +0x98
    Effects* m_effects;        // +0xa0
    PostEffect* m_postEffect;  // +0xa8
    SoundPlayer* m_sound;      // +0xb0
    SceneParam* m_sceneParam;  // +0xb8
    CutTexture* m_cutTexture;  // +0xc0
    Caption* m_caption;        // +0xc8
    CutMovie* m_movie;         // +0xd0
    LightMove* m_lights[LightMove::LIGHT_NUM];  // +0xd8
    unsigned char m_unknownf0[0x58];
    int m_unknown148;
    unsigned char m_unknown14c[0x1c];
};
static_assert(sizeof(Player) == 0x168, "Player size");

}  // namespace Demo
}  // namespace Game
}  // namespace XG
