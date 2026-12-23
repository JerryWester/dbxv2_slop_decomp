#include "XG/Heap.h"
#include "Game/Menu/DArtIllustSlideshow.h"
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
extern const Common::ScrFade::Color g_1414ba778;  // opaque black

void sub_1402c7560(OggyBase* self, int index, int value);  // adds a draw job
void sub_14066d850(OggyBase* self, int value);

namespace {

enum { kGuideSettingDecide = 0xdf, kGuidePlay = 0xe2, kGuideSetting = 0xe8 };

const wchar_t* const s_texts[] = {
    L"DAB_SLIDE_00", L"DAB_SLIDE_01", L"DAB_SLIDE_02", L"DAB_SLIDE_03", L"DAB_SLIDE_04",
};
const wchar_t* const s_play_time_texts[] = {
    L"DAB_SLIDE_05", L"DAB_SLIDE_06", L"DAB_SLIDE_07", L"DAB_SLIDE_08", L"DAB_SLIDE_14",
};
const wchar_t* const s_order_texts[] = { L"DAB_SLIDE_09", L"DAB_SLIDE_15", L"DAB_SLIDE_10" };
const wchar_t* const s_interval_texts[] = { L"DAB_SLIDE_11", L"DAB_SLIDE_12", L"DAB_SLIDE_13" };

float s_frame_time = 0.0f;  // seconds, of the last frame while it is active

struct PictureRandom {
    Eva::EmRandom& random;
    unsigned int operator()(unsigned int count) const {
        return static_cast<unsigned int>(random.GetFlt() * count);
    }
};

}  // namespace

DArtIllustSlideshow::DArtIllustSlideshow(DArtIllustPlaySetting* setting)
    : OggyBase(0, 10), m_play_setting230(setting), m_play_times238(PlayTimes{{-1.0f, 5.0f, 10.0f, 30.0f, -1.0f}}),
      m_intervals24c(Intervals{{5.0f, 10.0f, 15.0f}}), m_picture_fade_out_time258(1.0f),
      m_picture_fade_in_time25c(1.0f), m_fade_out_time260(1.5f), m_fade_in_time264(1.5f),
      m_sound_fade_time268(1.5f), m_guide_first_time26c(4.0f), m_guide_time270(6.0f), m_index290(-1),
      m_elapsed294(0.0f), m_picture_elapsed298(0.0f), m_guide_elapsed29c(0.0f), m_setting2a0(nullptr),
      m_guide2a8(nullptr), m_guide_id2b0(0) {
    ClearStateFlags();
    SetState(nullptr);
}

DArtIllustSlideshow::~DArtIllustSlideshow() {
    if (m_setting2a0 != nullptr) {
        delete m_setting2a0;
        m_setting2a0 = nullptr;
    }
    if (m_guide2a8 != nullptr) {
        delete m_guide2a8;
        m_guide2a8 = nullptr;
    }
    SetState(nullptr);
}

inline void DArtIllustSlideshow::ChangeGuide(int guide) {
    if (m_guide2a8 != nullptr) {
        m_guide2a8->SetGuide(guide, 0, 0);
        m_guide_id2b0 = guide;
    }
}

inline int DArtIllustSlideshow::IsLastPicture() const {
    const unsigned int play_time = m_play_setting230->play_time;
    if (play_time == DArtIllustPlaySetting::kOnce) {
        return m_pictures278.size() <= m_index290 + 1;
    }
    if (play_time == DArtIllustPlaySetting::kEndless) {
        return 0;
    }
    return m_play_times238.minutes[play_time] * 60.0f <= m_elapsed294;
}

inline void DArtIllustSlideshow::Close() {
    ao::System::GetInstance()->EndDisableCapture();
    SetState(nullptr);
    ChangeGuide(0);
    m_guide2a8->ClearJob1();
    SetStateMask(kActive, 0);
    SetStateMask(kStopping, 0);
    SetStateMask(kEnding, 0);
}

int DArtIllustSlideshow::IsNextRequested() {
    return HasStateMask(kNextRequest);
}

int DArtIllustSlideshow::IsGuideShown() {
    return !HasStateMask(kGuideHidden) && HasStateMask(kGuideReady);
}

int DArtIllustSlideshow::HasStarted() {
    return HasStateMask(kStarted);
}

void DArtIllustSlideshow::vf11(Eva::EmDrawContext* context) {
    if (m_setting2a0 != nullptr) m_setting2a0->vf11(context);
    HasStateMask(kActive);  // the result is not used
}

void DArtIllustSlideshow::HideGuide() {
    if (HasStateMask(kActive) && !HasStateMask(kStopping) && !HasStateMask(kGuideHidden)) {
        m_guide2a8->ClearJob1();
        SetStateMask(kGuideFirst, 0);
        SetGuideState(kGuideHidden, 1);
    }
}

void DArtIllustSlideshow::vf12() {
    if (m_setting2a0 != nullptr) {
        delete m_setting2a0;
        m_setting2a0 = nullptr;
    }
    if (m_guide2a8 != nullptr) {
        delete m_guide2a8;
        m_guide2a8 = nullptr;
    }
}

void DArtIllustSlideshow::ShowGuide() {
    if (HasStateMask(kActive) && !HasStateMask(kStopping)) {
        m_guide_elapsed29c = 0.0f;
        if (HasStateMask(kGuideHidden)) {
            if (m_guide2a8 != nullptr) sub_1402c7560(m_guide2a8, 0x17, 0xfffff);
            SetGuideState(kGuideHidden, 0);
        }
    }
}

int DArtIllustSlideshow::GetPicture() const {
    if (m_pictures278.size() <= m_index290) {
        return -1;
    }
    return m_pictures278[m_index290];
}

int DArtIllustSlideshow::Next() {
    ++m_index290;
    SetStateMask(kNextRequest, 0);
    if (m_pictures278.size() <= m_index290) {
        if (m_play_setting230->play_time == DArtIllustPlaySetting::kOnce) {
            return -1;
        }
        m_index290 = 0;
        if (m_play_setting230->order == DArtIllustPlaySetting::kShuffled) {
            Shuffle();
        }
    }
    return m_pictures278[m_index290];
}

int DArtIllustSlideshow::CreateSetting() {
    if (m_setting2a0 == nullptr) return 0;
    DArtBookResource* resource = DArtBookResource::GetInstancePtr();
    if (resource == nullptr) return 0;
    const Common::Message::File* message = resource->GetMessage(DArtBookResource::kMessageArtBook);
    if (message == nullptr) return 0;

    m_setting2a0->SetHeader(message->ResolveTextW(s_texts[0], 0));
    m_setting2a0->SetOKButton(message->ResolveTextW(s_texts[4], 0));
    {
        const wchar_t* title = message->ResolveTextW(s_texts[1], 0);
        std::vector<const wchar_t*> items;
        const wchar_t* const* text = s_play_time_texts;
        for (int i = 0; i < 5; ++i, ++text) items.push_back(message->ResolveTextW(*text, 0));
        m_setting2a0->AddSetting(title, &m_play_setting230->play_time, 5, items);
    }
    {
        const wchar_t* title = message->ResolveTextW(s_texts[2], 0);
        std::vector<const wchar_t*> items;
        const wchar_t* const* text = s_order_texts;
        for (int i = 0; i < 3; ++i, ++text) items.push_back(message->ResolveTextW(*text, 0));
        m_setting2a0->AddSetting(title, &m_play_setting230->order, 3, items);
    }
    {
        const wchar_t* title = message->ResolveTextW(s_texts[3], 0);
        std::vector<const wchar_t*> items;
        const wchar_t* const* text = s_interval_texts;
        for (int i = 0; i < 3; ++i, ++text) items.push_back(message->ResolveTextW(*text, 0));
        m_setting2a0->AddSetting(title, &m_play_setting230->interval, 3, items);
    }
    return 1;
}

int DArtIllustSlideshow::TakeEndNotice() {
    if (!HasStateMask(kEnding)) {
        return 0;
    }
    const int is_noticed = HasStateMask(kEndNotice);
    SetStateMask(kEndNotice, 0);
    return is_noticed;
}

int DArtIllustSlideshow::IsEnding() {
    return HasStateMask(kEnding);
}

int DArtIllustSlideshow::FinishFade() {
    if (HasStateMask(kFading)) {
        Common::ScrFade* fade = Common::ScrFade::GetInstancePtr();
        if (fade != nullptr && (fade->IsFadeOutFinished() || fade->IsFadeInFinished())) {
            SetStateMask(kFading, 0);
            return 1;
        }
    }
    return 0;
}

int DArtIllustSlideshow::vf07() {
    if (!OggyBase::vf07()) {
        return 0;
    }
    if (!m_guide2a8->vf07()) {
        return 0;
    }
    return 1;
}

int DArtIllustSlideshow::IsActive() {
    return HasStateMask(kActive);
}

int DArtIllustSlideshow::IsSettingStarted() {
    if (m_setting2a0 == nullptr) {
        return 0;
    }
    return m_setting2a0->IsStarted();
}

int DArtIllustSlideshow::TakeGuideChange() {
    const int is_changed = HasStateMask(kGuideChanged);
    SetStateMask(kGuideChanged, 0);
    return is_changed;
}

int DArtIllustSlideshow::IsGuideHidden() {
    return HasStateMask(kGuideHidden);
}

void DArtIllustSlideshow::OnPictureLoaded() {
    SetState(&DArtIllustSlideshow::StateFadeIn);
}

void DArtIllustSlideshow::StateShow() {
    if (GetPrevCount() == 0) {
        m_picture_elapsed298 = 0.0f;
    }
    if (!HasStateMask(kStopping)) {
        m_picture_elapsed298 += s_frame_time;
        const unsigned int interval = m_play_setting230->interval;
        if (m_picture_elapsed298 < m_intervals24c.seconds[interval]) {
            return;
        }
    }
    SetState(&DArtIllustSlideshow::StateFadeOut);
}

void DArtIllustSlideshow::StateEnd() {
    if (GetPrevCount() == 0) {
        ChangeGuide(0);
        SetStateMask(kEnding, 1);
        SetStateMask(kEndNotice, 1);
    }
    Common::ScrFade* fade = Common::ScrFade::GetInstancePtr();
    if (fade != nullptr && fade->IsFadeOutFinished()) {
        Close();
    }
}

void DArtIllustSlideshow::StateFadeIn() {
    Common::ScrFade* fade = Common::ScrFade::GetInstancePtr();
    if (fade != nullptr) {
        if (GetPrevCount() == 0) {
            Common::ScrFade::Color color = g_1414ba778;
            fade->SetColor(color);
            fade->SetEnable(1);
            fade->SetDuration(Common::GetRenderFrameRate() * m_picture_fade_in_time25c);
            fade->StartFadeIn();
        }
        if (fade->IsFadeInFinished()) {
            if (!HasStateMask(kGuideStarted)) {
                SetStateMask(kGuideStarted, 1);
                ChangeGuide(kGuidePlay);
                ShowGuide();
                SetStateMask(kStarted, 1);
                SetGuideState(kGuideReady, 1);
            }
            if (!HasStateMask(kGuideHidden)) {
                ShowGuide();
            }
            SetState(&DArtIllustSlideshow::StateShow);
        }
    }
}

void DArtIllustSlideshow::StateFadeOut() {
    Common::ScrFade* fade = Common::ScrFade::GetInstancePtr();
    if (fade != nullptr) {
        if (GetPrevCount() == 0) {
            Common::ScrFade::Color color = g_1414ba778;
            fade->SetColor(color);
            fade->SetEnable(1);
            fade->SetDuration(Common::GetRenderFrameRate() * m_picture_fade_out_time258);
            fade->StartFadeOut();
        }
        if (HasStateMask(kStopping) || IsLastPicture()) {
            SetState(&DArtIllustSlideshow::StateEnd);
        } else if (fade->IsFadeOutFinished()) {
            SetStateMask(kNextRequest, 1);
            SetState(&DArtIllustSlideshow::StateWait);
        }
    }
}

void DArtIllustSlideshow::StateSettingStart() {
    if (m_setting2a0 != nullptr) {
        if (GetPrevCount() == 0) {
            if (!CreateSetting()) {
                if (m_setting2a0 != nullptr) {
                    delete m_setting2a0;
                    m_setting2a0 = nullptr;
                }
                Finish();
                return;
            }
            m_setting2a0->Start();
            m_setting2a0->SetDecideGuide(kGuideSettingDecide);
            m_setting2a0->SetSettingGuide(kGuideSetting);
            m_guide_id2b0 = kGuideSettingDecide;
            SetStateMask(kSettingOpen, 1);
        }
        if (m_setting2a0->IsStarted()) {
            SetState(&DArtIllustSlideshow::StateSetting);
        }
    }
}

void DArtIllustSlideshow::StateSetting() {
    if (m_setting2a0 != nullptr && m_setting2a0->IsSuspended()) {
        SetMenuFlagMask(4, m_setting2a0->GetMenuFlag2());
        SetMenuFlagMask(1, 1);
        SetStateMask(kSettingOpen, 0);
        m_guide_id2b0 = 0;
        if (m_setting2a0 != nullptr) {
            delete m_setting2a0;
            m_setting2a0 = nullptr;
        }
        Finish();
    }
}

int DArtIllustSlideshow::Stop() {
    if (HasStateMask(kActive) && !HasStateMask(kGuideHidden) && !HasStateMask(kStopping) && !HasStateMask(kEnding)) {
        SetStateMask(kStopping, 1);
        return 1;
    }
    return 0;
}

void DArtIllustSlideshow::Resume() {
    if (HasStateMask(kSuspended)) {
        SetStateMask(kSuspended, 0);
        if (m_setting2a0 != nullptr && HasStateMask(kSettingOpen)) {
            m_setting2a0->Resume();
        }
        if (m_guide2a8 != nullptr && HasStateMask(kActive)) {
            m_guide2a8->SetGuide(m_guide_id2b0, 0, 0);
            sub_14066d850(m_guide2a8, 1);
        }
    }
}

void DArtIllustSlideshow::Shuffle() {
    if (m_pictures278.size() > 1) {
        Eva::EmRandom random;
        DateTime date;
        _FILETIME time;
        GetTickTimeLocal(time);
        ConvertDateTime(time, date);
        random.SetSeed((date.millisecond << 16) | date.second);
        std::random_shuffle(m_pictures278.begin(), m_pictures278.end(), PictureRandom{random});
    }
}

void DArtIllustSlideshow::CreateGuide() {
    m_guide2a8 = XG_NEW ButtonGuide;
    ChangeGuide(0);
}

void DArtIllustSlideshow::StartFade(int is_out) {
    Common::ScrFade* fade = Common::ScrFade::GetInstancePtr();
    if (fade != nullptr) {
        Common::ScrFade::Color color = g_1414ba778;
        fade->SetColor(color);
        fade->SetEnable(1);
        const float rate = Common::GetRenderFrameRate();
        if (is_out) {
            fade->SetDuration(rate * m_fade_out_time260);
            MenuDArtSound::GetInstancePtr()->sub_1404dbd50(static_cast<int>(m_sound_fade_time268 * 1000.0f));
            fade->StartFadeOut();
        } else {
            fade->SetDuration(rate * m_fade_in_time264);
            fade->StartFadeIn();
        }
        SetStateMask(kFading, 1);
    }
}

int DArtIllustSlideshow::Start(const std::vector<int>& pictures) {
    if (pictures.empty()) {
        return -1;
    }
    SetStateMask(kActive, 1);
    SetStateMask(kStopping, 0);
    SetStateMask(kGuideHidden, 1);
    SetStateMask(kGuideReady, 0);
    SetStateMask(kGuideChanged, 1);
    SetStateMask(kNextRequest, 0);
    SetStateMask(kGuideStarted, 0);
    SetStateMask(kGuideFirst, 1);
    SetStateMask(kStarted, 0);
    SetStateMask(kEnding, 0);
    SetStateMask(kEndNotice, 0);
    m_index290 = 0;
    m_elapsed294 = 0.0f;
    m_picture_elapsed298 = 0.0f;
    m_guide_elapsed29c = 0.0f;
    MenuDArtSound::GetInstancePtr()->sub_1404dbd50(0);
    MenuDArtSound::GetInstancePtr()->sub_1404dbbf0();
    ao::System::GetInstance()->BeginDisableCapture();
    ChangeGuide(0);
    sub_1402c7560(m_guide2a8, 0x17, 0xfffff);
    m_pictures278 = std::vector<int>(pictures.begin(), pictures.end());
    const int order = m_play_setting230->order;
    if (order != DArtIllustPlaySetting::kInOrder) {
        if (order == DArtIllustPlaySetting::kReversed) {
            std::reverse(m_pictures278.begin(), m_pictures278.end());
        } else if (order == DArtIllustPlaySetting::kShuffled) {
            Shuffle();
        }
    }
    SetState(&DArtIllustSlideshow::StateWait);
    return m_pictures278[m_index290];
}

void DArtIllustSlideshow::OpenSetting(DArtOptionUI* option) {
    SetMenuFlagMask(4, 0);
    SetMenuFlagMask(2, 0);
    if (m_setting2a0 != nullptr) {
        delete m_setting2a0;
        m_setting2a0 = nullptr;
    }
    m_setting2a0 = XG_NEW DArtOptionPlaySetting(option);
    SetState(&DArtIllustSlideshow::StateSettingStart);
}

void DArtIllustSlideshow::Suspend() {
    if (m_guide_id2b0 != 0) {
        SetStateMask(kSuspended, 1);
        if (m_setting2a0 != nullptr && HasStateMask(kSettingOpen)) {
            m_setting2a0->Suspend();
        }
        if (m_guide2a8 != nullptr && HasStateMask(kActive)) {
            m_guide2a8->SetGuide(0, 0, 0);
            sub_14066d850(m_guide2a8, 0);
        }
    }
}

void DArtIllustSlideshow::SetGuideState(int mask, int enabled) {
    if (mask == kGuideHidden || mask == kGuideReady) {
        const int was_shown = !HasStateMask(kGuideHidden) && HasStateMask(kGuideReady);
        SetStateMask(mask, enabled);
        const int is_shown = !HasStateMask(kGuideHidden) && HasStateMask(kGuideReady);
        if (was_shown != is_shown) {
            SetStateMask(kGuideChanged, 1);
        }
    }
}

void DArtIllustSlideshow::ToggleGuide() {
    if (HasStateMask(kGuideHidden)) {
        ShowGuide();
    } else {
        HideGuide();
    }
}

void DArtIllustSlideshow::vf09(float elapsed) {
    if (m_setting2a0 != nullptr) m_setting2a0->vf09(elapsed);
    if (m_guide2a8 != nullptr) m_guide2a8->vf09(elapsed);
    Update();
    if (HasStateMask(kActive)) {
        s_frame_time = elapsed;
        m_elapsed294 += elapsed;
        if (HasStateMask(kGuideStarted)) {
            m_guide_elapsed29c += elapsed;
            const float limit = HasStateMask(kGuideFirst) ? m_guide_first_time26c : m_guide_time270;
            if (limit <= m_guide_elapsed29c) {
                HideGuide();
            }
        }
    }
}

DArtIllustPlaySetting::DArtIllustPlaySetting() : play_time(kOnce), order(kInOrder), interval(1) {}
}}}  // namespace XG::Game::Menu
