#pragma once

// GUESS names for game-owned free sound helpers; this is not a recovered class.
namespace XG { namespace Game { namespace Common {
void ResetBattleMusicState(int first, int second);  // 0x1408a4750
void PlaySoundCue(int bank, int cue);  // 0x1408a4800
void FadeToSoundCue(int bank, int cue, int release_ms);  // 0x1408a4ac0
void PlayIndexedSoundCue(int index, int cue);  // 0x1408a4b50
void StopTitleSound();  // 0x1408a4ba0
void FadeTitleSound(int release_ms);  // 0x1408a4be0
void StopSoundPlayback(int cue, int playback_low);  // GUESS, 0x1408a4c40
void StopFixedTitleCue();  // GUESS, 0x1408a4c50
}}}
namespace XG { namespace Game { namespace Menu {
// Retain the existing TtlCmnList caller's declaration. Return contract remains
// open: leaving EAX from the inner call alone does not prove a non-void API.
void sub_1408a4a70(int cue);
}}}
