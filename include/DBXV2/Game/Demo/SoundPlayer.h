#pragma once

#include <cstddef>
#include <unordered_map>
#include <vector>

namespace XG {
namespace Game {

namespace Battle {
class CharacterFileHandle;
}
namespace Sound {
class Handle;
}

namespace Demo {

// The file with the times of the sounds.
struct SoundEventFile {
    struct Event {
        int frame;
        int unknown04;
        int cue;  // nothing is played below 0
        int unknown0c;
    };

    const Event* GetEvents() const;  // 0x140380d40

    char unknown00[8];  // GUESS: magic and version
    int num;            // +0x08
    unsigned int offset;  // +0x0c, of the events from the start of the file
};

// Plays the sounds of a cutscene: three banks, each with a number of handles.
//
// GUESS: all names; there is no RTTI.
class SoundPlayer {
public:
    enum { NUM_TYPES = 3 };

    void OnStop();  // 0x14001f580, folded: does nothing

    SoundPlayer();   // 0x140380be0
    ~SoundPlayer();  // 0x140380d10

    int IsLoaded() const;                               // 0x140380d60
    int IsPrepared(int type);                           // 0x140380d90
    void SetPaused(int type, int paused, int fade_ms);  // 0x140381860
    void Play(int type, int cue);                       // 0x140381960
    void Release();                                     // 0x140381ad0
    void StopAll();                                     // 0x140381c50
    void CreateHandles();                               // 0x140381d70
    void Stop(int type, int release_ms);                // 0x140381f70
    // Plays the sounds of the file whose time has come.
    void Update(float delta);                           // 0x140382060
    // The handle that plays the cue, or with -1 one that is free. Refers to a
    // null pointer if there is none.
    Sound::Handle*& FindHandle(int type, int cue);      // 0x1403823c0

private:
    int CheckPrepared(int type);
    void PlayHandle(int type, int cue);
    typedef std::vector<Sound::Handle*> HandleList;

    typedef std::unordered_map<int, HandleList> HandleMap;

    HandleMap m_handles;
    int m_prepared[NUM_TYPES];            // +0x40, GUESS: a cue that waits for its start, or -1
    Battle::CharacterFileHandle* m_file;  // +0x50, SoundEventFile
    int m_next;                           // +0x58, the next event
};
static_assert(sizeof(SoundPlayer) == 0x60, "SoundPlayer");

}  // namespace Demo
}  // namespace Game
}  // namespace XG
