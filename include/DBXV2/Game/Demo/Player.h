#pragma once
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
struct FileHeader;

// GUESS: all names of this header besides Player, which the RTTI of its job
// functor gives.

struct CutsceneFile {
    unsigned char m_unknown00[0x18];
    const FileHeader* m_header;  // +0x18
};

// Plays a cutscene; the object that MainSystem owns. Only the members the
// commands use are known. MainSystem calls it MainSystemOwned18.
class Player {
public:
    static Player* GetCurrent() {
        return reinterpret_cast<Player*>(MainSystem::GetInstancePtr()->m_owned18);
    }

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
