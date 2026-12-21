#pragma once
#include "XG/Singleton.h"
#include "Eva/EmRandom.h"
#include <vector>
#include <cstdint>

namespace XG { namespace Game { namespace Sound { class Handle; }}}
namespace XG { namespace Game { namespace Common {

// C641/C644: playlist player and its reviewed field prefix. The original
// allocation extent and complete class/API recovery remain unreviewed.
class CSoundPlay : public Singleton<CSoundPlay> {
public:
    CSoundPlay();
    ~CSoundPlay() override;
    void Stop();
    int Play(int list, int mode);  // GUESS name; 0x1402d5a10
    void ApplyVolume(float volume);  // GUESS name; 0x1402d5e00
    void FadeOut(int release_ms);  // GUESS name; 0x1402d5e10
    void Update();  // GUESS name; 0x1402d5e60

private:
    inline void FadeOutImpl(int release_ms);  // GUESS reconstruction helper, C646
    struct Entry { int bank; int cue; };
    static_assert(sizeof(Entry) == 8, "reviewed playlist element stride");
    Sound::Handle* m_handle;       // +0x08
    std::vector<Entry> m_entries;  // +0x10
    int m_state;                  // +0x28: 0 idle, 1 playing, 2 fading
    int m_index;                  // +0x2c
    Entry m_current;              // +0x30
    int m_list;                   // +0x38
    int m_mode;                   // +0x3c
    Eva::EmRandom m_random;       // +0x40
    std::int64_t m_last_playback;  // +0x50; initialized to -1
};
static_assert(sizeof(CSoundPlay) == 0x58, "reviewed field-prefix model, not allocation proof");

}}}
