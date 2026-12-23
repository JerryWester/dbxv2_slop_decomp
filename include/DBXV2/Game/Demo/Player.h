#pragma once
#include "Game/Demo/MainSystem.h"

namespace XG {
namespace Game {
namespace Demo {

class Caption;
class CutTexture;
class SceneParam;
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

    unsigned char m_unknown00[0x80];
    CutsceneFile* m_file;      // +0x80
    unsigned char m_unknown88[8];
    Stage* m_stage;            // +0x90
    unsigned char m_unknown98[0x20];
    SceneParam* m_sceneParam;  // +0xb8
    CutTexture* m_cutTexture;  // +0xc0
    Caption* m_caption;        // +0xc8
};

}  // namespace Demo
}  // namespace Game
}  // namespace XG
