#include "Game/Sound/Handle.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Sound {

extern void sub_140361620(Handle* self);

// Sound system singleton (dat_1415681f0).
struct SoundSys81F0 {
    // Returns [this+0x14]; identical-code-folded with ao::CAccount::IsFlag14.
    int IsMuted() const;
    float GetCategoryVolume(int category) const;  // sub_140362a80
};
extern SoundSys81F0* g_sound_sys_81f0;  // dat_1415681f0

extern "C" {
int sub_14099587c(void* player);
int sub_140995900(void* player);
void sub_140995c94(void* player, int flag);
void sub_140995ff4(void* player, void* listener);
void sub_140996018(void* player, void* source);
void sub_140996af8(void* player, int ms);
void sub_140996c24(void* player, float volume);
void sub_1409974a8(void* player);
void sub_14099a350(void* player, int ms);
void sub_1409970c0(void* player);
void sub_14099a370(void* player, int ms);
void sub_14099ab58(void* listener);
void sub_14099baa4(void* source);
}

// The retail UCOMISS branch treats an unordered volume as equal to -1.0f
// (no parity check), as in the other DBXV2 float_control(precise, off) units.
#pragma float_control(precise, off, push)
inline void Handle::SetVolume(float volume) {
    if (m_player != nullptr) {
        float category = g_sound_sys_81f0->GetCategoryVolume(m_category);
        if (volume != -1.0f) {
            m_volume = volume;
        }
        sub_140996c24(m_player, m_volume * category * m_fade_scale * m_mute_scale);
        sub_1409974a8(m_player);
    }
}

Handle::Handle(int cue_id, int category, int keep_playing, void* player, void* owner)
    : m_cue_id(cue_id),
      m_category(category),
      m_unk10(0),
      m_player(player),
      m_owner(owner),
      m_unk28(-1),
      m_volume(1.0f),
      m_mute_scale(1.0f),
      m_release_time(500),
      m_attack_time(0),
      m_stop_time(-1),
      m_unk44(0),
      m_unk48(0),
      m_unk4c(0),
      m_fade_scale(1.0f),
      m_unk54(0),
      m_unk58(0),
      m_3d_source(nullptr),
      m_3d_listener(nullptr),
      m_unk70(0),
      m_unk74(1.0f),
      m_unk78(-1) {
    if (!keep_playing && m_player != nullptr) {
        sub_140361620(this);
        sub_140995c94(m_player, 0);
    }
    int muted = g_sound_sys_81f0->IsMuted();
    if (m_category == 0) {
        // Separate stores per arm (not a ?: select): retail keeps the merged
        // store ahead of the m_player test and reloads m_category afterwards,
        // exactly as in the out-of-line copy of this block at 0x140361aa0.
        if (muted) {
            m_mute_scale = 0.0f;
        } else {
            m_mute_scale = 1.0f;
        }
        SetVolume(m_volume);
    }
    if (m_player != nullptr) {
        sub_14099a350(m_player, m_attack_time);
        sub_14099a370(m_player, m_release_time);
    }
}
#pragma float_control(pop)

inline bool Handle::IsPlaying() const {
    if (m_player == nullptr) return false;
    int status = sub_14099587c(m_player);
    return status != 0 && status != 3 && status != 4;
}

inline void Handle::StopWithRelease(int release_ms) {
    if (m_player != nullptr) {
        sub_140361620(this);
        if (m_release_time != release_ms) {
            sub_14099a370(m_player, release_ms);
            m_release_time = release_ms;
        }
        int time = sub_140995900(m_player);
        m_stop_time = time;
        if (time >= 0) {
            m_stop_time = time + m_release_time;
        }
        sub_140996af8(m_player, 0);
        sub_1409970c0(m_player);
    }
}

Handle::~Handle() {
    if (IsPlaying()) {
        if (m_player != nullptr) {
            sub_140361620(this);
            sub_140995c94(m_player, 0);
        }
        StopWithRelease(500);
    }
    if (m_3d_source != nullptr || m_3d_listener != nullptr) {
        StopWithRelease(500);
        while (IsPlaying()) {
        }
        if (m_3d_source != nullptr) {
            sub_140996018(m_player, nullptr);
            sub_14099baa4(m_3d_source);
        }
        if (m_3d_listener != nullptr) {
            sub_140995ff4(m_player, nullptr);
            sub_14099ab58(m_3d_listener);
        }
    }
}

}  // namespace Sound
}  // namespace Game
}  // namespace XG
