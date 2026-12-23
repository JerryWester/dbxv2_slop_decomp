#include "XG/Heap.h"
#include "Game/Menu/DArtBookResource.h"  // before windows.h
#include "Game/Menu/DArtMovieViewer.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmTextureContainer.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/Pad/CSystem.h"
#include "Game/Common/ScrFade.h"
#include "Game/Event/DArtBook.h"
#include "Game/Menu/ButtonGuide.h"
#include "Game/Menu/CmnDialog.h"
#include "Game/Menu/DArtBookMenu.h"
#include "Game/Menu/DArtMovieSearchMenu.h"
#include "Game/Menu/DArtOptionMenu.h"
#include "Game/Menu/DArtSoundMenu.h"
#include "Game/Menu/TitleCmn.h"
#include "XG/COggyTextureSubstitution.h"
#include "XG/OggyManager.h"
#include <algorithm>

#ifdef GetMessage  // windows.h
#undef GetMessage
#endif

namespace XG { namespace Game { namespace Menu {
int sub_1406195a0();       // cancel
int sub_1406195d0();       // decide
int sub_1406196d0();       // GUESS: down, from its use
int sub_1406197d0();       // GUESS: the previous filter
int sub_140619880();       // GUESS: left, from its use
int sub_140619960();       // GUESS: the next filter
int sub_1406199d0();       // GUESS: right, from its use
int sub_140619a00(int key);  // GUESS: the button of the options, or this key
int sub_140619a90();       // GUESS: up, from its use
int sub_140619ac0();       // GUESS: the button of the search
int sub_140619af0();       // GUESS: the button for the mark of a movie
int sub_1402eda20(unsigned int key);  // key triggered or repeated
int sub_1402ab540(char* destination, std::size_t capacity, const char* format, ...);
void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);
void sub_14066d7d0(OggyBase* self);  // GUESS: takes the suspension back
void sub_14066d850(OggyBase* self, int enabled);

// The service that owns the demo scenes. GUESS: from its use, 0 when the next
// movie may be loaded.
struct DArtDemoService {
    int sub_140043140();  // folded
};
extern DArtDemoService* g_1415681e0;

// View of the global menu service. GUESS: name.
struct DArtMenuService {
    TitleCmn* GetTitle();  // 0x140668cc0
};
extern DArtMenuService* g_1415681d0;

namespace {

enum { kGuideMovie = 0xe2, kGuideList = 0xe4 };
enum { kTitleValue = 6, kTitleId = 0xa5 };
enum { kTextureSetId = 0x13, kTextureCount = 12 };
enum { kSubSceneFront = 0x32, kSubSceneDefault = 0x2b };
const unsigned int kAnyButton = 0xffff000;

unsigned int g_fade_color = 0xff000000;
const wchar_t* const s_filter_texts[] = { L"DAB_TAB_00", L"DAB_TAB_01" };

}  // namespace

DArtMovieViewer::DArtMovieViewer(DArtBookMenu* owner, DArtMovieSearchData* search, DArtImageList::State* list,
                                 DArtMoviePlaySetting* setting)
    : OggyBaseSe(2, 10), m_owner240(owner), m_next248(kNextNone), m_list250(list), m_files540(0x14),
      m_textures560(nullptr), m_filter568(0), m_is_changed5d0(0), m_unknown960(), m_guide970(nullptr),
      m_menu978(nullptr), m_soundfc0(nullptr), m_dialogfc8(nullptr), m_searchfd0(search), m_playbackfe0(setting),
      m_guide_elapsed1260(0.0f), m_favorite1264(0), m_number_visible1268(0), m_color_filter126c(0) {
    SetState(&DArtMovieViewer::StateStart);
}

DArtMovieViewer::~DArtMovieViewer() {
    m_filters570.clear();
    m_changed5b8.clear();
    if (!m_list250.IsEndComp()) m_list250.End();
    m_player5d8.Stop();
    m_playbackfe0.vf12();
    Battle::ReleaseCharacterFiles(&m_files540);
    if (m_guide970 != nullptr) {
        delete m_guide970;
        m_guide970 = nullptr;
    }
    if (m_menu978 != nullptr) {
        delete m_menu978;
        m_menu978 = nullptr;
    }
    if (m_soundfc0 != nullptr) {
        delete m_soundfc0;
        m_soundfc0 = nullptr;
    }
    if (m_dialogfc8 != nullptr) {
        delete m_dialogfc8;
        m_dialogfc8 = nullptr;
    }
    if (m_textures560 != nullptr) {
        m_textures560->Uninstantiate();
        m_textures560 = nullptr;
    }
}

void DArtMovieViewer::vf11(Eva::EmDrawContext* context) {
    m_list250.vf11(context);
    m_playbackfe0.vf11(context);
    if (m_guide970 != nullptr && !HasStateMask(kGuideHidden)) {
        Common::ScrFade* fade = Common::ScrFade::GetInstancePtr();
        Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
        device->PushPriority();
        device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
        device->SetPrioritySubScene(0x3f);
        device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0xd));
        device->SetPriorityUser(fade->GetPriorityUser() + 1);
        device->ApplyPriority();
        m_guide970->vf11(context);
        device->PopPriority();
    }
    {
        Common::ScrFade* fade = Common::ScrFade::GetInstancePtr();
        Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
        device->PushPriority();
        device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
        device->SetPrioritySubScene(0x3f);
        device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0xd));
        device->SetPriorityUser(fade->GetPriorityUser() + 1);
        device->ApplyPriority();
        m_image680.vf11(context);
        device->PopPriority();
    }
    context->GetGeDeviceContext()->ApplyPriority();
    if (m_menu978 != nullptr) m_menu978->vf11(context);
    m_option980.vf11(context);
    if (m_soundfc0 != nullptr) m_soundfc0->vf11(context);
    if (m_dialogfc8 != nullptr) m_dialogfc8->vf11(context);
}

void DArtMovieViewer::vf12() {
    SetMenuFlagMask(1, 1);
    SetState(nullptr);
}

int DArtMovieViewer::vf07() {
    return m_list250.vf07() && m_image680.vf07() && m_playbackfe0.vf07();
}

void DArtMovieViewer::vf09(float elapsed) {
    if (HasStateMask(kImageChanged)) {
        m_image680.SetFavorite(m_favorite1264);
        m_image680.SetNumberVisible(m_number_visible1268);
        m_image680.SetColorFilter(m_color_filter126c);
        SetStateMask(kImageChanged, 0);
    }
    if (m_guide970 != nullptr) m_guide970->vf09(elapsed);
    if (m_menu978 != nullptr) m_menu978->vf09(elapsed);
    if (m_soundfc0 != nullptr) m_soundfc0->vf09(elapsed);
    if (m_dialogfc8 != nullptr) m_dialogfc8->vf09(elapsed);
    m_image680.vf09(elapsed);
    m_list250.vf09(elapsed);
    m_playbackfe0.vf09(elapsed);
    Update();
}

void DArtMovieViewer::SetTextures(const std::vector<const void*>& files) {
    if (m_textures560 != nullptr) {
        m_textures560->Uninstantiate();
        m_textures560 = nullptr;
    }
    m_textures560 = Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, static_cast<void*>(nullptr));
    for (const void* file : files) {
        m_textures560->CreateAdd(file, 3, 0);
    }
    Battle::ReleaseCharacterFiles(&m_files540);
    OggyTextureSubstitution* textures = sub_140790710()->GetTextureSet(kTextureSetId);
    textures->SetCount(m_textures560->GetSize());
    const int start = m_list250.GetTopRow() * DArtImageList::kColumnCount;
    const int count = static_cast<int>(m_movies5a0.size());
    for (int i = 0; i < m_textures560->GetSize(); ++i) {
        const int index = start + i;
        if (index < count) {
        const int movie = m_movies5a0[index];
        wchar_t name[0x20];
        const wchar_t* format = sub_1404d5930(movie, 1);
        sub_1402ab5d0(name, 0x20, format, movie);
        Eva::EmTexture* texture = m_textures560->GetTexture(i);
        unsigned int width = 0;
        unsigned int height = 0;
        texture->GetPixelSize(&width, &height);
        textures->SetTexture(i, name, texture->GetRawTexture(), width, height);
        }
    }
}

void DArtMovieViewer::StateSound() {
    if (GetPrevCount() == 0) {
        if (m_guide970 != nullptr) m_guide970->SetGuide(0, 0, 0);
        OggyBase& list = m_list250;
        sub_14066d850(&list, 0);
        if (m_soundfc0 != nullptr) {
            delete m_soundfc0;
            m_soundfc0 = nullptr;
        }
        m_soundfc0 = XG_NEW DArtSoundMenu();
    }
    if (m_soundfc0 != nullptr && m_soundfc0->IsFinished()) {
        if (m_soundfc0 != nullptr) {
            delete m_soundfc0;
            m_soundfc0 = nullptr;
        }
        OggyBase& list = m_list250;
        sub_14066d850(&list, 1);
        switch (m_next248) {
            case kNextNone:
            case kNextSound:
                m_next248 = kNextNone;
                m_guide970->SetGuide(kGuideList, 0, 0);
                SetState(&DArtMovieViewer::StateSelect);
                break;
        }
    }
}

void DArtMovieViewer::StateContinuousPlay() {
    if (GetPrevCount() == 0) SetStep(0);
    DArtMoviePlayer& player = m_player5d8;
    DArtMovieContinuousPlayBack& playback = m_playbackfe0;
    if (player.IsFinished() && !playback.IsActive()) {
        SetState(&DArtMovieViewer::StateContinuousEnd);
        return;
    }
    if (player.IsFinished() && playback.IsActive()) {
        if (GetStep() != 1) {
            SetStateMask(kGuideKept, playback.sub_1404cb5f0());
            if (!playback.sub_1404cb5f0()) playback.ToggleGuide();
            SetStateMask(kGuideHidden, 1);
            sub_1404d8730(playback.GetMovie());
            SetStep(1);
        }
        if (g_1415681e0->sub_140043140() == 0) SetState(&DArtMovieViewer::StateContinuousLoad);
        return;
    }
    if (HasStateMask(kFirstMovie)) {
        if (!m_image680.HasStateMask(1)) {
            if (!player.IsFadeInStart()) m_image680.Open(1);
            return;
        }
        if (!m_image680.HasStateMask(2)) {
            m_image680.SetImageVisible(0);
            sub_1404d8730(playback.GetMovie());
            SetStateMask(kFirstMovie, 0);
        }
    }
    if (!player.IsFadeInStart()) playback.OnMovieStart();
    if (sub_140619af0() && !playback.sub_1404cb5f0() && !playback.sub_1404cae90()) {
        const int movie = playback.GetMovie();
        sub_1404d57f0(movie, !HasStateMask(kGuideHidden));
    }
    int is_changed = 0;
    int is_closed = 0;
    if (sub_1406195a0() && !playback.sub_1404cb5f0() && playback.Stop()) {
        PlayIndexedMenuSound(1);
        is_closed = 1;
        player.Stop();
    }
    if (sub_1406195d0()) {
        playback.ToggleGuide();
        is_changed = 1;
    } else if (Common::Pad::FindPadPressed(kAnyButton) >= 0) {
        playback.ShowGuide();
    }
    if (player.IsFadeOutStart()) {
        if (!HasStateMask(kMovieEnded) && playback.IsLastMovie()) {
            is_closed = 1;
            playback.OnMovieEnd();
        }
        SetStateMask(kMovieEnded, 1);
    }
    ImageFull& image = m_image680;
    if (is_closed) {
        image.End();
        playback.ClearGuide();
    }
    int is_visible;
    if (playback.IsLastMovie()) {
        is_visible = !playback.sub_1404cb5f0() && player.IsPlaying();
        if (image.IsEndComp()) is_visible = 0;
        if (HasStateMask(kMovieEnded) && HasStateMask(kGuideHidden)) is_visible = 0;
    } else {
        is_visible = !playback.sub_1404cb5f0() && player.IsPlaying();
    }
    if (is_visible == HasStateMask(kGuideHidden)) {
        SetStateMask(kGuideHidden, !is_visible);
        is_changed = 1;
    }
    if (is_changed && !image.HasStateMask(2)) sub_1404d8730(playback.GetMovie());
}

void DArtMovieViewer::StateContinuousLoad() {
    DArtMovieContinuousPlayBack& playback = m_playbackfe0;
    if (GetPrevCount() == 0) {
        SetStateMask(kMovieEnded, 0);
        int movie;
        if (playback.IsActive()) {
            movie = playback.Next();
        } else {
            movie = playback.Start(m_playable588);
            SetStateMask(kFirstMovie, 1);
        }
        if (movie == -1) {
            SetState(&DArtMovieViewer::StateContinuousEnd);
            return;
        }
        SetStateMask(kGuideHidden, 1);
        sub_1404d8730(movie);
        const int id = m_searchfd0.GetMovieId(movie);
        m_player5d8.Load(static_cast<const char*>(m_searchfd0.GetValue08(id)), 0);
    }
    if (m_player5d8.IsLoaded()) {
        if (m_player5d8.Play()) playback.OnMovieLoad();
        if (m_player5d8.IsPlaying()) {
            if (!HasStateMask(kFirstMovie) && !HasStateMask(kGuideKept)) {
                playback.ShowGuide();
                SetStateMask(kGuideHidden, 0);
                sub_1404d8730(playback.GetMovie());
            }
            SetState(&DArtMovieViewer::StateContinuousPlay);
        }
    }
}

void DArtMovieViewer::StateContinuousEnd() {
    if (GetPrevCount() == 0) {
        m_playbackfe0.RequestFade(0);
        SetStep(0);
    }
    if (m_playbackfe0.IsFading()) m_owner240->sub_1404ec410(1);
    if (GetStep() == 0 && m_player5d8.IsFinished()) {
        MenuDArtSound::GetInstancePtr()->sub_1404dbbf0();
        SetStep(1);
    }
    if (m_playbackfe0.FinishFade()) {
        m_image680.SetStateMask(1, 0);
        TitleCmn* title = g_1415681d0->GetTitle();
        if (title != nullptr) title->SetValueAndTitle(kTitleValue, kTitleId);
        if (m_filters570[m_filter568] == kFilterFavorite) sub_1404d5a10(m_filter568);
        SetStateMask(kGuideHidden, 0);
        m_next248 = kNextNone;
        SetState(&DArtMovieViewer::StateOpen);
    }
}

void DArtMovieViewer::StateSetting() {
    if (GetPrevCount() == 0) {
        m_playbackfe0.OpenSetting(&m_option980);
        m_guide970->SetGuide(0, 0, 0);
    }
    OggyBase& playback = m_playbackfe0;
    if (playback.GetMenuFlag2()) {
        m_list250.End();
        sub_14066d7d0(&playback);
    } else if (playback.IsSuspended()) {
        sub_14066d7d0(&playback);
        m_guide970->SetGuide(kGuideList, 0, 0);
        m_next248 = kNextNone;
        SetState(&DArtMovieViewer::StateSelect);
        return;
    }
    if (m_list250.IsEndComp()) {
        TitleCmn* title = g_1415681d0->GetTitle();
        if (title != nullptr) title->SetTitleEnd();
        SetStateMask(kUnknown04, 1);
        SetState(&DArtMovieViewer::StateContinuousFade);
    }
}

void DArtMovieViewer::StateContinuousFade() {
    if (GetPrevCount() == 0) m_playbackfe0.RequestFade(1);
    if (m_playbackfe0.FinishFade()) {
        m_owner240->sub_1404ec410(0);
        SetState(&DArtMovieViewer::StateContinuousLoad);
    }
}

void DArtMovieViewer::StateWaitTextures() {
    if (Battle::AreCharacterFilesReady(&m_files540)) SetState(&DArtMovieViewer::StateOpen);
}

void DArtMovieViewer::StateStart() {
    if (GetPrevCount() == 0) {
        OggyBaseSe::vf05();
        m_guide970 = XG_NEW ButtonGuide();
        m_guide970->SetGuide(0, 0, 0);
        m_list250.Open(0);
        m_playbackfe0.CreateGuide();
        m_image680.SetMode(1);
        m_image680.Open(0);
    }
    if (vf07()) SetState(&DArtMovieViewer::StateFilter);
}

void DArtMovieViewer::StateFadeIn() {
    Common::ScrFade* fade = Common::ScrFade::GetInstancePtr();
    if (fade == nullptr) return;
    if (GetPrevCount() == 0) {
        SetStateMask(kGuideHidden, 0);
        m_owner240->sub_1404ec410(1);
        Common::ScrFade::Color color;
        color.rgba = g_fade_color;
        fade->SetColor(color);
        fade->SetEnable(1);
        fade->SetDuration(Common::GetRenderFrameRate() * 1.5f);
        fade->StartFadeIn();
        m_image680.SetStateMask(1, 0);
        SetStep(0);
    }
    if (GetStep() == 0 && m_player5d8.IsFinished()) {
        MenuDArtSound::GetInstancePtr()->sub_1404dbbf0();
        SetStep(1);
    }
    fade->SetSubScene(kSubSceneFront);
    if (fade->IsFadeInFinished()) {
        fade->SetSubScene(kSubSceneDefault);
        m_next248 = kNextNone;
        if (m_filters570[m_filter568] == kFilterFavorite) sub_1404d5a10(m_filter568);
        SetState(&DArtMovieViewer::StateOpen);
    }
}

void DArtMovieViewer::StateFadeOut() {
    Common::ScrFade* fade = Common::ScrFade::GetInstancePtr();
    if (GetPrevCount() == 0) {
        Common::ScrFade::Color color;
        color.rgba = g_fade_color;
        fade->SetColor(color);
        fade->SetEnable(1);
        fade->SetDuration(Common::GetRenderFrameRate() * 1.5f);
        fade->StartFadeOut();
        m_guide970->SetGuide(0, 0, 0);
        TitleCmn* title = g_1415681d0->GetTitle();
        if (title != nullptr) title->SetTitleEnd();
        SetStateMask(kGuideHidden, 0);
        MenuDArtSound::GetInstancePtr()->sub_1404dbd50(1500);
    }
    fade->SetSubScene(kSubSceneFront);
    if (fade->IsFadeOutFinished()) {
        fade->SetSubScene(kSubSceneDefault);
        m_owner240->sub_1404ec410(0);
        SetState(&DArtMovieViewer::StateLoadMovie);
    }
}

void DArtMovieViewer::StatePlayMovie() {
    enum { kStepStart, kStepImage, kStepGuideFirst, kStepGuide, kStepHide, kStepHidden, kStepEnd };
    if (GetPrevCount() == 0) {
        SetStateMask(kGuideHidden, 1);
        SetStep(kStepStart);
        m_guide_elapsed1260 = 0.0f;
        SetStateMask(kGuideRestart, 0);
    }
    if (m_next248 == kNextMovie) {
        Common::ScrFade* fade = Common::ScrFade::GetInstancePtr();
        if (fade->GetAlpha() == 0xff) {
            Common::ScrFade::Color color;
            color.rgba = g_fade_color;
            fade->SetColor(color);
        }
    }
    if (HasStateMask(kGuideRestart)) {
        m_guide_elapsed1260 = 0.0f;
        SetStateMask(kGuideRestart, 0);
    } else {
        m_guide_elapsed1260 += Common::GetFrameDelta();
    }
    switch (static_cast<unsigned int>(GetStep())) {
        case kStepStart:
            if (!m_player5d8.IsFadeInStart()) {
                m_image680.Open(1);
                SetStep(kStepImage);
            }
            return;
        case kStepImage:
            if (!m_image680.HasStateMask(2)) {
                SetStateMask(kGuideHidden, 0);
                m_image680.SetImageVisible(0);
                sub_1404d8730(-1);
                m_guide970->SetGuide(kGuideMovie, 0, 0);
                SetStep(kStepGuideFirst);
                SetStateMask(kGuideRestart, 1);
            }
            break;
        case kStepGuideFirst:
            if (HasStateMask(kGuideHidden)) {
                SetStep(kStepHidden);
            } else if (m_guide_elapsed1260 >= 4.0f) {
                SetStep(kStepHide);
            }
            break;
        case kStepGuide:
            if (HasStateMask(kGuideHidden)) {
                SetStep(kStepHidden);
            } else if (m_guide_elapsed1260 >= 6.0f) {
                SetStep(kStepHide);
            }
            break;
        case kStepHide:
            SetStateMask(kGuideHidden, 1);
            sub_1404d8730(-1);
            SetStep(kStepHidden);
            break;
        case kStepHidden:
            break;
        case kStepEnd:
            if (m_player5d8.IsFinished() && m_image680.IsEndComp()) SetState(&DArtMovieViewer::StateFadeIn);
            return;
    }
    if (!HasStateMask(kGuideHidden)) {
        if (sub_1406195a0()) {
            m_player5d8.Stop();
            PlayIndexedMenuSound(1);
        } else if (sub_140619af0()) {
            sub_1404d57f0(-1, 1);
        }
    }
    if (sub_1406195d0()) {
        SetStateMask(kGuideHidden, !HasStateMask(kGuideHidden));
        if (!HasStateMask(kGuideHidden)) {
            SetStateMask(kGuideRestart, 1);
            SetStep(kStepGuide);
        }
        sub_1404d8730(-1);
    } else if (Common::Pad::FindPadPressed(kAnyButton) >= 0 &&
               static_cast<unsigned int>(GetStep()) >= kStepGuideFirst) {
        if (HasStateMask(kGuideHidden)) {
            SetStateMask(kGuideHidden, 0);
            sub_1404d8730(-1);
        }
        SetStateMask(kGuideRestart, 1);
        SetStep(kStepGuide);
    }
    if (m_player5d8.IsFadeOutStart() || m_player5d8.IsFinished()) {
        m_player5d8.IsFinished();
        m_image680.End();
        m_guide970->SetGuide(0, 0, 0);
        SetStep(kStepEnd);
    }
}

void DArtMovieViewer::StateLoadMovie() {
    if (GetPrevCount() == 0) {
        const int movie = m_movies5a0[m_list250.GetIndex()];
        if (std::find(m_playable588.begin(), m_playable588.end(), movie) == m_playable588.end()) {
            SetState(&DArtMovieViewer::StateFadeIn);
            return;
        }
        const int id = m_searchfd0.GetMovieId(m_movies5a0[m_list250.GetIndex()]);
        m_player5d8.Load(static_cast<const char*>(m_searchfd0.GetValue08(id)), 0);
    }
    if (m_player5d8.IsLoaded()) {
        m_player5d8.Play();
        if (m_next248 == kNextMovie) {
            Common::ScrFade* fade = Common::ScrFade::GetInstancePtr();
            if (fade->GetAlpha() == 0xff) {
                Common::ScrFade::Color color;
                color.rgba = g_fade_color;
                fade->SetColor(color);
            }
        }
        if (m_player5d8.IsPlaying()) SetState(&DArtMovieViewer::StatePlayMovie);
    }
}

void DArtMovieViewer::StateUnavailable() {
    if (GetPrevCount() == 0) {
        const Common::Message::File* message =
            DArtBookResource::GetInstancePtr()->GetMessage(DArtBookResource::kMessageArtBook);
        const wchar_t* text = message->ResolveTextW(L"DAB_DLG_MOVIE_CLOSE", 0);
        if (m_dialogfc8 != nullptr) {
            delete m_dialogfc8;
            m_dialogfc8 = nullptr;
        }
        m_dialogfc8 = XG_NEW CmnDialog();
        m_dialogfc8->Open(1, text, 0, nullptr, nullptr, 1, -1, -1);
    }
    if (m_dialogfc8 != nullptr && m_dialogfc8->IsSuspended()) {
        if (m_dialogfc8 != nullptr) {
            delete m_dialogfc8;
            m_dialogfc8 = nullptr;
        }
        SetState(&DArtMovieViewer::StateSelect);
    }
}

void DArtMovieViewer::StateOption() {
    if (m_menu978 != nullptr) {
        if (!m_menu978->IsSuspended()) return;
        if (m_menu978->GetMenuFlag2()) {
            switch (static_cast<DArtOptionMenu*>(m_menu978)->GetDecidedItem()) {
                case DArtOptionMenu::kItemMenu04:
                    m_next248 = kNextContinuous;
                    break;
                case DArtOptionMenu::kItemBgm:
                    m_next248 = kNextSound;
                    break;
                case DArtOptionMenu::kItemMenu01: {
                    const Common::Message::File* message =
                        DArtBookResource::GetInstancePtr()->GetMessage(DArtBookResource::kMessageArtBook);
                    const wchar_t* text = message->ResolveTextW(L"DAB_DLG_ALLCHECK_M", 0);
                    m_dialogfc8 = XG_NEW CmnDialog();
                    m_dialogfc8->Open(2, text, 0, nullptr, nullptr, 1, -1, -1);
                    m_next248 = kNextSelectAll;
                    break;
                }
                case DArtOptionMenu::kItemMenu02: {
                    const Common::Message::File* message =
                        DArtBookResource::GetInstancePtr()->GetMessage(DArtBookResource::kMessageArtBook);
                    const wchar_t* text = message->ResolveTextW(L"DAB_DLG_ALLCANCEL_M", 0);
                    m_dialogfc8 = XG_NEW CmnDialog();
                    m_dialogfc8->Open(2, text, 0, nullptr, nullptr, 1, -1, -1);
                    m_next248 = kNextCancelAll;
                    break;
                }
                default:
                    m_next248 = kNextNone;
                    break;
            }
        } else {
            m_next248 = kNextNone;
        }
        if (m_menu978 != nullptr) {
            delete m_menu978;
            m_menu978 = nullptr;
        }
    }
    switch (m_next248) {
        case kNextSound:
            SetState(&DArtMovieViewer::StateSound);
            break;
        case kNextContinuous:
            SetState(&DArtMovieViewer::StateSetting);
            break;
        case kNextSelectAll:
        case kNextCancelAll:
            SetState(&DArtMovieViewer::StateChangeAll);
            break;
        default:
            m_next248 = kNextNone;
            if (m_guide970 != nullptr) m_guide970->SetGuide(kGuideList, 0, 0);
            SetState(&DArtMovieViewer::StateSelect);
            break;
    }
}

void DArtMovieViewer::StateChangeAll() {
    if (m_dialogfc8 != nullptr) {
        if (!m_dialogfc8->IsSuspended()) return;
        if (m_dialogfc8->GetMenuFlag2()) {
            const int enable = m_next248 == kNextSelectAll;
            for (int movie : m_playable588) {
                const int id = m_searchfd0.GetMovieId(movie);
                sub_1404d84c0(id, enable);
            }
            sub_1404d8980(0, 0);
        }
        if (m_dialogfc8 != nullptr) {
            delete m_dialogfc8;
            m_dialogfc8 = nullptr;
        }
    }
    m_next248 = kNextNone;
    if (m_guide970 != nullptr) m_guide970->SetGuide(kGuideList, 0, 0);
    SetState(&DArtMovieViewer::StateSelect);
}

void DArtMovieViewer::StateLoadPage() {
    if (Battle::AreCharacterFilesReady(&m_files540) && m_next248 == kNextNone) {
        std::vector<const void*> files;
        for (unsigned int i = 0, count = Battle::GetCharacterFileCount(&m_files540); i < count;
             ++i) {
            files.push_back(Battle::GetLoadedCharacterFile(&m_files540, i));
        }
        SetTextures(files);
        sub_1404d8980(0, 1);
        SetState(&DArtMovieViewer::StateSelect);
    }
}

void DArtMovieViewer::StateSearch() {
    if (GetPrevCount() == 0) {
        if (m_menu978 != nullptr) {
            delete m_menu978;
            m_menu978 = nullptr;
        }
        m_menu978 = XG_NEW DArtMovieSearchMenu(&m_searchfd0, &m_option980);
        if (m_guide970 != nullptr) m_guide970->SetGuide(0, 0, 0);
        PlayIndexedMenuSound(0);
    }
    if (m_menu978 != nullptr && m_menu978->IsSuspended()) {
        const int is_changed = m_menu978->GetMenuFlag2();
        m_list250.SetSearchIconVisible(m_searchfd0.vf02());
        if (m_menu978 != nullptr) {
            delete m_menu978;
            m_menu978 = nullptr;
        }
        m_next248 = kNextNone;
        if (m_guide970 != nullptr) m_guide970->SetGuide(kGuideList, 0, 0);
        if (is_changed) {
            m_list250.ResetCursors();
            sub_1404d5a10(m_filter568);
            RequestTextures();
            SetState(&DArtMovieViewer::StateLoadPage);
        } else {
            SetState(&DArtMovieViewer::StateSelect);
        }
    }
}

void DArtMovieViewer::StateClose() {
    if (GetPrevCount() == 0) m_list250.End();
    if (m_list250.IsEndComp()) {
        switch (m_next248) {
            case kNextNone:
                vf12();
                break;
            case kNextMovie:
                SetState(&DArtMovieViewer::StateFadeOut);
                break;
            default:
                vf12();
                break;
        }
    }
}

void DArtMovieViewer::StateOpen() {
    if (GetPrevCount() == 0) {
        TitleCmn* title = g_1415681d0->GetTitle();
        if (title != nullptr) title->SetValueAndTitle(kTitleValue, kTitleId);
        m_guide970->SetGuide(kGuideList, 0, 0);
        if (static_cast<int>(m_movies5a0.size()) > 0) sub_1404d8590(m_list250.GetIndex());
        m_list250.Open(1);
        std::vector<const void*> files;
        for (unsigned int i = 0, count = Battle::GetCharacterFileCount(&m_files540); i < count;
             ++i) {
            const void* file = Battle::GetLoadedCharacterFile(&m_files540, i);
            if (file != nullptr) files.push_back(file);
        }
        if (files.size() > 0) {
            SetTextures(files);
            sub_1404d8980(0, 1);
        } else {
            RequestTextures();
            SetState(&DArtMovieViewer::StateLoadPage);
            return;
        }
    }
    if (!m_list250.IsWait()) {
        m_list250.SetSearchIconVisible(m_searchfd0.vf02());
        SetState(&DArtMovieViewer::StateSelect);
    }
}

void DArtMovieViewer::StateSelect() {
    const int count = static_cast<int>(m_movies5a0.size());
    if (sub_1406195a0()) {
        PlayIndexedMenuSound(1);
        m_next248 = kNextNone;
        if (m_changed5b8.size() > 0 || m_is_changed5d0 != 0) {
            SetState(&DArtMovieViewer::sub_1404d8090);
            return;
        }
        SetState(&DArtMovieViewer::StateClose);
        return;
    }
    int filter = -1;
    bool is_page_changed = false;
    bool is_filter_changed = false;
    if (sub_1406197d0()) {
        filter = m_list250.MoveToPrevFilter();
        is_filter_changed = true;
    } else if (sub_140619960()) {
        filter = m_list250.MoveToNextFilter();
        is_filter_changed = true;
    }
    if (is_filter_changed) {
        if (filter > -1) {
            m_filter568 = filter;
            sub_1404d5a10(filter);
        }
        PlayIndexedMenuSound(4);
        is_page_changed = true;
    } else if (sub_140619a00(0x39)) {
        sub_1404d5340();
        m_next248 = kNextOption;
    } else if (sub_140619ac0()) {
        SetState(&DArtMovieViewer::StateSearch);
        return;
    } else if (sub_1406195d0()) {
        if (count > 0) {
            const int movie = m_movies5a0[m_list250.GetIndex()];
            if (std::find(m_playable588.begin(), m_playable588.end(), movie) == m_playable588.end()) {
                PlayIndexedMenuSound(2);
                SetState(&DArtMovieViewer::StateUnavailable);
            } else {
                m_next248 = kNextMovie;
                PlayIndexedMenuSound(0);
            }
        } else {
            PlayIndexedMenuSound(2);
        }
    } else if (sub_140619af0()) {
        if (count <= 0) {
            PlayIndexedMenuSound(2);
        } else {
            const int movie = m_movies5a0[m_list250.GetIndex()];
            if (std::find(m_playable588.begin(), m_playable588.end(), movie) == m_playable588.end()) {
                PlayIndexedMenuSound(2);
                SetState(&DArtMovieViewer::StateUnavailable);
            } else if (!HasStateMask(kGuideHidden)) {
                sub_1404d57f0(-1, 1);
            }
        }
    } else if (count > 0) {
        if (sub_140619a90()) {
            if (MoveCursor(DArtImageList::kCommandUp, 1)) is_page_changed = true;
        } else if (sub_1406196d0()) {
            if (MoveCursor(DArtImageList::kCommandDown, 1)) is_page_changed = true;
        } else if (sub_1406199d0()) {
            if (MoveCursor(DArtImageList::kCommandRight, 1)) is_page_changed = true;
        } else if (sub_140619880()) {
            if (MoveCursor(DArtImageList::kCommandLeft, 1)) is_page_changed = true;
        } else if (Common::Pad::IsRepeated(0x100) || sub_1402eda20(0x2a) || sub_1402eda20(0x36)) {
            if (MoveCursor(DArtImageList::kCommandPageUp, 1)) is_page_changed = true;
        } else if (Common::Pad::IsRepeated(0x200) || sub_1402eda20(0x1d) || sub_1402eda20(0x9d)) {
            if (MoveCursor(DArtImageList::kCommandPageDown, 1)) is_page_changed = true;
        }
    }
    if (is_page_changed) {
        RequestTextures();
        SetState(&DArtMovieViewer::StateLoadPage);
        return;
    }
    switch (m_next248) {
        case kNextMovie:
            SetState(&DArtMovieViewer::StateClose);
            break;
        case kNextOption:
            SetState(&DArtMovieViewer::StateOption);
            break;
    }
}

void DArtMovieViewer::StateFilter() {
    if (HasStateMask(kStarted)) {
        const Common::Message::File* message =
            DArtBookResource::GetInstancePtr()->GetMessage(DArtBookResource::kMessageArtBook);
        m_filters570.clear();
        const std::vector<const wchar_t*> texts = [](std::vector<Filter>& filters) {
            filters.clear();
            std::vector<const wchar_t*> texts;
            for (Filter filter = kFilterAll; filter < kFilterCount; filter = static_cast<Filter>(filter + 1)) {
                filters.push_back(filter);
                texts.push_back(s_filter_texts[filter]);
            }
            return texts;
        }(m_filters570);
        for (const wchar_t* text : texts) {
            m_list250.AddFilterText(message->ResolveTextW(text, 0));
        }
        m_filter568 = m_list250.GetFilter();
        sub_1404d5a10(m_filter568);
        m_list250.SetSearchIconVisible(m_searchfd0.vf02());
        RequestTextures();
        SetState(&DArtMovieViewer::StateWaitTextures);
    }
}

void DArtMovieViewer::RequestTextures() {
    const int count = static_cast<int>(m_movies5a0.size());
    if (count == 0) return;
    sub_1404d8980(1, 1);
    sub_140790710()->GetTextureSet(kTextureSetId)->SetCount(0);
    const int start = m_list250.GetTopRow() * DArtImageList::kColumnCount;
    for (int i = 0; i < kTextureCount; ++i) {
        const int index = start + i;
        if (index < count) {
            char path[0x100];
            const int id = m_searchfd0.GetMovieId(m_movies5a0[index]);
            sub_1402ab540(path, sizeof(path), "data/ui/texture/movie_%03d_s.emb", m_searchfd0.GetValue10(id) + 1);
            Battle::SetCharacterFile(&m_files540, i, path, 0, 0x80);
        }
    }
    Battle::RequestCharacterFiles(&m_files540);
}

int DArtMovieViewer::MoveCursor(int command, int with_sound) {
    const int count = static_cast<int>(m_movies5a0.size());
    if (count == 0) return 0;
    const int top_row = m_list250.GetTopRow();
    const int index = m_list250.GetIndex();
    m_list250.Move(command, count, with_sound);
    sub_1404d8590(m_list250.GetIndex());
    if (m_next248 == kNextMovie) return index != m_list250.GetIndex();
    return top_row != m_list250.GetTopRow();
}
} } }
