#pragma once
#include <vector>
#include "XG/Heap.h"
#include "Game/Sound/Handle.h"

namespace XG {
namespace Game {
namespace Quest {

// RTTI QuestVoice (vtable dat_141113e38, one slot: the deleting destructor).
// The quest voice player: one sound player per voice cue sheet (0x144..0x147
// and 0x148..0x17b map to slots 1..0x38, everything else to slot 0), plus
// extra players a sheet may need, and a per-slot timer that marks a voice as
// finished 3 s after its last line. QuestBattleTalk and the quest scripts use
// it. GUESS: member names.
class QuestVoice {
public:
    enum { kSlotCount = 0x8a };

    QuestVoice();           // 0x14081ac40
    virtual ~QuestVoice();  // inlined into the deleting destructor 0x14081ace0

    void AddPlayer(int sheet, int cue_sheet);                // 0x14081ae60
    int QueryOwner(int sheet, void* output);                 // 0x14081af20
    int IsStopped(int sheet);                                // 0x14081afb0
    int Play(int sheet, int line, int notify);               // 0x14081b150
    int PlayNamed(int sheet, void* cue, int notify);         // 0x14081b390
    void Load(int sheet);                                    // 0x14081b5d0
    void Stop(int sheet);                                    // 0x14081b660
    void StopAll();                                          // 0x14081b7e0
    void Update(float elapsed);                              // 0x14081b990

private:
    static int GetSlot(int sheet) {
        int slot = 0;
        if (sheet == 0x144) {
            slot = 1;
        } else if (sheet == 0x146) {
            slot = 2;
        } else if (sheet == 0x145) {
            slot = 4;
        } else if (sheet == 0x147) {
            slot = 3;
        } else if (sheet >= 0x148 && sheet <= 0x167) {
            slot = 5 + (sheet - 0x148);
        } else if (sheet >= 0x168 && sheet <= 0x17b) {
            slot = 0x25 + (sheet - 0x168);
        }
        return slot;
    }

    Sound::Handle* m_players08[kSlotCount];                   // +0x008
    std::vector<Sound::Handle*> m_extra458[kSlotCount];       // +0x458
    float m_timer1148[kSlotCount];                            // +0x1148: -1 when idle
    int m_done1370[kSlotCount];                               // +0x1370
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
