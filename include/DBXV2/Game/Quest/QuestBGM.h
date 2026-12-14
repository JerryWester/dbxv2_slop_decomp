#pragma once
#include "Game/Sound/Handle.h"

namespace XG {
namespace Game {
namespace Menu {
void sub_140361d00(void* handle, int fade_ms);  // fade out a sound player
}
namespace Quest {

// RTTI QuestBGM (vtable dat_141113d18): the music of a quest. It owns five
// cue slots (one sound player each), plays one at a time and crossfades to
// the slot a subclass picks every frame (slot 4 plays a cue chosen by the
// caller). Subclasses: QuestEncountBGM (by enemy distance), QuestEventBGM
// and QuestGBBBGM (by the flags the quest script sets). GUESS: member names.
class QuestBGM {
public:
    enum { kSlotCount = 5, kDirectSlot = 4 };

    QuestBGM();           // 0x14081a470
    // 0x14081a530. Retail inlines it into its own deleting destructor but
    // calls it from the subclass ones; one TU here cannot do both, so it is
    // out of line and ??_GQuestBGM stays equivalent.
    virtual ~QuestBGM();

    virtual int GetType() { return 0; }  // [1] ICF 0x14001f590
    virtual void Select(float elapsed);  // [2] 0x14081abc0: play slot 0
    virtual int IsActive();              // [3] 0x14081a650

    void ClearFlag(unsigned int flag);                         // 0x14081a620
    void SetFlag(unsigned int flag);                           // 0x14081a630
    int TestFlag(unsigned int flag);                           // 0x14081a640
    void Request(int slot, int fade_out, int fade_in);         // 0x14081a6b0
    void PlayDirect(int cue, int fade_out, int fade_in);       // 0x14081a750
    void Stop();                                               // 0x14081a7c0
    void UpdateDistance(const Eva::EmVector* source, const Eva::EmVector* listener,
                        float maximum);                        // 0x14081a860
    void SetFlag(unsigned int flag, int on);                   // 0x14081a8d0
    void SetVolume(float volume);                              // 0x14081a8f0
    void SetCues(const short* cues, int acb);                  // 0x14081a910
    void FadeOut(int fade_out, int force);                     // 0x14081a9e0
    void Update(float elapsed);                                // 0x14081aa50

protected:
    struct Slot {
        Slot() : m_handle(nullptr), m_acb(-1), m_cue(-1) {}

        Sound::Handle* m_handle;
        int m_acb;  // the cue sheet the player was made for
        int m_cue;
    };

    Sound::Handle* GetHandle(int slot) {
        if (static_cast<unsigned int>(slot) <= kDirectSlot) {
            return m_slots08[slot].m_handle;
        }
        return nullptr;
    }
    void FadeOutCurrent(int fade_out) {  // the caller then sets state 3
        if (static_cast<unsigned int>(m_current58) <= kDirectSlot) {
            Sound::Handle* handle = m_slots08[m_current58].m_handle;
            if (handle != nullptr && handle->IsStatusTwo()) {
                Menu::sub_140361d00(handle, fade_out);
            }
        }
    }

    Slot m_slots08[kSlotCount];  // +0x08; PlayDirect sets the cue of slot 4
    int m_current58;             // +0x58
    int m_next5c;                // +0x5c
    int m_previous60;            // +0x60
    int m_state64;               // +0x64: 1 playing, 2 started, 3 fading out
    int m_fadeIn68;              // +0x68
    unsigned int m_flags6c;      // +0x6c
    float m_volume70;            // +0x70
};

// RTTI QuestEncountBGM (vtable dat_141113bf8): picks the battle music by the
// distance to the nearest enemy and whether it is targeting the player.
class QuestEncountBGM : public QuestBGM {
public:
    QuestEncountBGM();  // 0x140819eb0
    ~QuestEncountBGM() override {}
    int GetType() override { return 1; }  // ICF 0x14001fa10
    void Select(float elapsed) override;  // 0x140819f30
};

// RTTI QuestEventBGM (vtable dat_141113c48).
class QuestEventBGM : public QuestBGM {
public:
    QuestEventBGM();  // 0x14081a250
    ~QuestEventBGM() override {}
    int GetType() override { return 2; }  // ICF 0x140088800
    void Select(float elapsed) override;  // 0x14081a2d0
};

// RTTI QuestGBBBGM (vtable dat_141113c98).
class QuestGBBBGM : public QuestBGM {
public:
    QuestGBBBGM();  // 0x14081a360
    ~QuestGBBBGM() override {}
    int GetType() override { return 3; }  // ICF 0x140088f10
    void Select(float elapsed) override;  // 0x14081a3e0
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
