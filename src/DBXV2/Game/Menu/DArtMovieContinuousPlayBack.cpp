#include "XG/Heap.h"
#include "Game/Menu/DArtMovieContinuousPlayBack.h"
#include "Game/Menu/DArtBookResource.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmRandom.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/ScrFade.h"
#include "Game/Event/DArtBook.h"
#include "Game/Menu/ButtonGuide.h"
#include "Game/Menu/DArtOptionPlaySetting.h"
#include "XG/DateTime.h"
#include "ao/System.h"
#include <algorithm>
#include <utility>

#ifdef GetMessage  // windows.h, through ao/System.h
#undef GetMessage
#endif

namespace XG { namespace Game { namespace Menu {
extern const Common::ScrFade::Color g_1414ba77c;  // opaque black

// Two folded getters of an unknown service; the caller compares the first with
// the second minus one.
extern void* g_1415681c8;
unsigned int sub_1402ff860(void* self);
unsigned int sub_1402ff8c0(void* self);

namespace {

enum { kGuideSetting = 0x1e, kGuideDecide = 0x68, kGuidePlay = 0xe2 };

const wchar_t* const s_texts[] = {
    L"DAB_MOVIE_PLAY_00", L"DAB_MOVIE_PLAY_01", L"DAB_SLIDE_02", L"DAB_MOVIE_PLAY_02",
};
const wchar_t* const s_loop_texts[] = { L"DAB_MOVIE_PLAY_04", L"DAB_MOVIE_PLAY_03" };
const wchar_t* const s_order_texts[] = { L"DAB_MOVIE_PLAY_05", L"DAB_MOVIE_PLAY_07", L"DAB_MOVIE_PLAY_06" };

struct MovieRandom {
    Eva::EmRandom& random;
    unsigned int operator()(unsigned int count) const {
        return static_cast<unsigned int>(random.GetFlt() * count);
    }
};

}  // namespace

DArtMovieContinuousPlayBack::DArtMovieContinuousPlayBack(DArtMoviePlaySetting* setting)
    : OggyBase(1, 10), m_play_setting230(setting), m_fade_out_time238(1.5f), m_fade_in_time23c(1.5f),
      m_sound_fade_time240(1.5f), m_guide_first_time244(4.0f), m_guide_time248(6.0f), m_index268(-1),
      m_guide_elapsed26c(0.0f), m_setting270(nullptr), m_guide278(nullptr) {
    ClearStateFlags();
    SetState(nullptr);
}

DArtMovieContinuousPlayBack::~DArtMovieContinuousPlayBack() {
    if (m_setting270 != nullptr) {
        delete m_setting270;
        m_setting270 = nullptr;
    }
    if (m_guide278 != nullptr) {
        delete m_guide278;
        m_guide278 = nullptr;
    }
    SetState(nullptr);
}

void DArtMovieContinuousPlayBack::vf11(Eva::EmDrawContext* context) {
    if (m_setting270 != nullptr) m_setting270->vf11(context);
    if (HasStateMask(kActive) && m_guide278 != nullptr && !HasStateMask(kGuideHidden)) {
        Common::ScrFade* fade = Common::ScrFade::GetInstancePtr();
        Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
        device->PushPriority();
        device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
        device->SetPrioritySubScene(0x3f);
        device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0xd));
        device->SetPriorityUser(fade->GetPriorityUser() + 1);
        device->ApplyPriority();
        m_guide278->vf11(context);
        device->PopPriority();
    }
}

void DArtMovieContinuousPlayBack::ClearGuide() {
    if (HasStateMask(kActive)) {
        m_guide278->SetGuide(0, 0, 0);
    }
}

void DArtMovieContinuousPlayBack::Close() {
    ao::System::GetInstance()->EndDisableCapture();
    SetState(nullptr);
    m_guide278->SetGuide(0, 0, 0);
    SetStateMask(kActive, 0);
    SetStateMask(kStopping, 0);
}

void DArtMovieContinuousPlayBack::HideGuide() {
    if (HasStateMask(kActive) && !HasStateMask(kStopping) && !HasStateMask(kGuideHidden)) {
        SetStateMask(kGuideFirst, 0);
        sub_1404cc470(kGuideHidden, 1);
    }
}

void DArtMovieContinuousPlayBack::vf12() {
    if (m_setting270 != nullptr) {
        delete m_setting270;
        m_setting270 = nullptr;
    }
    if (m_guide278 != nullptr) {
        delete m_guide278;
        m_guide278 = nullptr;
    }
}

void DArtMovieContinuousPlayBack::ShowGuide() {
    if (HasStateMask(kActive) && !HasStateMask(kStopping)) {
        m_guide_elapsed26c = 0.0f;
        if (HasStateMask(kGuideHidden)) {
            sub_1404cc470(kGuideHidden, 0);
        }
    }
}

int DArtMovieContinuousPlayBack::GetMovie() const {
    if (m_movies250.size() <= m_index268) {
        return -1;
    }
    return m_movies250[m_index268];
}

int DArtMovieContinuousPlayBack::Next() {
    if (HasStateMask(kStopping)) {
        return -1;
    }
    ++m_index268;
    if (m_movies250.size() <= m_index268) {
        if (!m_play_setting230->is_looped) {
            return -1;
        }
        m_index268 = 0;
        if (m_play_setting230->order == DArtMoviePlaySetting::kShuffled) {
            Shuffle();
        }
    }
    return m_movies250[m_index268];
}

int DArtMovieContinuousPlayBack::CreateSetting() {
    if (m_setting270 == nullptr) return 0;
    DArtBookResource* resource = DArtBookResource::GetInstancePtr();
    if (resource == nullptr) return 0;
    const Common::Message::File* message = resource->GetMessage(DArtBookResource::kMessageArtBook);
    if (message == nullptr) return 0;

    m_setting270->SetHeader(message->ResolveTextW(s_texts[0], 0));
    m_setting270->SetOKButton(message->ResolveTextW(s_texts[3], 0));
    {
        const wchar_t* title = message->ResolveTextW(s_texts[1], 0);
        std::vector<const wchar_t*> items;
        const wchar_t* const* text = s_loop_texts;
        for (int i = 0; i < 2; ++i, ++text) items.push_back(message->ResolveTextW(*text, 0));
        m_setting270->AddSetting(title, &m_play_setting230->is_looped, 2, items);
    }
    {
        const wchar_t* title = message->ResolveTextW(s_texts[2], 0);
        std::vector<const wchar_t*> items;
        const wchar_t* const* text = s_order_texts;
        for (int i = 0; i < 3; ++i, ++text) items.push_back(message->ResolveTextW(*text, 0));
        m_setting270->AddSetting(title, &m_play_setting230->order, 3, items);
    }
    return 1;
}

int DArtMovieContinuousPlayBack::FinishFade() {
    if (HasStateMask(kFading)) {
        Common::ScrFade* fade = Common::ScrFade::GetInstancePtr();
        if (fade != nullptr && (fade->IsFadeOutFinished() || fade->IsFadeInFinished())) {
            fade->SetSubScene(0x2b);
            SetStateMask(kFading, 0);
            return 1;
        }
    }
    return 0;
}

int DArtMovieContinuousPlayBack::IsFading() {
    return HasStateMask(kFading);
}

int DArtMovieContinuousPlayBack::IsLastMovie() {
    if (!HasStateMask(kActive)) {
        return 0;
    }
    const int is_looped = m_play_setting230->is_looped;
    const int is_stopping = HasStateMask(kStopping);
    if (!is_looped) {
        return is_stopping || m_movies250.size() - 1 == m_index268;
    }
    return is_stopping;
}

int DArtMovieContinuousPlayBack::vf07() {
    if (m_guide278 != nullptr && !m_guide278->vf07()) {
        return 0;
    }
    if (!OggyBase::vf07()) {
        return 0;
    }
    return 1;
}

int DArtMovieContinuousPlayBack::IsEndReached() {
    if (HasStateMask(kStopping)) {
        return 1;
    }
    if (m_play_setting230->is_looped == 1) {
        return 0;
    }
    return m_movies250.size() < m_index268 + 1;
}

int DArtMovieContinuousPlayBack::IsActive() {
    return HasStateMask(kActive);
}

void DArtMovieContinuousPlayBack::OnMovieEnd() {
    if (HasStateMask(kActive)) {
        const int is_looped = m_play_setting230->is_looped;
        const int is_stopping = HasStateMask(kStopping);
        if (is_looped ? is_stopping : (is_stopping || m_movies250.size() - 1 == m_index268)) {
            SetState(&DArtMovieContinuousPlayBack::StateEnd);
        }
    }
}

void DArtMovieContinuousPlayBack::OnMovieLoad() {
    SetStateMask(kMovieStarted, 0);
    SetState(&DArtMovieContinuousPlayBack::StateWaitLoad);
}

void DArtMovieContinuousPlayBack::OnMovieStart() {
    if (!HasStateMask(kMovieStarted)) {
        if (!HasStateMask(kGuideStarted)) {
            SetStateMask(kGuideStarted, 1);
            m_guide278->SetGuide(kGuidePlay, 0, 0);
            ShowGuide();
        }
        if (!HasStateMask(kGuideHidden)) {
            ShowGuide();
        }
        SetStateMask(kMovieStarted, 1);
    }
}

void DArtMovieContinuousPlayBack::StateWaitLoad() {
    State next;
    if (!IsEndReached()) {
        void* service = g_1415681c8;
        const unsigned int index = sub_1402ff860(service);
        if (sub_1402ff8c0(service) - 1 > index) {
            return;
        }
        if (IsEndReached()) {
            next = &DArtMovieContinuousPlayBack::StateEnd;
        } else {
            next = &DArtMovieContinuousPlayBack::StatePlay;
        }
    } else {
        next = &DArtMovieContinuousPlayBack::StatePlay;
    }
    SetState(next);
}

void DArtMovieContinuousPlayBack::StateEnd() {
    if (GetPrevCount() == 0) {
        SetStateMask(kEnding, 1);
    }
    if (Common::ScrFade* fade = Common::ScrFade::GetInstancePtr()) {
        if (fade->IsFadeOutFinished() && IsEndReached()) {
            Close();
        }
        if (static_cast<unsigned int>(GetPrevCount()) == Common::GetRenderFrameRate() * 15.0f) {
            Close();
        }
    }
}

void DArtMovieContinuousPlayBack::StatePlay() {
    if (IsEndReached()) {
        SetState(&DArtMovieContinuousPlayBack::StateEnd);
    }
}

void DArtMovieContinuousPlayBack::StateSettingStart() {
    if (m_setting270 != nullptr) {
        if (GetPrevCount() == 0) {
            if (!CreateSetting()) {
                if (m_setting270 != nullptr) {
                    delete m_setting270;
                    m_setting270 = nullptr;
                }
                Finish();
                return;
            }
            m_setting270->Start();
            m_setting270->SetDecideGuide(kGuideDecide);
            m_setting270->SetSettingGuide(kGuideSetting);
        }
        if (m_setting270->IsStarted()) {
            SetState(&DArtMovieContinuousPlayBack::StateSetting);
        }
    }
}

void DArtMovieContinuousPlayBack::StateSetting() {
    if (m_setting270 != nullptr && m_setting270->IsSuspended()) {
        SetMenuFlagMask(4, m_setting270->GetMenuFlag2());
        SetMenuFlagMask(1, 1);
        if (m_setting270 != nullptr) {
            delete m_setting270;
            m_setting270 = nullptr;
        }
        Finish();
    }
}

int DArtMovieContinuousPlayBack::Stop() {
    if (HasStateMask(kActive) && !HasStateMask(kGuideHidden) && !HasStateMask(kStopping) && !HasStateMask(kEnding)) {
        m_guide278->SetGuide(0, 0, 0);
        SetStateMask(kStopping, 1);
        return 1;
    }
    return 0;
}

void DArtMovieContinuousPlayBack::RequestFade(int is_out) {
    SetStateMask(kFadeOutRequest, is_out);
    SetStateMask(kFadeInRequest, !is_out);
}

void DArtMovieContinuousPlayBack::Shuffle() {
    if (m_movies250.size() > 1) {
        Eva::EmRandom random;
        DateTime date;
        _FILETIME time;
        GetTickTimeLocal(time);
        ConvertDateTime(time, date);
        random.SetSeed((date.millisecond << 16) | date.second);
        std::random_shuffle(m_movies250.begin(), m_movies250.end(), MovieRandom{random});
    }
}

void DArtMovieContinuousPlayBack::CreateGuide() {
    m_guide278 = XG_NEW ButtonGuide;
    m_guide278->SetGuide(0, 0, 0);
}

int DArtMovieContinuousPlayBack::Start(const std::vector<int>& movies) {
    if (movies.empty()) {
        return -1;
    }
    SetStateMask(kActive, 1);
    SetStateMask(kStopping, 0);
    SetStateMask(kGuideHidden, 1);
    SetStateMask(kUnknown40, 0);
    SetStateMask(kUnknown80, 1);
    SetStateMask(kGuideStarted, 0);
    SetStateMask(kGuideFirst, 1);
    SetStateMask(kMovieStarted, 0);
    SetStateMask(kEnding, 0);
    m_index268 = 0;
    m_guide_elapsed26c = 0.0f;
    MenuDArtSound::GetInstancePtr()->sub_1404dbd50(0);
    ao::System::GetInstance()->BeginDisableCapture();
    m_guide278->SetGuide(0, 0, 0);
    m_movies250 = std::vector<int>(movies.begin(), movies.end());
    const int order = m_play_setting230->order;
    if (order != DArtMoviePlaySetting::kInOrder) {
        if (order == DArtMoviePlaySetting::kReversed) {
            std::reverse(m_movies250.begin(), m_movies250.end());
        } else if (order == DArtMoviePlaySetting::kShuffled) {
            Shuffle();
        }
    }
    SetState(&DArtMovieContinuousPlayBack::StatePlay);
    return m_movies250[m_index268];
}

void DArtMovieContinuousPlayBack::OpenSetting(DArtOptionUI* option) {
    SetMenuFlagMask(4, 0);
    SetMenuFlagMask(2, 0);
    if (m_setting270 != nullptr) {
        delete m_setting270;
        m_setting270 = nullptr;
    }
    m_setting270 = XG_NEW DArtOptionPlaySetting(option);
    SetState(&DArtMovieContinuousPlayBack::StateSettingStart);
}

void DArtMovieContinuousPlayBack::ToggleGuide() {
    if (HasStateMask(kGuideHidden)) {
        ShowGuide();
    } else {
        HideGuide();
    }
}

void DArtMovieContinuousPlayBack::vf09(float elapsed) {
    if (m_setting270 != nullptr) m_setting270->vf09(elapsed);
    if (m_guide278 != nullptr) m_guide278->vf09(elapsed);
    if (HasStateMask(kFadeOutRequest) || HasStateMask(kFadeInRequest)) {
        Common::ScrFade* fade = Common::ScrFade::GetInstancePtr();
        if (fade != nullptr) {
            const int is_out = HasStateMask(kFadeOutRequest);
            if (!HasStateMask(kActive)) {
                const int is_fading = HasStateMask(kFading);
                if ((is_out && !is_fading) || (!is_out && !is_fading && fade->IsFadeOutFinished())) {
                    fade->SetSubScene(0x32);
                    Common::ScrFade::Color color = g_1414ba77c;
                    fade->SetColor(color);
                    fade->SetEnable(1);
                    const float rate = Common::GetRenderFrameRate();
                    if (is_out) {
                        fade->SetDuration(rate * m_fade_out_time238);
                        MenuDArtSound::GetInstancePtr()->sub_1404dbd50(static_cast<int>(m_sound_fade_time240 * 1000.0f));
                        fade->StartFadeOut();
                    } else {
                        fade->SetDuration(rate * m_fade_in_time23c);
                        fade->StartFadeIn();
                    }
                    SetStateMask(kFadeOutRequest, 0);
                    SetStateMask(kFadeInRequest, 0);
                    SetStateMask(kFading, 1);
                }
            }
        }
    }
    Update();
    if (HasStateMask(kActive)) {
        if (HasStateMask(kGuideStarted)) {
            m_guide_elapsed26c += elapsed;
            const float limit = HasStateMask(kGuideFirst) ? m_guide_first_time244 : m_guide_time248;
            if (limit <= m_guide_elapsed26c) {
                HideGuide();
            }
        }
        Common::ScrFade* fade = Common::ScrFade::GetInstancePtr();
        if (fade->GetAlpha() == 0xff) {
            Common::ScrFade::Color color = g_1414ba77c;
            fade->SetColor(color);
        }
    }
}
}}}  // namespace XG::Game::Menu
