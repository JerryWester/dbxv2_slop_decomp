#pragma once

namespace XG {
namespace Game {
namespace Sound {

// Size 0x80 (allocated with `new (0x80)` by the cue factories at
// 0x140362760 / 0x140362aa0).
class Handle {
public:
    Handle(int cue_id, int category, int keep_playing, void* player, void* owner);
    virtual ~Handle();

private:
    bool IsPlaying() const;
    void StopWithRelease(int release_ms);
    void SetVolume(float volume);

    int m_cue_id;                  // +0x08
    int m_category;                // +0x0c (index into the per-category volume table)
    int m_unk10;                   // +0x10
    void* m_player;                // +0x18 (CriAtomExPlayerHn)
    void* m_owner;                 // +0x20
    long long m_unk28;             // +0x28
    float m_volume;                // +0x30
    float m_mute_scale;            // +0x34
    int m_release_time;            // +0x38
    int m_attack_time;             // +0x3c
    int m_stop_time;               // +0x40
    int m_unk44;                   // +0x44
    int m_unk48;                   // +0x48
    int m_unk4c;                   // +0x4c
    float m_fade_scale;            // +0x50
    int m_unk54;                   // +0x54
    int m_unk58;                   // +0x58
    void* m_3d_source;             // +0x60 (CriAtomEx3dSourceHn)
    void* m_3d_listener;           // +0x68 (CriAtomEx3dListenerHn)
    int m_unk70;                   // +0x70
    float m_unk74;                 // +0x74
    int m_unk78;                   // +0x78
};

}  // namespace Sound
}  // namespace Game
}  // namespace XG
