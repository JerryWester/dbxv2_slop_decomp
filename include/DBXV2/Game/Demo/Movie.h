#pragma once
#include <string>
#include <vector>

namespace XG {
namespace Eva { class EmDrawContext; }
namespace Game {
namespace Demo {

struct FileHeader;

// The movies of a cutscene, a member of its player.
// GUESS: all names; there is no RTTI.
class CutMovie {
public:
    enum Mode {
        MODE_FULL_SCREEN = 0,  // GUESS: the stage and the effects are switched off
        MODE_SMALL = 1         // sets the small scene type 2
    };

    CutMovie();                                 // 0x1403799a0
    ~CutMovie();                                // 0x1403799e0
    void Draw(Eva::EmDrawContext* context);     // 0x140379bc0, over the whole screen
    int IsLoaded();                             // 0x140379be0 also starts loading the file
    void Load(const FileHeader* file);          // 0x140379ca0
    void Pause(int pause);                      // 0x14037a040
    void Play(int mode);                        // 0x14037a070
    void LoadPlayer(int player, int index);     // 0x14037a0d0 one of the files, for one player
    void PlayPlayer(int player, int mode);      // 0x14037a220
    void Release();                             // 0x14037a290
    void Stop();                                // 0x14037a340
    void Update(float seconds);                 // 0x14037a3a0

private:
    void SetMode(int mode);                     // 0x14037a450

    int m_isRequested;                 // +0x00
    int m_isWaiting;                   // +0x04 loaded or loading, not started
    int m_isPlaying;                   // +0x08
    int m_isPaused;                    // +0x0c
    int m_stageValue;                  // +0x10 of the stage before the movie
    int m_mode;                        // +0x14 Mode
    int m_smallScene;                  // +0x18 of the scene before the movie, -1 if it is not changed
    int m_player;                      // +0x1c
    std::string m_path;                // +0x20
    std::vector<std::string> m_names;  // +0x40
};
static_assert(sizeof(CutMovie) == 0x58, "CutMovie size");

}  // namespace Demo
}  // namespace Game
}  // namespace XG
