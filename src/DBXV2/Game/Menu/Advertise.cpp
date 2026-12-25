#include "XG/Heap.h"
#include "Game/Menu/Advertise.h"
#include "Afx/IFramework.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmDrawUtil.h"
#include "Eva/EmTextureContainer.h"
#include "Eva/IEmSpriteContainer.h"
#include "Game/Common/JobManager.h"
#include "Game/Common/KeyboardSystem.h"
#include "Game/Common/Pad/CSystem.h"
#include "Game/Sprite/Sprite.h"
#include "Game/Sprite/System.h"
#include "Job/Functor.h"
#include <string>
#include <windows.h>

namespace std {
extern template void basic_string<char>::reserve(size_type);  // 0x1402aec60
}

namespace XG { namespace Game { namespace Menu {
const char* sub_1402b9af0();  // GUESS: the suffix of the files for the region
int sub_1402b9ad0();          // GUESS: the region, 0 for Japan
int sub_1402b9920();          // GUESS: the language

// GUESS: all names.
struct AdvertiseLogo {
    const char* m_name;
    int m_node;
    float m_show_time;
    float m_fade_in_time;
    float m_fade_out_time;
    int m_can_skip;
    float m_skip_after;  // negative: at any time
    unsigned int m_fade_in_color;
    unsigned int m_fade_out_color;
};
static_assert(sizeof(AdvertiseLogo) == 0x28, "stride of the table");

namespace {
inline float Abs(float value) {
    *reinterpret_cast<unsigned int*>(&value) &= 0x7fffffff;
    return value;
}
}  // namespace

extern const AdvertiseLogo dat_1414baa30[8];

void AdvertiseTimer::Stop() {
    QueryPerformanceCounter(reinterpret_cast<LARGE_INTEGER*>(&m_end));
    m_ticks = m_end - m_start;
    LARGE_INTEGER frequency;
    QueryPerformanceFrequency(&frequency);
    m_milliseconds = static_cast<float>(static_cast<double>(m_ticks) / static_cast<double>(frequency.QuadPart)) * 1000.0f;
}

inline void AdvertiseTimer::Start() {
    QueryPerformanceCounter(reinterpret_cast<LARGE_INTEGER*>(&m_start));
}

inline float AdvertiseTimer::GetMilliseconds() const {
    const unsigned int ticks = static_cast<unsigned int>(m_ticks);
    LARGE_INTEGER frequency;
    QueryPerformanceFrequency(&frequency);
    return static_cast<float>(static_cast<double>(ticks) / static_cast<double>(frequency.QuadPart)) * 1000.0f;
}

Advertise::Advertise()
    : m_logo18(kLogoNone), m_state1c(kStateStart), m_files20(2), m_sprite40(nullptr), m_sprites48(nullptr),
      m_textures50(nullptr), m_show_time58(0.0f), m_remaining5c(0.0f), m_elapsed60(0.0f), m_duration64(0.0f),
      m_rate68(0.0f), m_is_fade_drawn_b0(0), m_fade_color_b4(0) {
    m_is_skipped90[0] = 0;
    m_is_skipped90[1] = 0;
    m_is_skipped90[2] = 0;
    m_is_skipped90[3] = 0;
    m_is_skipped90[4] = 0;
    m_is_skipped90[5] = 0;
    m_is_skipped90[6] = 0;
    m_is_skipped90[7] = 0;
    std::string path("data/ui/sprite/", 15);
    path += "ADVERTISE";
    std::string textures;
    std::string sprites;
    textures = path + "_" + sub_1402b9af0() + ".emb";
    sprites = path + ".ems";
    Battle::SetCharacterFile(&m_files20, 0, textures.c_str(), 1, 0x80);
    Battle::SetCharacterFile(&m_files20, 1, sprites.c_str(), 1, 0x80);
    Battle::RequestCharacterFiles(&m_files20);
    RegisterJobImpl(reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(2)), this,
                    &Advertise::LoadJob, nullptr);
    m_fade_color_b4.value = 0xff000000;
    m_timer70.Start();
    m_timer70.Stop();
    m_timer70.Start();
}

Advertise::~Advertise() {
    if (m_sprite40 != nullptr) {
        delete m_sprite40;
        m_sprite40 = nullptr;
    }
    if (m_sprites48 != nullptr) {
        m_sprites48->Uninstantiate();
        m_sprites48 = nullptr;
    }
    if (m_textures50 != nullptr) {
        m_textures50->Uninstantiate();
        m_textures50 = nullptr;
    }
    m_is_fade_drawn_b0 = 0;
    Battle::ReleaseCharacterFiles(&m_files20);
}

void Advertise::Release() {
    m_logo18 = kLogoFinished;
    m_remaining5c = 0.0f;
    m_elapsed60 = 0.0f;
    m_rate68 = 0.0f;
    m_is_fade_drawn_b0 = 0;
    m_timer70.Stop();
}

void Advertise::Draw(Eva::EmDrawContext* context) {
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    context->GetShaderContext();
    device->SetCullMode(static_cast<Eva::EmCullMode>(0));
    if (m_logo18 != kLogoNone && m_logo18 < kLogoCount && m_state1c != kStateStart) {
        m_sprite40->DrawSimple(dat_1414baa30[m_logo18].m_node, -1.0f, nullptr, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f,
                               nullptr, -1.0f, -1.0f, -1.0f, nullptr, 0);
        Sprite::System::DrawQueued(context);
    }
    if (m_is_fade_drawn_b0) {
        Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
        Eva::EmDrawContext* fade_context = draw->GetContext(0);
        Eva::EmGeDeviceContext* fade_device = draw->GetGeDeviceContext(0);
        fade_device->PushPriority();
        fade_device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
        fade_device->SetPrioritySubScene(0x2b);
        fade_device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0xd));
        fade_device->SetPriorityUser(0);
        fade_device->ApplyPriority();
        fade_device->SetZBufferState(1, 1);
        fade_device->SetZTestFunc(static_cast<Eva::EmCmpType>(8));
        fade_device->SetAlphaTestState(1);
        fade_device->SetAlphaTestFunc(static_cast<Eva::EmCmpType>(8), 0);
        fade_device->SetCullMode(static_cast<Eva::EmCullMode>(0));
        GE::Blend blend;
        blend.value = 0x06250625;
        fade_device->SetBlendState(0, blend);
        Afx::ScreenInfo info = *Afx::IFramework::GetInstance()->DoGetScreenInfo(0);
        Eva::EmViewportRange viewport;
        viewport.x = 0;
        viewport.y = 0;
        viewport.width = 0;
        viewport.height = 0;
        viewport.min_z = 0.0f;
        viewport.max_z = 0.0f;
        fade_device->GetViewport(viewport);
        viewport.x = info.viewport_x;
        viewport.y = info.viewport_y;
        viewport.width = info.viewport_width;
        viewport.height = info.viewport_height;
        fade_device->SetViewport(viewport);
        Eva::EmDrawUtil::DrawFullScreenRect2D(fade_context, m_fade_color_b4.value, 0.0f);
        fade_device->PopPriority();
    }
    device->SetCullMode(static_cast<Eva::EmCullMode>(2));
}

int Advertise::IsFinished() {
    return m_logo18 == kLogoFinished;
}

void Advertise::Update() {
    if (m_logo18 == kLogoFinished) return;
    if (m_sprite40 != nullptr) m_sprite40->UpdateFrame();
    float alpha = 0.0f;
    switch (m_state1c) {
        case kStateStart:
        case kStateShow:
            break;
        case kStateFadeOut:
            alpha = 1.0f;
        default: {
            m_fade_color_b4.SetA(Abs(alpha - m_rate68));
            break;
        }
    }
    UpdateLogo();
    if (m_logo18 == kLogoCount) m_logo18 = kLogoFinished;
}

void Advertise::LoadJob(Job::HandlePrefix* job) {
    if (!Battle::AreCharacterFilesReady(&m_files20)) return;
    if (m_textures50 == nullptr) {
        m_textures50 = Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, static_cast<void*>(nullptr));
        m_textures50->Create(Battle::GetLoadedCharacterFile(&m_files20, 0), 3, 0);
        Battle::ResetCharacterFile(&m_files20, 0);
    }
    if (m_sprites48 == nullptr) {
        const void* sprites = Battle::GetLoadedCharacterFile(&m_files20, 1);
        m_sprites48 = Eva::IEmSpriteContainer::Instantiate(
            nullptr, -1, nullptr, static_cast<const Eva::EMS_HEADER*>(sprites), m_textures50);
    }
    m_sprite40 = XG_NEW Sprite::Sprite();
    m_sprite40->Bind(m_sprites48, m_textures50);
    m_sprite40->SetVisible(1);
    ++m_logo18;
    switch (sub_1402b9ad0()) {
        case 0:
            m_is_skipped90[0] = 1;
            m_logo18 = 1;
            break;
        case 2:
        case 3:
            m_is_skipped90[0] = 1;
        case 1:
            m_is_skipped90[1] = 1;
            m_logo18 = 2;
            break;
    }
    if (sub_1402b9920() == 0) {
        m_is_skipped90[1] = 0;
        m_logo18 = 1;
    }
    Job::HandlePrefix* handle = job;
    handle->Detach();
    m_jobs.remove(handle);
}

void Advertise::SelectNext() {
    ++m_logo18;
    while (m_logo18 != kLogoCount) {
        if (!m_is_skipped90[m_logo18]) return;
        ++m_logo18;
    }
}

void Advertise::StartTimer(float duration) {
    m_remaining5c = duration;
    m_duration64 = duration;
    m_elapsed60 = 0.0f;
    m_timer70.Stop();
    m_timer70.Start();
}

void Advertise::UpdateLogo() {
    if (m_logo18 == kLogoNone || m_logo18 == kLogoCount || m_logo18 == kLogoFinished) return;
    switch (m_state1c) {
        case kStateStart:
            m_show_time58 = 0.0f;
            m_show_time58 = dat_1414baa30[m_logo18].m_show_time;
            StartTimer(dat_1414baa30[m_logo18].m_fade_in_time);
            m_fade_color_b4.value = dat_1414baa30[m_logo18].m_fade_in_color | 0xff000000;
            m_is_fade_drawn_b0 = 1;
            ++m_state1c;
            break;
        case kStateFadeIn:
            if (m_remaining5c <= 0.0f) {
                StartTimer(dat_1414baa30[m_logo18].m_show_time);
                m_fade_color_b4.SetA(0.0f);
                ++m_state1c;
            }
            break;
        case kStateShow:
            if (m_remaining5c <= 0.0f) {
                StartTimer(dat_1414baa30[m_logo18].m_fade_out_time);
                m_fade_color_b4.value = dat_1414baa30[m_logo18].m_fade_out_color & 0x00ffffff;
                ++m_state1c;
            }
            break;
        case kStateFadeOut:
            if (m_remaining5c <= 0.0f) {
                SelectNext();
                if (m_logo18 == kLogoCount) return;
                m_show_time58 = dat_1414baa30[m_logo18].m_show_time;
                StartTimer(dat_1414baa30[m_logo18].m_fade_in_time);
                m_fade_color_b4.value = dat_1414baa30[m_logo18].m_fade_in_color | 0xff000000;
                m_state1c = kStateFadeIn;
            }
            break;
    }

    m_timer70.Stop();
    m_remaining5c -= m_timer70.GetMilliseconds() * 0.001f;
    m_elapsed60 = m_duration64 - m_remaining5c;
    if (m_remaining5c <= 0.0f) {
        m_remaining5c = 0.0f;
    } else if (m_remaining5c > 0.0001f) {
        m_rate68 = m_remaining5c / m_duration64;
    } else {
        m_rate68 = 0.0f;
    }
    m_timer70.Start();

    const float skip_after = dat_1414baa30[m_logo18].m_skip_after;
    if (m_state1c != kStateFadeOut && !dat_1414baa30[m_logo18].m_can_skip) return;
    if (skip_after >= 0.0f && m_state1c == kStateShow && skip_after > m_elapsed60) return;
    if (Common::Pad::FindPadPressed(Common::Pad::CSystem::GetInstancePtr()->GetDecideButton()) < 0 &&
        Common::Pad::FindPadPressed(0x800000) < 0 &&
        Common::Keyboard::GetPadOfPressed(Common::Keyboard::CSystem::GetInstancePtr()->GetDecideKey()) < 0 &&
        Common::Keyboard::GetPadOfPressed(0x39) < 0) {
        return;
    }
    if (m_state1c != kStateFadeIn) {
        SelectNext();
        if (m_logo18 == kLogoCount) return;
    }
    if (m_logo18 == kLogoCount) return;
    m_show_time58 = dat_1414baa30[m_logo18].m_show_time;
    m_state1c = kStateShow;
    m_fade_color_b4.SetA(0.0f);
    StartTimer(dat_1414baa30[m_logo18].m_show_time);
}
}}}  // namespace XG::Game::Menu
