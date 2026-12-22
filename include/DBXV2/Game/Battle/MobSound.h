#pragma once
#include "Eva/EmMath.h"
#include "Game/Battle/MobStatsB0.h"

namespace XG {
namespace Eva {
class EmCamera;
}
namespace Game {
namespace Sound {
class Handle;
}
namespace Battle {

class Mob;
struct MobHitEntry;
struct MobPlayerSetup;

// The action a hit belongs to (GUESS: names).
struct MobHitAction {
    unsigned char m_pad00[0x20];
    short m_bacId20;
    unsigned char m_pad22[0x2a];
    int m_kind4c;
};

// A sound that can be stopped before it ends (GUESS: names).
struct MobSoundSlot {
    MobSoundSlot() : m_handle00(nullptr), m_kind08(0), m_cue0c(-1) {}
    void Clear();                // inlined
    void Stop();                 // inlined
    void StopAndForget();        // inlined

    Sound::Handle* m_handle00;
    int m_kind08;  // MobSound::Kind
    int m_cue0c;   // -1 for none
};
// One that goes on for as long as a hit does.
struct MobHoldSoundSlot {
    MobHoldSoundSlot() : m_handle00(nullptr), m_kind08(0), m_cue0c(-1), m_stopped10(0) {}
    void Clear();  // inlined
    void Stop();   // inlined

    Sound::Handle* m_handle00;
    int m_kind08;
    int m_cue0c;
    int m_stopped10;
};
// One of a skill.
struct MobSkillSoundSlot {
    MobSkillSoundSlot() : m_handle00(nullptr), m_kind08(0), m_cue0c(-1), m_skillSlot10(-1) {}
    void Clear();          // inlined
    void StopAndForget();  // inlined

    Sound::Handle* m_handle00;
    int m_kind08;
    int m_cue0c;
    int m_skillSlot10;
};

// The sounds and the voice of a fighter, Mob +0x9d8 (GUESS: names).
class MobSound {
public:
    // Which bank a cue is in.
    enum Kind {
        KIND_BATTLE = 0,
        KIND_FIGHTER = 2,
        KIND_VOICE = 3,
        KIND_GROUND = 4,  // the cue depends on the kind of ground
        KIND_SYSTEM = 5,
        KIND_BANK_140 = 6,
        KIND_BANK_13F = 7,
        KIND_BANK_1A2 = 8,
        KIND_SKILL = 10,
        KIND_SKILL_VOICE = 11,
        KIND_ULTIMATE = 12,
    };
    // How to play one, each kind keeps up to four sounds.
    enum Flags {
        FLAG_MOTION = 1,        // moves the mouth with a voice
        FLAG_FOLLOW = 2,        // stays with the fighter
        FLAG_ONCE_08 = 8,
        FLAG_HOLD = 0x10,
        FLAG_ONCE_40 = 0x40,
        FLAG_COMBI_VOICE = 0x80,  // only one of the partners says it
        FLAG_ONCE_100 = 0x100,
        FLAG_ONCE_800 = 0x800,
        FLAG_SKILL = 0x1000,
    };

    explicit MobSound(Mob* mob);  // 0x140115250
    ~MobSound();                  // 0x140115660

    void GetHitCue(const MobHitEntry* entry, const MobHitAction* action, int* kind, int* cue);  // 0x140115680
    int ForgetUnloadedBanks();                                  // 0x1401157b0
    void LoadSkillSet(int player, const MobPlayerSetup* setup);  // 0x1401158d0
    void LoadSkill(int slot, const MobStatsB0::SkillData* skill);  // 0x140115cc0
    void LoadSkills();                                          // 0x140115d70
    void PlayHit(const MobHitEntry* entry, const MobHitAction* action);  // 0x140115e30
    void PlayHitAt(const MobHitEntry* entry, const MobHitAction* action, Eva::EmVector pos, Eva::EmVector dir);  // 0x140116030
    void PlayHoldEnd();                                         // 0x140116210
    void Play(int kind, int cue, int flags);                    // 0x1401162c0
    void PlayAt(int kind, int cue, Eva::EmVector pos, Eva::EmVector dir, int flags);  // 0x140116350
    void UnloadSkill(int slot, const MobStatsB0::SkillData* skill);  // 0x140117050
    void Clear();                                               // 0x1401170d0
    void EndHold(int kind, int cue);                            // 0x140117270
    void StopHolds();                                           // 0x140117380
    void StopFollowing(int kind, int cue);                      // 0x1401173e0
    void StopAllFollowing();                                    // 0x140117440
    void StopAll08();                                           // 0x140117480
    void Stop100(int kind, int cue);                            // 0x1401174d0
    void StopAll100();                                          // 0x140117540
    void StopSkill(int kind, int cue, int slot);                // 0x140117590
    void StopAllSkills();                                       // 0x140117610
    void StopSkillSlot(int slot);                               // 0x140117660
    void StopAll800();                                          // 0x1401176c0
    void StopAll40();                                           // 0x140117710
    void Update();                                              // 0x140117760
    int GetBank(int kind);                                      // 0x140117a60

    static void operator delete(void* p);

    int GetSkillSlot();  // inlined
    bool IsMute();  // inlined
    void PlayInline(int kind, int cue, int flags);  // inlined
    void PlayHitAtInline(const MobHitEntry* entry, const MobHitAction* action, Eva::EmVector pos, Eva::EmVector dir);  // inlined

    enum { kSlots = 4, kSkills = 9, kPlayers = 14 };

    Mob* m_mob000;
    int m_bank008;        // of the fighter, -1 for none
    int m_voiceBank00c;
    int m_skillBanks010[kSkills];
    int m_skillVoiceBanks034[kSkills];
    MobSoundSlot m_following058[kSlots];
    MobSoundSlot m_slots098[kSlots];
    MobSoundSlot m_slots0d8[kSlots];
    MobHoldSoundSlot m_holds118[kSlots];
    int m_skillSlot178;   // slot of the skill the effects belong to, -1 for none
    MobSoundSlot m_slots180[kSlots];
    MobSoundSlot m_slots1c0[kSlots];
    MobSkillSoundSlot m_skills200[kSlots];
    int m_noPlace260;     // plays without a place in the stage
    // The skills of every player, for the actions borrowed from one.
    const MobStatsB0::SkillData* m_playerSkills268[kPlayers][kSkills];
    int m_playerBanks658[kPlayers][kSkills];
    int m_playerVoiceBanks850[kPlayers][kSkills];
};
static_assert(sizeof(MobSound) == 0xa48, "the sounds of a fighter");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
