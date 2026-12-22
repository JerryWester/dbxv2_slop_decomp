#include "Game/Common/TtlSoundUtil.h"
#include "Game/Common/CSoundPlay.h"
#include <cstddef>

namespace XG { namespace Game { namespace Sound {
// Existing game-owned contracts; provider and callee bodies remain separate.
int CreateAndPlayCue(int bank, int cue, int tag, void* source, void* velocity,
                     void* listener, void* forward, float maximum,
                     int attack_ms, int bypass, int flags);
void StopBankType(int bank_type, int release_ms);
void StopCue(int cue, int release_ms);
void StopPlayback(int cue, int playback_low, int release_ms);
}}}

namespace XG { namespace Game { namespace Common {
// GUESS field view only, not a recovered settings class or allocation extent.
// The getter stays opaque; only these two caller-used signed fields are known.
struct BattleMusicThresholdView {
    unsigned char unknown00[0x80];
    int threshold80;
    int threshold84;
};
static_assert(offsetof(BattleMusicThresholdView, threshold80) == 0x80, "caller field");
static_assert(offsetof(BattleMusicThresholdView, threshold84) == 0x84, "caller field");
BattleMusicThresholdView* sub_1408a13c0();

// GUESS storage identities; no contents or initial values are supplied here.
extern int dat_1414c3e74;
extern int dat_1414c3e78;  // current bank
extern int dat_1414c3e7c;  // current cue
extern int dat_14158f9f0;  // battle music state
extern int dat_14158f9f4;

void ResetBattleMusicState(int first, int second) {
    Sound::StopBankType(1, 500);
    dat_1414c3e74 = -1;
    dat_14158f9f0 = 0;
    dat_14158f9f4 = 0;
    dat_1414c3e78 = -1;
    dat_1414c3e7c = -1;
    int threshold80 = sub_1408a13c0()->threshold80;
    int threshold84 = sub_1408a13c0()->threshold84;
    int difference = second - first;
    if (difference > threshold84) {
        dat_14158f9f0 = 3;
    } else if (difference > threshold80) {
        dat_14158f9f0 = 1;
    } else {
        dat_14158f9f0 = difference < -threshold80 ? 2 : 0;
    }
}

// The three simple cue wrappers retain void pending independent caller evidence.
void PlaySoundCue(int bank, int cue) {
    Sound::CreateAndPlayCue(bank, cue, 0, nullptr, nullptr, nullptr, nullptr,
                           -1.0f, 0, 0, 0);
}

void FadeToSoundCue(int bank, int cue, int release_ms) {
    CSoundPlay::GetInstancePtr()->FadeOut(release_ms);
    Sound::StopBankType(1, release_ms);
    Sound::CreateAndPlayCue(bank, cue, 0, nullptr, nullptr, nullptr, nullptr,
                           -1.0f, 0, 0, 0);
    dat_1414c3e78 = bank;
    dat_1414c3e7c = cue;
}

void PlayIndexedSoundCue(int index, int cue) {
    Sound::CreateAndPlayCue(index * 2 + 4, cue, 0, nullptr, nullptr, nullptr,
                           nullptr, -1.0f, 0, 0, 0);
}

void StopTitleSound() {
    Sound::StopBankType(1, 0);
    Sound::StopBankType(2, 0);
    Sound::StopCue(0x19a, 0);
    CSoundPlay::GetInstancePtr()->FadeOut(500);
}

void FadeTitleSound(int release_ms) {
    CSoundPlay::GetInstancePtr()->FadeOut(release_ms);
    Sound::StopBankType(1, release_ms);
}

// GUESS names; C663 identifies both independent tail wrappers.
void StopSoundPlayback(int cue, int playback_low) {
    Sound::StopPlayback(cue, playback_low, 0);
}

void StopFixedTitleCue() {
    Sound::StopCue(0x1a2, 0);
}

}}}

namespace XG { namespace Game { namespace Menu {
void sub_1408a4a70(int cue) {
    Sound::CreateAndPlayCue(0x1a2, cue, 0, nullptr, nullptr, nullptr, nullptr,
                           -1.0f, 0, 0, 0);
}
}}}
