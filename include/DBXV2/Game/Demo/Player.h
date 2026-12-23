#pragma once
#include "Eva/EmMath.h"
#include "Game/Demo/FileName.h"
#include "Game/Demo/MainSystem.h"

namespace XG {
namespace Game {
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
    void sub_140366fb0();  // 0x140366fb0, called only
    void SkipEmptyScenes();  // 0x140367130
    void StartNextScene();   // 0x140367210

    void Finish(float time) {
        m_finished08 = 1;
        m_time14 = time;
    }

    unsigned char m_unknown00[8];
    int m_finished08;
    unsigned char m_unknown0c[8];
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

// Plays a cutscene; the object that MainSystem owns. Only the members the
// commands use are known. MainSystem calls it MainSystemOwned18.
class Player {
public:
    static Player* GetCurrent() {
        return reinterpret_cast<Player*>(MainSystem::GetInstancePtr()->m_owned18);
    }

    // Address-only bridges.
    struct Unknown14037e3a0 {
        Unknown14037e3a0() : m_time34(0.0f) {}
        int m_index00;
        Eva::EmVector m_from10;
        Eva::EmVector m_to20;
        float m_frames30;
        float m_time34;
    };
    int sub_1402b3150();                                            // folded with other getters
    void sub_14037e3a0(int index, const Unknown14037e3a0& value);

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

    unsigned char m_unknown00[0x80];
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
};

}  // namespace Demo
}  // namespace Game
}  // namespace XG
