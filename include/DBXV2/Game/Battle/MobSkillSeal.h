#pragma once
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

class Mob;

// The skills a fighter cannot use for a while, Mob +0x11c0 (GUESS: names).
class MobSkillSeal {
public:
    enum { kSkills = 9 };

    explicit MobSkillSeal(Mob* mob);  // 0x140114e60
    ~MobSkillSeal();                  // folded, 0x14001f580

    int GetId(int slot) const;                   // 0x140114f10
    int IsSealed(int slot) const;                // 0x140114f30
    int HasJustEnded(int slot) const;            // 0x140114f50
    void Pause();                                // 0x140114f70
    void Reset();                                // 0x140114f80
    void Release(int slot);                      // 0x140115010
    void Resume();                               // 0x140115040
    void Seal(int slot, float seconds, int id);  // 0x140115050
    void Update(float seconds);                  // 0x140115080

    static void operator delete(void* p) { XG::HeapFree(p); }

private:
    struct Entry {
        Entry() : m_time00(0) {}
        int m_time00;   // frames left, 16.16
        int m_id04;     // what seals it, -1 for nothing
        int m_ended08;  // 1 in the frame the time runs out
    };

    void ResetInline();  // inlined

    Mob* m_mob00;
    Entry m_entries08[kSkills];
    int m_paused74;
};
static_assert(sizeof(MobSkillSeal) == 0x78, "MobSkillSeal size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
