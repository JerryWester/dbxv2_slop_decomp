#include "Game/Sound/Handle.h"
#include "XG/Heap.h"
#include "Game/Common/FrameTiming.h"
#include <cmath>
#include <cstddef>

namespace XG {
namespace Log { XGCORE_API void OutputString(const char* name, const char* format, ...); }
namespace Game {
namespace Menu {
// Existing opaque cue-routing ABI, also used by Menu::OggyBase.
int sub_1403613f0(void* handle, int cue, int priority, int mode, int unused, int flags);
}
namespace Sound {

extern void* dat_1415681c0;
extern int sub_140156360(void* state);

// Twelve-byte vectors passed to the opaque spatial audio interface.
struct AudioVector3 { float x, y, z; };

// Sound system singleton (dat_1415681f0).
struct SoundSys81F0 {
    // Returns [this+0x14]; identical-code-folded with ao::CAccount::IsFlag14.
    int IsMuted() const;
    float GetCategoryVolume(int category) const;  // sub_140362a80
};
extern SoundSys81F0* g_sound_sys_81f0;  // dat_1415681f0

extern "C" {
// Caller-only identities; provider bodies and owner layout remain external.
int sub_140992998(void* owner);
int sub_140363230(SoundSys81F0* system, int cue_id);
void sub_140996390(void* player, void* owner, int cue);
void sub_140996754(void* player, int flags);
int sub_140995e14(void* player);
int sub_140996c4c(void* player);
void* sub_14099b5e0(const int* config, void* work, int work_size);
void* sub_14099a7c4(const int* config, void* work, int work_size);
void sub_140997344(void* player);
void sub_14099605c(void* player, int control, float value);
void sub_14099bd40(void* source, float minimum, float maximum);
void sub_14099be10(void* source);
void sub_14099ae84(void* listener, const AudioVector3* position);
void sub_14099ad0c(void* listener, const AudioVector3* forward, const AudioVector3* up);
void sub_14099af1c(void* listener);
void sub_14099bd70(void* source, const AudioVector3* position);
void sub_14099bcf4(void* source, const AudioVector3* velocity);
void sub_1409968fc(void* player, int enabled);
void sub_1409961b8(void* player, int group, float value);
void sub_140995bfc(void* player, int mode);
int sub_140994224(int playback);
void sub_14099475c(int playback, int flag);
int sub_14099587c(void* player);
int sub_140992bb4(void* owner, void* output);
int sub_140992d8c(void* owner);
int sub_14099578c(void* player);
std::int64_t sub_1409942c8(int playback);
int sub_14099a2b8(void* player);
int sub_140995900(void* player);
void sub_140995c94(void* player, int flag);
void sub_140995ff4(void* player, void* listener);
void sub_140996018(void* player, void* source);
void sub_140996af8(void* player, int ms);
void sub_140996c24(void* player, float volume);
void sub_1409974a8(void* player);
void sub_14099a350(void* player, int ms);
void sub_14099a330(void* player, int value);
void sub_1409970c0(void* player);
void sub_14099a370(void* player, int ms);
void sub_14099ab58(void* listener);
void sub_14099baa4(void* source);
}

// The retail UCOMISS branch treats an unordered volume as equal to -1.0f
// (no parity check), as in the other DBXV2 float_control(precise, off) units.
#pragma float_control(precise, off, push)
__forceinline void Handle::SetVolume(float volume) {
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
      m_playback{-1, -1},
      m_volume(1.0f),
      m_mute_scale(1.0f),
      m_release_time(500),
      m_attack_time(0),
      m_stop_time(-1),
      m_fade_active(0),
      m_pause_after_fade(0),
      m_fade_in(0),
      m_fade_scale(1.0f),
      m_fade_elapsed(0),
      m_fade_duration(0),
      m_3d_source(nullptr),
      m_3d_listener(nullptr),
      m_unk70(0),
      m_unk74(1.0f),
      m_unk78(-1) {
    if (!keep_playing && m_player != nullptr) {
        ResetFade();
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
        ResetFade();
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

// Both entries implement the same observed operation. The original probably
// used one function; this public/private split belongs to the reconstruction.
void Handle::StopWithReleaseTime(int release_ms) {
    StopWithRelease(release_ms);
}

Handle::~Handle() {
    if (IsPlaying()) {
        if (m_player != nullptr) {
            ResetFade();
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

void Handle::DetachOwner() { m_owner = nullptr; }
void Handle::BeginFadeIn(int duration) {
    m_fade_active = 1;
    m_fade_in = 1;
    m_fade_elapsed = 0;
    m_fade_duration = static_cast<float>(duration);
}
void Handle::BeginFadeOut(int duration) {
    m_fade_active = 1;
    m_fade_in = 0;
    m_fade_elapsed = 0;
    m_fade_duration = static_cast<float>(duration);
}
int Handle::QueryOwner(void* output) {
    if (m_owner != nullptr && output != nullptr) return sub_140992bb4(m_owner, output);
    return -1;
}
int Handle::GetOwnerStatus() {
    if (m_owner == nullptr) return -1;
    return sub_140992d8c(m_owner);
}
void* Handle::GetPlayer() { return m_player; }
int Handle::GetPlayerValue() {
    if (m_player == nullptr) return 0;
    return sub_14099578c(m_player);
}
std::int64_t Handle::GetPlaybackValue() {
    int playback = m_playback.id;
    if (playback < 0) return 0;
    return sub_1409942c8(playback);
}
int Handle::GetStatus() {
    if (m_player == nullptr) return 0;
    return sub_14099587c(m_player);
}
int Handle::IsStopped() { return !IsPlaying(); }
int Handle::GetPlayerParameter() { return sub_14099a2b8(m_player); }
int Handle::IsStatusTwo() {
    return m_player != nullptr && sub_14099587c(m_player) == 2;
}
int Handle::IsPastStatusOne() {
    return m_player != nullptr && sub_14099587c(m_player) != 1;
}
void Handle::SetPaused(int paused, int fade_ms) {
    if (m_player != nullptr) {
        if (fade_ms == 0) {
            if (paused == 0) ResetFade();
            sub_140995c94(m_player, paused);
        } else {
            float duration = static_cast<float>(fade_ms);
            if (paused != 0) {
                m_pause_after_fade = 1;
                m_fade_in = 0;
            } else {
                sub_140995c94(m_player, 0);
                m_fade_in = 1;
            }
            m_fade_duration = duration;
            m_fade_elapsed = 0;
            m_fade_active = 1;
        }
    }
}
#pragma float_control(precise, off, push)
void Handle::SetMuted(int muted) {
    if (m_category == 0) {
        if (muted) m_mute_scale = 0.0f;
        else m_mute_scale = 1.0f;
        SetVolume(m_volume);
    }
}
#pragma float_control(pop)

int Handle::PlayCue(int cue, int attack_ms, int mode, int, int flags) {
    static_assert(sizeof(Handle) == 0x80, "Reviewed Handle extent");
    static_assert(offsetof(Handle, m_player) == 0x18, "Observed player field");
    static_assert(offsetof(Handle, m_owner) == 0x20, "Observed opaque owner field");
    static_assert(offsetof(Handle, m_playback) == 0x28, "Observed cue/playback pair");
    static_assert(offsetof(Handle, m_attack_time) == 0x3c, "Observed attack duration");
    if (m_player == nullptr || m_owner == nullptr || !sub_140992998(m_owner)) {
        return 0;
    }
    SoundSys81F0* system = g_sound_sys_81f0;
    if (sub_140363230(system, m_cue_id)) {
        return 0;
    }
    float category = system->GetCategoryVolume(m_category);
    sub_140996c24(m_player, category * m_volume * m_fade_scale * m_mute_scale);
    if (m_attack_time != attack_ms) {
        sub_14099a350(m_player, attack_ms);
        m_attack_time = attack_ms;
    }
    if (m_playback.low != cue) {
        m_playback.low = cue;
        sub_140996390(m_player, m_owner, cue);
    }
    sub_140996754(m_player, flags);
    int playback = -1;
    switch (mode) {
    case 1:
        StopWithReleaseTime(500);
        // Fall through to the same provider entry as mode 0.
    case 0:
        playback = sub_140996c4c(m_player);
        break;
    case 2:
        playback = sub_140995e14(m_player);
        break;
    }
    m_playback.id = playback;
    if (playback == -1) {
        return 0;
    }
    return 1;
}

int Handle::ResolveAndPlay(void* cue, int priority, int mode, int unused, int flags) {
    if (m_player != nullptr && m_owner != nullptr && cue != nullptr) {
        int id = sub_140992bb4(m_owner, cue);
        if (id != -1) return Menu::sub_1403613f0(this, id, priority, mode, unused, flags);
    }
    return 0;
}
int Handle::PlayWithParameters(int cue, int priority, int release_ms, int temporary_value, int mode, int unused, int flags) {
    if (m_player != nullptr && m_owner != nullptr) {
        sub_14099a370(m_player, release_ms);
        sub_14099a330(m_player, temporary_value);
        int result = Menu::sub_1403613f0(this, cue, priority, mode, unused, flags);
        sub_14099a330(m_player, 0);
        return result;
    }
    return 0;
}
void Handle::ResetFade() {
    if (m_player != nullptr) {
        m_fade_active = 0;
        m_pause_after_fade = 0;
        m_fade_scale = 1.0f;
        float category = g_sound_sys_81f0->GetCategoryVolume(m_category);
        sub_140996c24(m_player, category * m_volume * m_fade_scale * m_mute_scale);
        sub_1409974a8(m_player);
    }
}
void Handle::SetSourceRange(float minimum, float maximum) {
    EnsureSpatialObjects();
    if (m_3d_source != nullptr) {
        sub_14099bd40(m_3d_source, minimum, maximum);
        sub_14099be10(m_3d_source);
    }
}
void Handle::SetListenerTransform(const Eva::EmVector* position, const Eva::EmVector* forward) {
    if (m_player != nullptr) {
        EnsureSpatialObjects();
        if (position != nullptr) {
            AudioVector3 p = {position->x, position->y, position->z};
            sub_14099ae84(m_3d_listener, &p);
        }
        if (forward != nullptr) {
            AudioVector3 f = {forward->x, forward->y, forward->z};
            AudioVector3 up = {0.0f, 1.0f, 0.0f};
            sub_14099ad0c(m_3d_listener, &f, &up);
        }
        sub_14099af1c(m_3d_listener);
    }
}
void Handle::SetSourceTransform(const Eva::EmVector* position, const Eva::EmVector* velocity) {
    if (m_player != nullptr) {
        EnsureSpatialObjects();
        if (position != nullptr) {
            AudioVector3 p = {position->x, position->y, position->z};
            sub_14099bd70(m_3d_source, &p);
        }
        if (velocity != nullptr) {
            AudioVector3 v = {velocity->x, velocity->y, velocity->z};
            sub_14099bcf4(m_3d_source, &v);
        }
        sub_14099be10(m_3d_source);
    }
}
void Handle::SetSpatialEnabled(int enabled) {
    if (m_player != nullptr) {
        if (enabled) {
            sub_1409968fc(m_player, 1);
            EnsureSpatialObjects();
            if (m_3d_source != nullptr) {
                sub_14099bd40(m_3d_source, 0.0f, 100.0f);
                sub_14099be10(m_3d_source);
            }
        } else sub_1409968fc(m_player, 0);
    }
}
void Handle::SetPlayerValue(int group, float value) {
    if (m_player != nullptr) {
        sub_1409961b8(m_player, group, value);
        sub_1409974a8(m_player);
    }
}
void Handle::SetFadeScale(float scale) { m_fade_scale = scale; }
void Handle::SetPlayerMode(int mode) {
    if (m_player != nullptr) {
        if (mode == -1) sub_140995bfc(m_player, -1);
        else if (mode == 0) sub_140995bfc(m_player, -2);
        else sub_140995bfc(m_player, mode);
    }
}
void Handle::SetPlaybackFlag(int flag) {
    if (sub_140994224(m_playback.id) != -1) sub_14099475c(m_playback.id, flag);
}
void Handle::SetTag(int tag) { m_unk78 = tag; }
#pragma float_control(precise, off, push)
void Handle::ApplyVolume(float volume) { SetVolume(volume); }
#pragma float_control(pop)

// The planar cross product keeps the input homogeneous component.
static inline Eva::EmVector planarCross(const Eva::EmVector& a, const Eva::EmVector& b) {
    return Eva::EmVector(-a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y, a.w);
}
#pragma float_control(precise, off, push)
void Handle::UpdateDirectionControl(const Eva::EmVector* position, const Eva::EmVector* origin, const Eva::EmVector* direction) {
    if (m_player != nullptr) {
        Eva::EmVector delta;
        delta.v = _mm_sub_ps(_mm_loadu_ps(&position->x), origin->v);
        float dot = direction->x * delta.x + direction->z * delta.z;
        float length = std::sqrt((delta.x * delta.x + delta.y * delta.y + delta.z * delta.z) *
                                (direction->x * direction->x + direction->z * direction->z));
        float cosine = dot / length;
        if (cosine < -1.0f) cosine = -1.0f;
        else if (cosine > 1.0f) cosine = 1.0f;
        float angle = std::acos(cosine) * (180.0f / 3.1415927f);
        Eva::EmVector cross = planarCross(*direction, delta);
        if (cross.y < 0.0f) angle = -angle;
        SetAisacControl(2, angle * (1.0f / 360.0f) + 0.5f);
    }
}
void Handle::UpdateDistanceControl(const Eva::EmVector* position, const Eva::EmVector* origin, float maximum) {
    Eva::EmVector delta;
    delta.v = _mm_sub_ps(_mm_loadu_ps(&position->x), origin->v);
    float distance = std::sqrt(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
    if (distance > maximum) SetAisacControl(1, 1.0f);
    else SetAisacControl(1, distance / maximum);
}
void Handle::SetAisacControl(int control, float value) {
    if (m_player != nullptr) {
        if (dat_1415681c0 != nullptr && sub_140156360(dat_1415681c0) != 0 && m_category == 1 && value > 0.05f) {
            Log::OutputString("Sound", "[Sound] BankIdSkillVc : over Aisac %f -> 0.05f\n", static_cast<double>(value));
            value = 0.05f;
        }
        sub_14099605c(m_player, control, value);
        sub_1409974a8(m_player);
    }
}
void Handle::UpdateFade() {
    if (m_player != nullptr && m_fade_active != 0) {
        m_fade_elapsed += Common::GetFrameDelta() * 1000.0f;
        if (m_fade_duration == 0.0f) m_fade_duration = 1.0f;
        float fraction = m_fade_elapsed / m_fade_duration;
        if (m_fade_in == 0) {
            m_fade_scale = 1.0f - fraction;
            if (m_fade_scale < 0.0f) {
                m_fade_scale = 0.0f;
                m_fade_active = 0;
                if (m_pause_after_fade != 0) {
                    sub_140995c94(m_player, 1);
                    m_pause_after_fade = 0;
                }
            }
        } else {
            m_fade_scale = fraction;
            if (m_fade_scale > 1.0f) {
                m_fade_scale = 1.0f;
                m_fade_active = 0;
            }
        }
        float category = g_sound_sys_81f0->GetCategoryVolume(m_category);
        sub_140996c24(m_player, category * m_volume * m_fade_scale * m_mute_scale);
        sub_1409974a8(m_player);
    }
}
#pragma float_control(pop)
void Handle::StopImmediately() {
    if (m_player != nullptr) {
        ResetFade();
        if (m_release_time != 0) {
            sub_14099a370(m_player, 0);
            m_release_time = 0;
        }
        int time = sub_140995900(m_player);
        m_stop_time = time;
        if (time >= 0) m_stop_time = time + m_release_time;
        sub_140997344(m_player);
    }
}
void Handle::EnsureSpatialObjects() {
    if (m_player != nullptr) {
        if (m_3d_source == nullptr) {
            int config = 0;
            m_3d_source = sub_14099b5e0(&config, nullptr, 0);
            sub_140996018(m_player, m_3d_source);
        }
        if (m_3d_listener == nullptr) {
            int config = 0;
            m_3d_listener = sub_14099a7c4(&config, nullptr, 0);
            sub_140995ff4(m_player, m_3d_listener);
        }
    }
}

}  // namespace Sound
}  // namespace Game
}  // namespace XG
