#include "XG/Heap.h"
#include "Game/Menu/DArtBookResource.h"  // before windows.h
#include "Game/Menu/DArtIllustViewer.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmTextureContainer.h"
#include "Game/Common/Pad/CSystem.h"
#include "Game/Common/ScrFade.h"
#include "Game/Menu/ButtonGuide.h"
#include "Game/Menu/CmnDialog.h"
#include "Game/Menu/DArtIllustSearchMenu.h"
#include "Game/Menu/DArtOptionMenu.h"
#include "Game/Menu/DArtSoundMenu.h"
#include "Game/Menu/TitleCmn.h"
#include "XG/COggyTextureSubstitution.h"
#include "XG/OggyManager.h"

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
int sub_140619af0();       // GUESS: the button for the mark of a picture
int sub_1402eda20(unsigned int key);  // key triggered or repeated
int sub_1402ab540(char* destination, std::size_t capacity, const char* format, ...);
void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);
void sub_14066d7d0(OggyBase* self);  // GUESS: takes the suspension back
void sub_14066d850(OggyBase* self, int enabled);

// View of the global menu service. GUESS: name.
struct DArtMenuService {
    TitleCmn* GetTitle();  // 0x140668cc0
};
extern DArtMenuService* g_1415681d0;

namespace {

enum { kGuidePictureList = 0xe3, kGuidePicture = 0xe5 };
enum { kTitleValue = 6, kTitleId = 0xa4 };
enum { kTextureSetList = 0x13, kTextureSetPicture = 0x14, kTextureCount = 12 };
enum { kFileOption = 0x80 };
const unsigned int kAnyButton = 0xffff000;
const unsigned int kAnyButtonButCursor = 0xfff3000;  // GUESS

const wchar_t* const s_filter_texts[] = {
    L"DAB_TAB_00", L"DAB_TAB_02", L"DAB_TAB_03", L"DAB_TAB_04", L"DAB_TAB_05", L"DAB_TAB_01",
};

}  // namespace

DArtIllustViewer::DArtIllustViewer(DArtSearchData* search, DArtImageList::State* list, DArtIllustPlaySetting* setting)
    : OggyBaseSe(2, 10), m_next240(kNextNone), m_list250(list), m_files540(kTextureCount), m_textures560(nullptr),
      m_filter568(0), m_is_changed5b8(0), m_picture_files8a0(1), m_picture_textures8c0(nullptr), m_guidedb0(nullptr),
      m_menudb8(nullptr), m_sounddc0(nullptr), m_dialog1410(nullptr), m_search1418(search), m_slideshow1430(setting) {
    SetState(&DArtIllustViewer::StateStart);
}

DArtIllustViewer::~DArtIllustViewer() {
    m_pictures588.clear();
    m_filters570.clear();
    m_changed5a0.clear();
    if (!m_list250.IsEndComp()) m_list250.End();
    Battle::ReleaseCharacterFiles(&m_files540);
    Battle::ReleaseCharacterFiles(&m_picture_files8a0);
    if (m_guidedb0 != nullptr) {
        delete m_guidedb0;
        m_guidedb0 = nullptr;
    }
    if (m_menudb8 != nullptr) {
        delete m_menudb8;
        m_menudb8 = nullptr;
    }
    if (m_sounddc0 != nullptr) {
        delete m_sounddc0;
        m_sounddc0 = nullptr;
    }
    if (m_dialog1410 != nullptr) {
        delete m_dialog1410;
        m_dialog1410 = nullptr;
    }
    if (m_textures560 != nullptr) {
        m_textures560->Uninstantiate();
        m_textures560 = nullptr;
    }
    if (m_picture_textures8c0 != nullptr) {
        m_picture_textures8c0->Uninstantiate();
        m_picture_textures8c0 = nullptr;
    }
}

void DArtIllustViewer::vf11(Eva::EmDrawContext* context) {
    m_list250.vf11(context);
    m_image5c0.vf11(context);
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    const unsigned int priority = Common::ScrFade::GetInstancePtr()->GetPriorityUser();
    device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
    device->SetPrioritySubScene(0x2b);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0xd));
    device->SetPriorityUser(priority + 1);
    device->ApplyPriority();
    m_slideshow_image8d0.vf11(context);
    device->PopPriority();
    device->ApplyPriority();
    m_slideshow1430.vf11(context);
    if (m_guidedb0 != nullptr && !HasStateMask(kGuideHidden)) m_guidedb0->vf11(context);
    if (m_menudb8 != nullptr) m_menudb8->vf11(context);
    m_optiondd0.vf11(context);
    if (m_sounddc0 != nullptr) m_sounddc0->vf11(context);
    if (m_dialog1410 != nullptr) m_dialog1410->vf11(context);
}

void DArtIllustViewer::vf12() {
    m_guidedb0->SetGuide(0, 0, 0);
    SetMenuFlagMask(1, 1);
    SetState(nullptr);
}

int DArtIllustViewer::vf07() {
    return OggyBaseSe::vf07() && m_list250.vf07() && m_image5c0.vf07() && m_slideshow_image8d0.vf07() &&
           m_slideshow1430.vf07();
}

void DArtIllustViewer::Start() {
    if (!HasStateMask(kStarted)) SetStateMask(kStarted, 1);
}

void DArtIllustViewer::vf09(float elapsed) {
    if (m_guidedb0 != nullptr) m_guidedb0->vf09(elapsed);
    if (m_menudb8 != nullptr) m_menudb8->vf09(elapsed);
    if (m_sounddc0 != nullptr) m_sounddc0->vf09(elapsed);
    if (m_dialog1410 != nullptr) m_dialog1410->vf09(elapsed);
    m_list250.vf09(elapsed);
    m_image5c0.vf09(elapsed);
    m_slideshow_image8d0.vf09(elapsed);
    m_slideshow1430.vf09(elapsed);
    Update();
}

void DArtIllustViewer::SetTextures(int set, const std::vector<const void*>& files, int picture) {
    Eva::EmTextureContainer*& container = set == kTextureSetList ? m_textures560 : m_picture_textures8c0;
    if (container != nullptr) {
        container->Uninstantiate();
        container = nullptr;
    }
    container = Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, static_cast<void*>(nullptr));
    for (const void* file : files) {
        container->CreateAdd(file, 3, 0);
    }
    Battle::ReleaseCharacterFiles(&m_files540);
    Battle::ReleaseCharacterFiles(&m_picture_files8a0);
    OggyTextureSubstitution* textures = sub_140790710()->GetTextureSet(set);
    textures->SetCount(container->GetSize());
    for (int i = 0; i < container->GetSize(); ++i) {
        // The name changes with each new texture, so that the movie loads it.
        const wchar_t* format;
        int id;
        if (set == kTextureSetList) {
            const int index = i + m_list250.GetTopRow() * DArtImageList::kColumnCount;
            if (index >= static_cast<int>(m_pictures588.size())) continue;
            id = GetPicture(index);
            if (id >= 0 && static_cast<unsigned int>(id) < m_toggles_bb0.size()) {
                m_toggles_bb0.set(id, !m_toggles_bb0.test(id));
                format = m_toggles_bb0.test(id) ? L"THUMBNAIL_%03d_TOGGLE_ON" : L"THUMBNAIL_%03d_TOGGLE_OFF";
            } else {
                format = nullptr;
            }
        } else {
            id = picture >= 0 ? picture : GetPicture(m_list250.GetIndex());
            if (id >= 0 && static_cast<unsigned int>(id) < m_picture_toggles_cb0.size()) {
                m_picture_toggles_cb0.set(id, !m_picture_toggles_cb0.test(id));
                format = m_picture_toggles_cb0.test(id) ? L"ILLUST_%03d_TOGGLE_ON" : L"ILLUST_%03d_TOGGLE_OFF";
            } else {
                format = nullptr;
            }
        }
        wchar_t name[0x20];
        sub_1402ab5d0(name, 0x20, format, id);
        Eva::EmTexture* texture = container->GetTexture(i);
        unsigned int width = 0;
        unsigned int height = 0;
        texture->GetPixelSize(&width, &height);
        textures->SetTexture(i, name, texture->GetRawTexture(), width, height);
    }
}

void DArtIllustViewer::StateSound() {
    if (GetPrevCount() == 0) {
        if (m_guidedb0 != nullptr) m_guidedb0->SetGuide(0, 0, 0);
        m_slideshow1430.Suspend();
        OggyBase& list = m_list250;
        sub_14066d850(&list, 0);
        if (m_sounddc0 != nullptr) {
            delete m_sounddc0;
            m_sounddc0 = nullptr;
        }
        m_sounddc0 = XG_NEW DArtSoundMenu();
    }
    if (m_sounddc0 != nullptr && m_sounddc0->IsFinished()) {
        if (m_sounddc0 != nullptr) {
            delete m_sounddc0;
            m_sounddc0 = nullptr;
        }
        OggyBase& list = m_list250;
        sub_14066d850(&list, 1);
        switch (m_next240) {
            case kNextNone:
            case kNextSound:
                m_next240 = kNextNone;
                m_guidedb0->SetGuide(kGuidePictureList, 0, 0);
                SetState(&DArtIllustViewer::StateSelect);
                break;
            case kNextPicture:
                m_guidedb0->SetGuide(kGuidePicture, 0, 0);
                SetState(&DArtIllustViewer::StatePicture);
                break;
            case kNextSlideshow:
                m_slideshow1430.Resume();
                SetState(&DArtIllustViewer::StateSetting);
                break;
        }
    }
}

void DArtIllustViewer::StateWaitTextures() {
    if (Battle::AreCharacterFilesReady(&m_files540) && Battle::AreCharacterFilesReady(&m_picture_files8a0)) {
        SetState(&DArtIllustViewer::StateOpen);
    }
}

void DArtIllustViewer::StateClosePicture() {
    if (GetPrevCount() == 0) m_image5c0.End();
    if (!m_image5c0.IsEndComp() && m_next240 == kNextNone) {
        if (m_filters570[m_filter568] == kFilterFavorite) sub_1404cd670(m_filter568);
        SetState(&DArtIllustViewer::StateOpen);
    }
}

void DArtIllustViewer::StatePushIn() {
    if (GetPrevCount() == 0) m_image5c0.StartPushIn();
    if (m_image5c0.IsPushInWait()) SetState(&DArtIllustViewer::StatePicture);
}

void DArtIllustViewer::StatePushOut() {
    if (GetPrevCount() == 0) {
        m_image5c0.SetFavorite(0);
        m_image5c0.SetNumberVisible(0);
        m_image5c0.SetColorFilter(0);
        m_image5c0.StartPushOut();
    }
    if (m_image5c0.IsPushOutWait()) SetState(&DArtIllustViewer::StateLoad);
}

void DArtIllustViewer::StateOpenPicture() {
    if (GetPrevCount() == 0) {
        TitleCmn* title = g_1415681d0->GetTitle();
        if (title != nullptr) title->SetTitleEnd();
        m_guidedb0->SetGuide(kGuidePicture, 0, 0);
        Battle::ReleaseCharacterFiles(&m_picture_files8a0);
        RequestTextures(-1);
        SetStep(0);
    }
    switch (GetStep()) {
        case 0:
            if (Battle::AreCharacterFilesReady(&m_files540) && Battle::AreCharacterFilesReady(&m_picture_files8a0)) {
                m_image5c0.Open(1);
                SetStep(1);
            }
            break;
        case 1:
            if (!m_image5c0.HasStateMask(2)) {
                SetTextures(kTextureSetPicture, {Battle::GetLoadedCharacterFile(&m_picture_files8a0, 0)}, -1);
                sub_1404d01c0(&m_image5c0, 0, 1, -1);
                SetStep(2);
            }
            break;
        case 2:
            if (m_image5c0.IsWait()) SetState(&DArtIllustViewer::StatePicture);
            break;
    }
}

void DArtIllustViewer::StatePicture() {
    enum { kStepGuideFirst, kStepGuide, kStepHide, kStepHidden };
    switch (GetStep()) {
        case kStepGuideFirst:
            if (HasStateMask(kGuideHidden)) {
                SetStep(kStepHidden);
            } else if (GetElapsed() >= 4000) {
                SetStep(kStepHide);
            }
            break;
        case kStepGuide:
            if (HasStateMask(kGuideHidden)) {
                SetStep(kStepHidden);
            } else if (GetElapsed() >= 6000) {
                SetStep(kStepHide);
            }
            break;
        case kStepHide:
            SetStateMask(kGuideHidden, 1);
            sub_1404d01c0(&m_image5c0, 0, 0, -1);
            SetStep(kStepHidden);
            break;
    }
    bool is_changed = false;
    bool is_shown = false;
    if (sub_1406195a0()) {
        if (HasStateMask(kGuideHidden)) {
            is_shown = true;
        } else {
            m_next240 = kNextNone;
            PlayIndexedMenuSound(1);
        }
    } else if (sub_140619af0()) {
        if (HasStateMask(kGuideHidden)) {
            is_shown = true;
        } else {
            sub_1404cd570(-1, 1);
        }
    } else if (sub_1406195d0()) {
        SetStateMask(kGuideHidden, !HasStateMask(kGuideHidden));
        if (!HasStateMask(kGuideHidden)) {
            RestartTimer();
            SetStep(kStepGuide);
        }
        sub_1404d01c0(&m_image5c0, 0, 0, -1);
    } else if (sub_1406199d0()) {
        if (MoveCursor(DArtImageList::kCommandRight, 1)) is_changed = true;
    } else if (sub_140619880()) {
        if (MoveCursor(DArtImageList::kCommandLeft, 1)) is_changed = true;
    } else if (Common::Pad::FindPadPressed(kAnyButtonButCursor) >= 0) {
        is_shown = true;
    }
    if (is_changed) {
        RequestTextures(-1);
        SetState(&DArtIllustViewer::StatePushOut);
        return;
    }
    if (is_shown) {
        if (HasStateMask(kGuideHidden)) {
            SetStateMask(kGuideHidden, 0);
            sub_1404d01c0(&m_image5c0, 0, 0, -1);
        }
        RestartTimer();
        SetStep(kStepGuide);
    }
    if (m_next240 == kNextNone) SetState(&DArtIllustViewer::StateClosePicture);
}

void DArtIllustViewer::StateStart() {
    if (GetPrevCount() == 0) {
        OggyBaseSe::vf05();
        m_guidedb0 = XG_NEW ButtonGuide();
        m_guidedb0->SetGuide(0, 0, 0);
        RequestTextures(-1);
        m_list250.Open(0);
        m_image5c0.SetMode(1);
        m_image5c0.Open(0);
        m_slideshow_image8d0.SetMode(1);
        m_slideshow_image8d0.Open(0);
        m_slideshow1430.CreateGuide();
    }
    if (vf07() && Battle::AreCharacterFilesReady(&m_files540) && Battle::AreCharacterFilesReady(&m_picture_files8a0)) {
        SetState(&DArtIllustViewer::StateFilter);
    }
}

void DArtIllustViewer::StateOption() {
    if (m_menudb8 != nullptr) {
        if (!m_menudb8->IsSuspended()) return;
        if (m_menudb8->GetMenuFlag2()) {
            switch (static_cast<DArtOptionMenu*>(m_menudb8)->GetDecidedItem()) {
                case DArtOptionMenu::kItemMenu03:
                    m_next240 = kNextSlideshow;
                    break;
                case DArtOptionMenu::kItemBgm:
                    m_next240 = kNextSound;
                    break;
                case DArtOptionMenu::kItemMenu01: {
                    const Common::Message::File* message =
                        DArtBookResource::GetInstancePtr()->GetMessage(DArtBookResource::kMessageArtBook);
                    const wchar_t* text = message->ResolveTextW(L"DAB_DLG_ALLCHECK_I", 0);
                    m_dialog1410 = XG_NEW CmnDialog();
                    m_dialog1410->Open(2, text, 0, nullptr, nullptr, 1, -1, -1);
                    m_next240 = kNextSelectAll;
                    break;
                }
                case DArtOptionMenu::kItemMenu02: {
                    const Common::Message::File* message =
                        DArtBookResource::GetInstancePtr()->GetMessage(DArtBookResource::kMessageArtBook);
                    const wchar_t* text = message->ResolveTextW(L"DAB_DLG_ALLCANCEL_I", 0);
                    m_dialog1410 = XG_NEW CmnDialog();
                    m_dialog1410->Open(2, text, 0, nullptr, nullptr, 1, -1, -1);
                    m_next240 = kNextCancelAll;
                    break;
                }
                default:
                    m_next240 = kNextNone;
                    break;
            }
        } else {
            m_next240 = kNextNone;
        }
        if (m_menudb8 != nullptr) {
            delete m_menudb8;
            m_menudb8 = nullptr;
        }
    }
    switch (m_next240) {
        case kNextSound:
            SetState(&DArtIllustViewer::StateSound);
            break;
        case kNextSlideshow:
            SetState(&DArtIllustViewer::StateSettingStart);
            break;
        case kNextSelectAll:
        case kNextCancelAll:
            SetState(&DArtIllustViewer::StateChangeAll);
            break;
        default:
            m_next240 = kNextNone;
            m_guidedb0->SetGuide(kGuidePictureList, 0, 0);
            SetState(&DArtIllustViewer::StateSelect);
            break;
    }
}

void DArtIllustViewer::StateChangeAll() {
    if (m_dialog1410 != nullptr) {
        if (!m_dialog1410->IsSuspended()) return;
        if (m_dialog1410->GetMenuFlag2()) {
            const int enable = m_next240 == kNextSelectAll;
            for (int picture : m_pictures588) {
                sub_1404cff80(picture, enable);
            }
            sub_1404d0620(0, 0);
        }
        if (m_dialog1410 != nullptr) {
            delete m_dialog1410;
            m_dialog1410 = nullptr;
        }
    }
    m_next240 = kNextNone;
    m_guidedb0->SetGuide(kGuidePictureList, 0, 0);
    SetState(&DArtIllustViewer::StateSelect);
}

void DArtIllustViewer::StateLoad() {
    if (Battle::AreCharacterFilesReady(&m_files540) && Battle::AreCharacterFilesReady(&m_picture_files8a0)) {
        switch (m_next240) {
            case kNextNone: {
                std::vector<const void*> files;
                for (unsigned int i = 0, count = Battle::GetCharacterFileCount(&m_files540); i < count; ++i) {
                    files.push_back(Battle::GetLoadedCharacterFile(&m_files540, i));
                }
                SetTextures(kTextureSetList, files, -1);
                sub_1404d0620(0, 1);
                SetState(&DArtIllustViewer::StateSelect);
                break;
            }
            case kNextPicture:
                SetTextures(kTextureSetPicture, {Battle::GetLoadedCharacterFile(&m_picture_files8a0, 0)}, -1);
                sub_1404d01c0(&m_image5c0, 0, 1, -1);
                SetState(&DArtIllustViewer::StatePushIn);
                break;
            case kNextSlideshow: {
                const int picture = m_slideshow1430.GetPicture();
                SetTextures(kTextureSetPicture, {Battle::GetLoadedCharacterFile(&m_picture_files8a0, 0)}, picture);
                m_slideshow1430.OnPictureLoaded();
                const int is_hidden = HasStateMask(kGuideHidden);
                SetStateMask(kGuideHidden, 1);
                sub_1404d01c0(&m_image5c0, 0, 1, picture);
                SetStateMask(kGuideHidden, is_hidden);
                sub_1404d01c0(&m_slideshow_image8d0, 0, 0, picture);
                SetState(&DArtIllustViewer::StateSlideshow);
                break;
            }
        }
    }
}

void DArtIllustViewer::StateSearch() {
    if (GetPrevCount() == 0) {
        if (m_menudb8 != nullptr) {
            delete m_menudb8;
            m_menudb8 = nullptr;
        }
        m_menudb8 = XG_NEW DArtIllustSearchMenu(&m_search1418, &m_optiondd0);
        if (m_guidedb0 != nullptr) m_guidedb0->SetGuide(0, 0, 0);
        PlayIndexedMenuSound(0);
    }
    if (m_menudb8 != nullptr && m_menudb8->IsSuspended()) {
        const int is_changed = m_menudb8->GetMenuFlag2();
        m_list250.SetSearchIconVisible(m_search1418.vf02());
        if (m_menudb8 != nullptr) {
            delete m_menudb8;
            m_menudb8 = nullptr;
        }
        m_next240 = kNextNone;
        if (m_guidedb0 != nullptr) m_guidedb0->SetGuide(kGuidePictureList, 0, 0);
        if (is_changed) {
            m_list250.ResetCursors();
            sub_1404cd670(m_filter568);
            RequestTextures(-1);
            SetState(&DArtIllustViewer::StateLoad);
        } else {
            SetState(&DArtIllustViewer::StateSelect);
        }
    }
}

void DArtIllustViewer::StateSettingStart() {
    if (GetPrevCount() == 0) {
        m_slideshow1430.OpenSetting(&m_optiondd0);
        m_guidedb0->SetGuide(0, 0, 0);
    }
    if (m_slideshow1430.IsSettingStarted()) SetState(&DArtIllustViewer::StateSetting);
}

void DArtIllustViewer::StateSetting() {
    if (sub_140619a00(0x39)) {
        SetState(&DArtIllustViewer::StateSound);
        PlayIndexedMenuSound(0);
        return;
    }
    OggyBase& slideshow = m_slideshow1430;
    if (slideshow.GetMenuFlag2()) {
        m_list250.End();
        sub_14066d7d0(&slideshow);
    } else if (slideshow.IsSuspended()) {
        sub_14066d7d0(&slideshow);
        m_guidedb0->SetGuide(kGuidePictureList, 0, 0);
        m_next240 = kNextNone;
        SetState(&DArtIllustViewer::StateSelect);
        return;
    }
    if (m_list250.IsEndComp()) {
        TitleCmn* title = g_1415681d0->GetTitle();
        if (title != nullptr) title->SetTitleEnd();
        SetState(&DArtIllustViewer::StateSlideshowStart);
    }
}

void DArtIllustViewer::StateSlideshow() {
    if (m_slideshow1430.IsNextRequested()) {
        SetState(&DArtIllustViewer::StateSlideshowLoad);
        return;
    }
    if (!m_slideshow1430.HasStarted()) {
        if (m_slideshow1430.TakeGuideChange()) {
            SetStateMask(kGuideHidden, !m_slideshow1430.IsGuideShown());
            sub_1404d01c0(&m_slideshow_image8d0, 0, 0, m_slideshow1430.GetPicture());
        }
        return;
    }
    int is_changed = 0;
    if (!HasStateMask(kSlideshowShown)) {
        if (!m_slideshow_image8d0.HasStateMask(1)) {
            m_slideshow_image8d0.Open(1);
        } else if (!m_slideshow_image8d0.HasStateMask(2)) {
            m_slideshow_image8d0.SetImageVisible(0);
            is_changed = 1;
            SetStateMask(kSlideshowShown, 1);
        }
    }
    if (sub_140619af0() && !m_slideshow1430.IsGuideHidden() && !m_slideshow1430.IsEnding()) {
        sub_1404cd570(m_slideshow1430.GetPicture(), 0);
        is_changed = 1;
    }
    if (sub_1406195a0() && m_slideshow1430.Stop()) PlayIndexedMenuSound(1);
    if (sub_1406195d0()) {
        m_slideshow1430.ToggleGuide();
    } else if (Common::Pad::FindPadPressed(kAnyButton) >= 0) {
        m_slideshow1430.ShowGuide();
    }
    if (m_slideshow1430.TakeGuideChange()) {
        SetStateMask(kGuideHidden, !m_slideshow1430.IsGuideShown());
        is_changed = 1;
    }
    if (is_changed) {
        const int picture = m_slideshow1430.GetPicture();
        sub_1404d01c0(&m_slideshow_image8d0, 0, 0, picture);
    }
    if (m_slideshow1430.TakeEndNotice()) m_slideshow_image8d0.End();
    if (!m_slideshow1430.IsActive()) SetState(&DArtIllustViewer::StateSlideshowEnd);
}

void DArtIllustViewer::StateSlideshowLoad() {
    RequestTextures(m_slideshow1430.IsActive() ? m_slideshow1430.Next() : m_slideshow1430.Start(m_pictures588));
    SetState(&DArtIllustViewer::StateLoad);
}

void DArtIllustViewer::StateSlideshowEnd() {
    if (GetPrevCount() == 0) {
        m_image5c0.End();
        SetStateMask(kGuideHidden, 0);
        m_slideshow_image8d0.SetStateMask(1, 0);
        m_slideshow1430.StartFade(0);
    }
    if (m_slideshow1430.FinishFade()) {
        TitleCmn* title = g_1415681d0->GetTitle();
        if (title != nullptr) title->SetValueAndTitle(kTitleValue, kTitleId);
        if (m_filters570[m_filter568] == kFilterFavorite) sub_1404cd670(m_filter568);
        m_next240 = kNextNone;
        SetState(&DArtIllustViewer::StateOpen);
    }
}

void DArtIllustViewer::StateSlideshowStart() {
    if (GetPrevCount() == 0) m_slideshow1430.StartFade(1);
    if (m_slideshow1430.FinishFade()) {
        m_image5c0.Open(1);
        m_slideshow_image8d0.SetImageVisible(0);
        SetStateMask(kSlideshowShown, 0);
        SetState(&DArtIllustViewer::StateSlideshowLoad);
    }
}

void DArtIllustViewer::StateClose() {
    if (GetPrevCount() == 0) m_list250.End();
    if (m_list250.IsEndComp()) {
        switch (m_next240) {
            case kNextNone:
                vf12();
                break;
            case kNextPicture:
                SetState(&DArtIllustViewer::StateOpenPicture);
                break;
            default:
                vf12();
                break;
        }
    }
}

void DArtIllustViewer::StateOpen() {
    if (GetPrevCount() == 0) {
        TitleCmn* title = g_1415681d0->GetTitle();
        if (title != nullptr) title->SetValueAndTitle(kTitleValue, kTitleId);
        m_guidedb0->SetGuide(kGuidePictureList, 0, 0);
        if (static_cast<int>(m_pictures588.size()) > 0) sub_1404d0050(GetPicture(m_list250.GetIndex()));
        m_list250.Open(1);
        std::vector<const void*> files;
        for (unsigned int i = 0, count = Battle::GetCharacterFileCount(&m_files540); i < count; ++i) {
            const void* file = Battle::GetLoadedCharacterFile(&m_files540, i);
            if (file != nullptr) files.push_back(file);
        }
        if (files.size() > 0) {
            SetTextures(kTextureSetList, files, -1);
            sub_1404d0620(0, 1);
        } else {
            RequestTextures(-1);
            SetState(&DArtIllustViewer::StateLoad);
            return;
        }
    }
    if (!m_list250.IsWait()) {
        m_list250.SetSearchIconVisible(m_search1418.vf02());
        SetState(&DArtIllustViewer::StateSelect);
    }
}

void DArtIllustViewer::StateSelect() {
    const int count = static_cast<int>(m_pictures588.size());
    if (sub_1406195a0()) {
        PlayIndexedMenuSound(1);
        m_next240 = kNextNone;
        if (m_changed5a0.size() > 0 || m_is_changed5b8 != 0) {
            SetState(&DArtIllustViewer::sub_1404cfab0);
            return;
        }
        SetState(&DArtIllustViewer::StateClose);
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
            sub_1404cd670(filter);
        }
        PlayIndexedMenuSound(4);
        is_page_changed = true;
    } else if (sub_140619a00(0x39)) {
        sub_1404cd2f0();
        m_next240 = kNextOption;
    } else if (sub_140619ac0()) {
        SetState(&DArtIllustViewer::StateSearch);
        return;
    } else if (sub_1406195d0()) {
        if (count <= 0) {
            PlayIndexedMenuSound(2);
        } else {
            m_next240 = kNextPicture;
            PlayIndexedMenuSound(0);
        }
    } else if (sub_140619af0()) {
        if (count <= 0) {
            PlayIndexedMenuSound(2);
        } else if (!HasStateMask(kGuideHidden)) {
            sub_1404cd570(-1, 1);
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
        RequestTextures(-1);
        SetState(&DArtIllustViewer::StateLoad);
        return;
    }
    switch (m_next240) {
        case kNextPicture:
            SetState(&DArtIllustViewer::StateClose);
            break;
        case kNextOption:
            SetState(&DArtIllustViewer::StateOption);
            break;
    }
}

void DArtIllustViewer::StateFilter() {
    if (HasStateMask(kStarted)) {
        const Common::Message::File* message =
            DArtBookResource::GetInstancePtr()->GetMessage(DArtBookResource::kMessageArtBook);
        m_filters570.clear();
        const std::vector<const wchar_t*> texts = [](std::vector<Filter>& filters) {
            filters.clear();
            std::vector<const wchar_t*> texts;
            for (int filter = kFilterAll; filter < static_cast<int>(kFilterCount); ++filter) {
                filters.push_back(static_cast<Filter>(filter));
                texts.push_back(s_filter_texts[filter]);
            }
            return texts;
        }(m_filters570);
        for (const wchar_t* text : texts) {
            m_list250.AddFilterText(message->ResolveTextW(text, 0));
        }
        m_filter568 = m_list250.GetFilter();
        sub_1404cd670(m_filter568);
        m_list250.SetSearchIconVisible(m_search1418.vf02());
        RequestTextures(-1);
        SetState(&DArtIllustViewer::StateWaitTextures);
    }
}

void DArtIllustViewer::RequestTextures(int picture) {
    if (m_next240 == kNextNone) {
        const int count = static_cast<int>(m_pictures588.size());
        if (count == 0) return;
        sub_1404d0620(1, 1);
        sub_140790710()->GetTextureSet(kTextureSetList)->SetCount(0);
        for (int i = 0; i < kTextureCount; ++i) {
            const int index = i + m_list250.GetTopRow() * DArtImageList::kColumnCount;
            if (index < static_cast<int>(m_pictures588.size())) {
                char path[0x100];
                sub_1402ab540(path, sizeof(path), "data/ui/texture/illust_%03d_s.emb", GetPicture(index) + 1);
                Battle::SetCharacterFile(&m_files540, i, path, 0, kFileOption);
            }
        }
        Battle::RequestCharacterFiles(&m_files540);
    } else {
        const int count = static_cast<int>(m_pictures588.size());
        if (count == 0) return;
        sub_1404d01c0(&m_image5c0, 1, 1, -1);
        sub_140790710()->GetTextureSet(kTextureSetPicture)->SetCount(0);
        if (picture < 0) picture = GetPicture(m_list250.GetIndex());
        char path[0x100];
        sub_1402ab540(path, sizeof(path), "data/ui/texture/illust_%03d.emb", picture + 1);
        Battle::SetCharacterFile(&m_picture_files8a0, 0, path, 0, kFileOption);
        Battle::RequestCharacterFiles(&m_picture_files8a0);
    }
}

int DArtIllustViewer::MoveCursor(int command, int with_sound) {
    const int count = static_cast<int>(m_pictures588.size());
    if (count == 0) return 0;
    const int top_row = m_list250.GetTopRow();
    const int index = m_list250.GetIndex();
    m_list250.Move(command, count, with_sound);
    sub_1404d0050(GetPicture(m_list250.GetIndex()));
    if (m_next240 == kNextPicture) return index != m_list250.GetIndex();
    return top_row != m_list250.GetTopRow();
}
} } }
