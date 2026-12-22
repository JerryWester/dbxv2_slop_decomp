#include "Game/ContontoTV/Screen.h"
#include "Game/Menu/ButtonGuide.h"
#include <math.h>
#include <new>
#include "Afx/IFramework.h"
#include "Eva/EmDrawContext.h"
#include "Game/Common/ScrFade.h"
#include "XG/Heap.h"
#include "XG/Singleton.h"

namespace XG {
namespace Game {
namespace ContontoTV {

// GUESS: fields. The part of the pad state read here.
struct PadState {
    unsigned char unknown00[0x6c];
    unsigned int pressed;  // +0x6c
};

// GUESS: names. Where and how large the programme is drawn.
struct DrawParam {
    Eva::EmDrawContext* ctx;
    float screen_width;
    float screen_height;
    float width;
    float height;
    void* unknown18;
};

class MainSystem;  // Singleton<MainSystem>, the television
void sub_1402fa5d0(MainSystem* self, int arg);
void sub_1402fabb0(MainSystem* self, const DrawParam* param);

int sub_1402ed960();                     // GUESS: the pressed key, negative when none is
int sub_1402ed9e0(unsigned int key);     // key triggered
int sub_1402eda30();
PadState* sub_1402eeec0();
int sub_1402eef80(unsigned int button);  // pad button triggered
int sub_1402ef100();
void sub_140656490(Menu::ButtonGuide* guide, int page, int first, int second);

namespace {
const int kGuidePage = 0x1d;
const float kGuideTime = 5.0f;
const float kFadeTime = 30.0f;
const unsigned int kSubScene = 0x32;

// Black, with a duration of 30.
__forceinline void PrepareFade() {
    Common::ScrFade::GetInstancePtr()->SetEnable(1);
    Common::ScrFade::Color color;
    color.rgba = 0xff000000;
    Common::ScrFade::GetInstancePtr()->SetColor(color);
    Common::ScrFade::GetInstancePtr()->SetDuration(kFadeTime);
}
}  // namespace

Screen::Screen() : m_guide(nullptr), m_guide_time(0.0f), m_phase(kPhase_Idle), m_fade_sub_scene(0), m_fade_user(0) {}

inline Screen::~Screen() {
    if (m_guide) {
        delete m_guide;
        m_guide = nullptr;
    }
}

__forceinline void Screen::DeleteGuide() {
    if (m_guide) {
        delete m_guide;
        m_guide = nullptr;
    }
}

__forceinline void Screen::ShowGuide(int page) {
    if (m_guide) sub_140656490(m_guide, page, 0, 0);
}

__forceinline void Screen::ChangePhase(int phase) {
    switch (phase) {
    case kPhase_Open:
        SetState(&Screen::StateOpen);
        break;
    case kPhase_Close:
        SetState(&Screen::StateClose);
        break;
    case kPhase_Idle:
        SetState(nullptr);
        break;
    default:
        return;
    }
    SetStep(0);
    m_phase = phase;
}

void Screen::Reset() {
    this->~Screen();
    new (this) Screen;
}

// This unit is built with /Ob2 so that Reset inlines the constructor, which the
// game also has out of line; StateClose does call SetPhase.
__declspec(noinline) void Screen::SetPhase(int phase) { ChangePhase(phase); }

void Screen::Open() {
    DeleteGuide();
    m_guide = new (nullptr, -1, nullptr) Menu::ButtonGuide;
    m_fade_sub_scene = Common::ScrFade::GetInstancePtr()->GetSubScene();
    m_fade_user = Common::ScrFade::GetInstancePtr()->GetPriorityUser();
    Common::ScrFade::GetInstancePtr()->SetSubScene(kSubScene);
    Common::ScrFade::GetInstancePtr()->SetPriorityUser(0xfffff);
    ChangePhase(kPhase_Open);
}

void Screen::Close() { ChangePhase(kPhase_Close); }

void Screen::Update(float elapsed) {
    SingleBase::Update();
    float time = m_guide_time - elapsed;
    m_guide_time = time > 0.0f ? time : 0.0f;
    if (m_guide) m_guide->vf09(elapsed);
}

void Screen::Draw(Eva::EmDrawContext* ctx) {
    int covered = GetStep() > 3;
    switch (m_phase) {
    case kPhase_Open:
        if (!covered) return;
        break;
    case kPhase_Close:
        if (covered) return;
        break;
    default:
        return;
    }

    Eva::EmGeDeviceContext* device = ctx->GetGeDeviceContext();
    device->PushPriority();
    device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
    device->SetPrioritySubScene(kSubScene);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0xd));
    device->SetPriorityUser(0);
    device->ApplyPriority();

    Afx::IFramework* framework = Afx::IFramework::GetInstance();
    int viewport_width = framework->GetViewportWidth();
    int viewport_height = framework->GetViewportHeight();
    float screen_width = static_cast<float>(framework->GetScreenWidth());
    float screen_height = static_cast<float>(framework->GetScreenHeight());
    float left;
    float top;
    float right;
    float bottom;
    int mode = framework->vf27(0);
    if (mode == 2) {
        left = 0.0f;
        top = 0.0f;
        right = screen_width;
        bottom = screen_height;
    } else if (mode == 1) {
        left = 0.0f;
        top = screen_height * 0.125f;
        right = screen_width;
        bottom = screen_height * 0.875f;
    } else if (mode == 3) {
        left = 0.0f;
        top = screen_height * 0.05f;
        right = screen_width;
        bottom = screen_height * 0.95f;
    } else if (viewport_height * 16 >= viewport_width * 9) {
        left = 0.0f;
        top = (screen_height - screen_width * 0.5625f) * 0.5f;
        right = screen_width;
        bottom = screen_height - top;
    } else {
        left = (screen_width - screen_height * 1.7778f) * 0.5f;
        top = 0.0f;
        right = screen_width - left;
        bottom = screen_height;
    }

    DrawParam param;
    param.ctx = ctx;
    param.screen_width = screen_width;
    param.screen_height = screen_height;
    param.width = fabsf(left - right);
    param.height = fabsf(top - bottom);
    param.unknown18 = nullptr;
    sub_1402fabb0(Singleton<MainSystem>::GetInstancePtr(), &param);
    if (m_guide) m_guide->vf11(ctx);

    device->PopPriority();
    device->ApplyPriority();
}

int Screen::GetCurrentStep() const { return GetStep(); }

int Screen::IsClosed() const {
    if (m_phase == kPhase_Open) return 0;
    if (m_phase == kPhase_Close && GetStep() != 9) return 0;
    return 1;
}

int Screen::IsCovering() const {
    return (m_phase == kPhase_Open && GetStep() >= 3) || (m_phase == kPhase_Close && GetStep() < 4);
}

void Screen::StateOpen() {
    switch (GetStep()) {
    case 0:
        SetStep(1);
        break;
    case 1:
    case 2:
        UpdateFadeOut();
        break;
    case 3:
        SetStep(4);
        break;
    case 4:
    case 5:
        UpdateFadeIn();
        break;
    case 6:
        if (m_guide && !m_guide->vf07()) break;
        m_guide_time = 0.0f;
        SetStep(8);
        break;
    case 7:
        if (m_guide_time <= 0.0f) {
            ShowGuide(0);
            SetStep(8);
            break;
        }
        if (sub_1402ef100() || sub_1402eda30()) {
            ShowGuide(0);
            m_guide_time = 0.0f;
            SetStep(9);
        }
        if (sub_1402eef80(0x80000) || sub_1402ed9e0(0xcf)) {
            ShowGuide(0);
            m_guide_time = 0.0f;
            sub_1402fa5d0(Singleton<MainSystem>::GetInstancePtr(), 0);
        }
        break;
    case 8: {
        int key = sub_1402ed960() >= 0;
        if ((sub_1402eeec0()->pressed & 0xfff0000) || key) {
            ShowGuide(kGuidePage);
            m_guide_time = kGuideTime;
            SetStep(7);
        }
        break;
    }
    }
}

void Screen::StateClose() {
    switch (GetStep()) {
    case 0:
        SetStep(1);
        break;
    case 1:
    case 2:
        UpdateFadeOut();
        break;
    case 3:
        SetStep(4);
        break;
    case 4:
    case 5:
        UpdateFadeIn();
        break;
    case 6:
        SetStep(9);
        break;
    case 9:
        Common::ScrFade::GetInstancePtr()->SetSubScene(m_fade_sub_scene);
        Common::ScrFade::GetInstancePtr()->SetPriorityUser(m_fade_user);
        DeleteGuide();
        SetPhase(kPhase_Idle);
        break;
    }
}

void Screen::UpdateFadeOut() {
    switch (GetStep()) {
    case 1:
        PrepareFade();
        Common::ScrFade::GetInstancePtr()->StartFadeOut();
        SetStep(2);
        break;
    case 2:
        if (Common::ScrFade::GetInstancePtr()->GetMode() != 1 ||
            Common::ScrFade::GetInstancePtr()->IsFadeOutFinished()) {
            SetStep(3);
        }
        break;
    }
}

void Screen::UpdateFadeIn() {
    switch (GetStep()) {
    case 4:
        PrepareFade();
        Common::ScrFade::GetInstancePtr()->StartFadeIn();
        SetStep(5);
        break;
    case 5:
        if (Common::ScrFade::GetInstancePtr()->GetMode() != 0 ||
            Common::ScrFade::GetInstancePtr()->IsFadeInFinished()) {
            SetStep(6);
        }
        break;
    }
}

}  // namespace ContontoTV
}  // namespace Game
}  // namespace XG
