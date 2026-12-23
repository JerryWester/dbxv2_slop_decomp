#include "XG/Heap.h"
#include "Game/Menu/DArtMoviePlayer.h"
#include "Game/Common/CmnDemoPlayer.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/JobManager.h"
#include "Game/Common/ScrFade.h"
#include "Job/Functor.h"
#include <cstddef>

namespace XG {
namespace Job {
// Retail expands the helper's destructor here, as in LightContainer.
inline Helper::~Helper() {
    Clear();
}
}  // namespace Job

namespace Game {
int sub_1402ab540(char* destination, std::size_t capacity, const char* format, ...);

namespace Sound {
void StopBankType(int bank_type, int release_ms);  // 0x140364060
}

namespace Menu {

// Views of the object that the demos use. The meaning of the functions is open.
struct DemoSound {
    void sub_140381f70(int index, int release_ms);
};
struct DemoOwner {
    void sub_14037e570(int value);
    void sub_14037e590();
    void sub_140109d60(int value);

    unsigned char m_unknown00[0xb0];
    DemoSound* m_sound_b0;
};
struct DemoService {
    unsigned char m_unknown00[0x18];
    DemoOwner* m_owner18;
};
extern DemoService* g_1415681e0;

namespace {

float g_fade_time = 0.5f;            // seconds
unsigned int g_fade_color = 0xff000000;

__forceinline void StopSound(int release_ms) {
    DemoOwner* owner = g_1415681e0->m_owner18;
    if (owner != nullptr) {
        DemoSound* sound = owner->m_sound_b0;
        if (sound != nullptr) {
            for (int i = 0; i < 3; ++i) {
                sound->sub_140381f70(i, release_ms);
            }
            Sound::StopBankType(1, release_ms);
        }
    }
}

}  // namespace

DArtMoviePlayer::DArtMoviePlayer()
    : m_play60(0), m_is_started64(0), m_stop68(0), m_is_finished6c(0), m_update_job70(nullptr), m_player78(nullptr) {
    SetState(nullptr);
}

DArtMoviePlayer::~DArtMoviePlayer() {
    Release();
}

void DArtMoviePlayer::Release() {
    m_play60 = 0;
    m_is_started64 = 0;
    m_stop68 = 0;
    m_is_finished6c = 0;
    if (m_player78 != nullptr) {
        delete m_player78;
        m_player78 = nullptr;
    }
    Clear();
    m_update_job70 = nullptr;
    m_name80.clear();
    SetState(nullptr);
}

void DArtMoviePlayer::Load(const char* name, int play) {
    Release();
    m_name80 = name;
    m_play60 = play;
    char path[0x40];
    sub_1402ab540(path, sizeof(path), "%s/%s", name, name);
    m_player78 = XG_NEW Common::CmnDemoPlayer();
    m_player78->sub_1402b06c0(path, 3, 0);
    m_update_job70 = RegisterJob(
        reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(0x13)), this,
        &DArtMoviePlayer::Update, nullptr);
    SetState(&DArtMoviePlayer::StateLoad);
}

int DArtMoviePlayer::Play() {
    if (m_player78 != nullptr && m_player78->sub_1401d0e60() && !m_player78->sub_1402b0fc0() && !m_is_started64) {
        m_play60 = 1;
        return 1;
    }
    return 0;
}

void DArtMoviePlayer::Stop() {
    if (m_player78 != nullptr && m_player78->sub_1402b0fc0()) {
        m_stop68 = 1;
    }
}

int DArtMoviePlayer::IsLoaded() {
    return m_player78 != nullptr && m_player78->sub_1401d0e60();
}

int DArtMoviePlayer::IsPlaying() {
    if (m_player78 != nullptr) {
        return m_player78->sub_1402b0fc0();
    }
    return 0;
}

int DArtMoviePlayer::IsFinished() {
    if (m_player78 != nullptr && m_is_started64) {
        return m_player78->sub_1402b0fb0();
    }
    return m_is_finished6c;
}

int DArtMoviePlayer::IsFadeInStart() {
    if (m_player78 != nullptr) {
        Common::ScrFade* fade = Common::ScrFade::GetInstancePtr();
        if (m_player78->sub_1402b0fc0() && fade->GetMode() == 0 && !fade->IsFadeInFinished() &&
            fade->GetAlpha() == 0xff) {
            return 1;
        }
    }
    return 0;
}

int DArtMoviePlayer::IsFadeOutStart() {
    if (m_player78 != nullptr) {
        Common::ScrFade* fade = Common::ScrFade::GetInstancePtr();
        if (m_player78->sub_1402b0fc0() && fade->GetMode() == 1 && !fade->IsFadeOutFinished() &&
            fade->GetAlpha() == 0xff) {
            return 1;
        }
    }
    return 0;
}

void DArtMoviePlayer::Update(Job::HandlePrefix*) {
    SingleBase::Update();
}

void DArtMoviePlayer::StateLoad() {
    if (m_player78->sub_1401d0e60()) {
        SetState(&DArtMoviePlayer::StateWait);
    }
}

void DArtMoviePlayer::StateWait() {
    if (m_play60) {
        DemoOwner* owner = g_1415681e0->m_owner18;
        owner->sub_14037e570(1);
        owner->sub_140109d60(1);
        m_player78->sub_1402b0fd0();
        m_is_started64 = 1;
        SetState(&DArtMoviePlayer::StatePlay);
    }
}

void DArtMoviePlayer::StatePlay() {
    if (m_player78->sub_1402b0fb0()) {
        SetState(&DArtMoviePlayer::StateEnd);
        return;
    }
    if (m_stop68) {
        Common::ScrFade* fade = Common::ScrFade::GetInstancePtr();
        const int is_idle = fade->GetState() == 0;
        DemoOwner* owner = g_1415681e0->m_owner18;
        owner->sub_14037e570(0);
        owner->sub_14037e590();
        StopSound(static_cast<int>(g_fade_time * 1000.0f));
        if (!is_idle && !fade->IsFadeOutFinished()) {
            Common::ScrFade::Color color;
            color.rgba = g_fade_color;
            fade->SetColor(color);
            fade->SetDuration(Common::GetRenderFrameRate() * g_fade_time);
            fade->SetEnable(1);
            fade->StartFadeOut();
        }
        SetState(&DArtMoviePlayer::StateFadeOut);
    }
}

void DArtMoviePlayer::StateFadeOut() {
    if (m_player78->sub_1402b0fb0()) {
        SetState(&DArtMoviePlayer::StateEnd);
    }
}

void DArtMoviePlayer::StateEnd() {
    if (GetPrevCount() == 0) {
        StopSound(0);
        m_player78->sub_1402b0440();
        Release();
        m_is_finished6c = 1;
    }
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
