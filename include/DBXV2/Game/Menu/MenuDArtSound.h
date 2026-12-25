#pragma once
#include "Eva/EmRandom.h"
#include "XG/Singleton.h"
#include <vector>

namespace XG {
namespace Game {
namespace Sound { class Handle; }
namespace Menu {

// A track in the list of the art book. GUESS: names.
struct DArtSoundTrackView {
    enum Kind { KIND_LIST = 9, KIND_STOP = 11 };

    int IsOther() const { return !(kind == KIND_LIST || kind == KIND_STOP); }

    int id;     // 0x00
    int kind;   // 0x04 selects the sound bank; 9 and 11 get another button guide
    int value;  // 0x08 the cue, or the id of a list
};

// A part of a list. GUESS: names.
struct DArtSoundListPart {
    int unk00;
    int track;    // 0x04 an id
    int seconds;  // 0x08
};

// Plays the music of the art book (vtable 0x1410a9ff0). GUESS: all other names.
class MenuDArtSound : public Singleton<MenuDArtSound> {
public:
    MenuDArtSound();           // 0x1404db0d0
    virtual ~MenuDArtSound();  // in 0x1404db350

    void LoadBanks();          // 0x1404db920
    void Play(int index);      // 0x1404db9a0
    void sub_1404dbbf0();      // plays the default track
    void Release();            // 0x1404dbc00
    void Update(float delta);  // 0x1404dbd90
    // Stops the music, fading for this many milliseconds.
    void sub_1404dbd50(int milliseconds);
    // The list of the tracks; folded with other getters of a member.
    std::vector<DArtSoundTrackView*>& sub_1403d0e40();

private:
    struct List {
        int id;                         // 0x00
        std::vector<DArtSoundListPart*> parts;   // 0x08
    };
    struct PlaylistEntry {
        DArtSoundTrackView* track;  // 0x00
        int seconds;                // 0x08 above 0: for so long, 0: once, below 0: until this time of the cue
    };

    void Change(int bank, int cue, int player_mode, int release_ms, int unused);  // 0x1404dbef0
    void PlayNext();                                                              // 0x1404dbfc0
    void Shuffle();                                                               // 0x1404dc060
    const List* FindList(int id) const;
    DArtSoundTrackView* FindTrack(int id) const;
    Sound::Handle*& GetCurrent() {
        if (m_next == 0) {
            return m_handles[1];
        }
        return m_handles[0];
    }
    Sound::Handle*& GetNext() {
        if (m_next == 0) {
            return m_handles[0];
        }
        return m_handles[1];
    }
    // The one that plays. Change starts a cue in the other one.
    Sound::Handle* GetHandle() const { return m_next == 1 ? m_handles[0] : m_handles[1]; }

    int m_banks_loaded;                         // 0x08
    int m_ready;                                // 0x0c GUESS: the lists are filled, by 0x1404db550 (not read)
    Eva::EmRandom m_random;                     // 0x10
    Sound::Handle* m_handles[2];                // 0x20
    int m_next;                                 // 0x30 index of the handle for the next cue
    DArtSoundTrackView* m_track;                // 0x38
    DArtSoundTrackView* m_last_track;           // 0x40
    int m_default;                              // 0x48 index of a track
    int m_playing;                              // 0x4c
    int m_is_list;                              // 0x50
    int m_index;                                // 0x54 in the playlist
    float m_time;                               // 0x58
    float m_length;                             // 0x5c of the entry, see PlaylistEntry
    std::vector<DArtSoundTrackView*> m_tracks;  // 0x60
    std::vector<List> m_lists;                  // 0x78
    std::vector<PlaylistEntry> m_playlist;      // 0x90
};
static_assert(sizeof(MenuDArtSound) == 0xa8, "Menu::MenuDArtSound size");

}  // namespace Menu
}  // namespace Game
}  // namespace XG
