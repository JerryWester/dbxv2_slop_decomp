#pragma once
#include "Eva/EmMath.h"
#include <cstdint>

namespace XG {
namespace Game {
namespace Sound {

// Size 0x80 (allocated with `new (0x80)` by the cue factories at
// 0x140362760 / 0x140362aa0).
class Handle {
public:
    Handle(int cue_id, int category, int keep_playing, void* player, void* owner);
    virtual ~Handle();

    // Method names are inferred from field access and player calls.
    void DetachOwner();  // 0x1403611c0
    void BeginFadeIn(int duration);  // 0x1403611d0
    void BeginFadeOut(int duration);  // 0x140361200
    int QueryOwner(void* output);  // 0x140361220
    int GetOwnerStatus();  // 0x140361240
    void* GetOwner();  // GUESS name; ICF 0x140022660, m_owner; declaration only
    void* GetPlayer();  // 0x140361260
    int GetPlayerValue();  // 0x140361270
    std::int64_t GetPlaybackValue();  // 0x140361290
    int GetStatus();  // 0x1403612a0
    int GetCueId();  // ICF 0x140043140 (returns m_cue_id)
    int GetCategory();  // ICF 0x1400431a0 (returns m_category)
    int GetPlaybackLow();  // GUESS name; ICF 0x140046ee0, m_playback.low
    int GetPlaybackId();  // GUESS name; ICF 0x1402a4550, m_playback.id; declaration only
    void SetUnknown10(int value);  // GUESS name; ICF 0x140043410, m_unk10
    int GetUnknown10();  // GUESS name; ICF 0x1400433d0, m_unk10; declaration only
    int IsStopped();  // 0x1403612c0
    int GetPlayerParameter();  // 0x1403612f0
    int IsStatusTwo();  // 0x140361300
    int IsPastStatusOne();  // 0x140361330
    void SetPaused(int paused, int fade_ms);  // 0x140361360
    void SetMuted(int muted);  // 0x140361aa0

    // GUESS: cue playback routing; provider operations retain opaque call contracts.
    int PlayCue(int cue, int attack_ms, int mode, int unused, int flags);  // 0x1403613f0

    int ResolveAndPlay(void* cue, int priority, int mode, int unused, int flags);  // 0x140361520
    int PlayWithParameters(int cue, int priority, int release_ms, int temporary_value, int mode, int unused, int flags);  // 0x140361590
    void ResetFade();  // 0x140361620
    void SetSourceRange(float minimum, float maximum);  // 0x140361680
    void SetListenerTransform(const Eva::EmVector* position, const Eva::EmVector* forward);  // 0x1403616d0
    void SetSourceTransform(const Eva::EmVector* position, const Eva::EmVector* velocity);  // 0x1403617b0
    void SetSpatialEnabled(int enabled);  // 0x140361860
    void SetPlayerValue(int group, float value);  // 0x140361b30
    void SetFadeScale(float scale);  // 0x140361c00
    void SetPlayerMode(int mode);  // 0x140361c10
    void SetPlaybackFlag(int flag);  // 0x140361c40
    void SetTag(int tag);  // 0x140361c80
    void ApplyVolume(float volume);  // 0x140361c90

    void UpdateDirectionControl(const Eva::EmVector* position, const Eva::EmVector* origin, const Eva::EmVector* direction);  // 0x1403618d0
    void UpdateDistanceControl(const Eva::EmVector* position, const Eva::EmVector* origin, float maximum);  // 0x140361a40
    void SetAisacControl(int control, float value);  // 0x140361b60
    // GUESS: public reconstruction entry for the same private release-stop operation.
    void StopWithReleaseTime(int release_ms);  // 0x140361d00
    void StopImmediately();  // 0x140361d70
    void UpdateFade();  // 0x140361dd0
    void EnsureSpatialObjects();  // 0x140361ec0

private:
    bool IsPlaying() const;
    void StopWithRelease(int release_ms);
    void SetVolume(float volume);

    int m_cue_id;                  // +0x08
    int m_category;                // +0x0c (index into the per-category volume table)
    int m_unk10;                   // +0x10
    void* m_player;                // +0x18 (CriAtomExPlayerHn)
    void* m_owner;                 // +0x20
    struct PlaybackIds { int low; int id; } m_playback;             // +0x28
    float m_volume;                // +0x30
    float m_mute_scale;            // +0x34
    int m_release_time;            // +0x38
    int m_attack_time;             // +0x3c
    int m_stop_time;               // +0x40
    int m_fade_active;            // +0x44
    int m_pause_after_fade;       // +0x48
    int m_fade_in;                // +0x4c
    float m_fade_scale;            // +0x50
    float m_fade_elapsed;         // +0x54
    float m_fade_duration;        // +0x58
    void* m_3d_source;             // +0x60 (CriAtomEx3dSourceHn)
    void* m_3d_listener;           // +0x68 (CriAtomEx3dListenerHn)
    int m_unk70;                   // +0x70
    float m_unk74;                 // +0x74
    int m_unk78;                   // +0x78
};

}  // namespace Sound
}  // namespace Game
}  // namespace XG
