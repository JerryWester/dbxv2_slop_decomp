#include "XG/Heap.h"
#include "Game/Menu/CharaBg.h"
#include <cstring>
#include "Game/Common/AvatarDataManager.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/ScrFade.h"
#include "Game/Lobby/LobbyCharaEntry.h"

namespace XG {
namespace Game {
namespace Menu {

const int kAvatarId = 0x1000;  // entry of the character table for this figure

// Same views as in EditMenu.cpp.
struct CharaBgParts {
    int unknown00;
    int value04;
    int unknown08;
    short parts0c[10];
    short value20;
    short unknown22[8];
    short colors32[32];
};

struct CharaBgLook {
    CharaBgLook() : valueac(0) {
        for (int i = 0; i < sizeof(parts) / sizeof(parts[0]); ++i) {
            parts[i] = -1;
        }
        value28 = -1;
        std::memset(colors, 0, sizeof(colors));
    }
    int parts[10];
    int value28;
    int colors[32];
    int valueac;
};
static_assert(sizeof(CharaBgLook) == 0xb0, "local of UpdateFigure");

// GUESS: views of the menu scene (Menu::Main), its figures and its camera.
struct CharaBgFigure {
    int sub_14065bb00(int kind);
    void sub_14065cf60(const CharaBgLook* look, int first, int second, int third);
    void sub_14065d790(int first, int second);
};
struct CharaBgScene {
    void SetValues(int first, int second) {
        value38 = first;
        value3c = second;
    }
    void sub_140668580(int chara_id);
    void sub_140668700();
    void sub_140668790();
    CharaBgFigure* sub_140668c10(int figure);
    void sub_140668d30();
    void sub_140669280();
    int sub_140669350();
    void sub_1406695e0(int first, int second);
    void sub_140669700(float x, float y, float z);
    void sub_140669800();
    int sub_1402b53c0();  // folded getter
    unsigned char unknown00[0x38];
    int value38;
    int value3c;
};
extern CharaBgScene* g_1415681d0;

struct CharaBgCamera {
    void sub_140659090(float duration, int figure, int first, int second);
    int sub_140659360();
};
extern CharaBgCamera* g_141587e10;

extern Common::ScrFade* g_141568230;
extern Common::AvatarDataManager* g_141568240;
int sub_14007d030(OggyBase* self, int mask);  // tests the flags at +0x1b4
int sub_14066d5c0(OggyBase* menu);

CharaBg::CharaBg(const CharaBgParam& param)
    : OggyBase(0, 0), m_param1e0(param), m_figure1f8(-1), m_isLookSet1fc(0), m_isCameraSet200(0),
      m_isCameraDirty204(0), m_isFadeOutQueued208(0), m_isFigureKept20c(0) {
    CharaBgScene* scene = g_1415681d0;
    scene->sub_140669280();
    scene->sub_140668d30();
    scene->sub_1406695e0(1, 1);
    scene->SetValues(m_param1e0.m_light00, m_param1e0.m_light04);
    scene->sub_140669700(0.0f, 0.0f, 0.0f);
    SetMenuFlagMask(8, m_param1e0.m_isLoading08);
    sub_14065a640();
}

CharaBg::~CharaBg() {
    if (!m_isFigureKept20c) {
        g_141568240->RemoveEntry(kAvatarId);
        g_1415681d0->sub_140668580(kAvatarId);
    }
    CharaBgScene* scene = g_1415681d0;
    scene->sub_140669700(0.0f, 0.0f, 0.0f);
    scene->SetValues(0, 0);
    scene->sub_140668700();
    scene->sub_140668790();
    SetMenuFlagMask(8, m_param1e0.m_isLoading08);
}

int CharaBg::IsLoaded() const {
    CharaBgScene* scene = g_1415681d0;
    return scene->sub_140669350() && scene->sub_1402b53c0();
}

void CharaBg::Close() {
    if (StartFadeOut()) SetMenuFlagMask(1, 0);
}

void CharaBg::SetShown(int shown) {
    m_param1e0.m_isShown0c = shown;
    if (shown) m_isCameraDirty204 = 1;
}

void CharaBg::vf09(float) {
    CharaBgScene* scene = g_1415681d0;
    if (scene->sub_140669350() && scene->sub_1402b53c0()) {
        if (!sub_14007d030(this, 0x10)) {
            SetMenuFlagMask(0x10, 1);
            SetMenuFlagMask(8, 0);
            scene->sub_140669800();
            scene->sub_140669700(m_param1e0.m_x10, m_param1e0.m_y14, 0.0f);
            Common::ScrFade* fade = g_141568230;
            if (fade->GetEnable() && fade->IsFadeOutFinished()) {
                fade->SetDuration(Common::GetNominalFrameRate() * 0.5f);
                fade->StartFadeIn();
            }
        }
        Common::ScrFade* fade = g_141568230;
        if (fade->GetEnable()) {
            if (fade->IsFadeInFinished()) {
                fade->SetEnable(0);
                if (m_isFadeOutQueued208) {
                    m_isFadeOutQueued208 = 0;
                    StartFadeOut();
                }
            } else if (fade->IsFadeOutFinished()) {
                SetMenuFlagMask(1, 1);
            }
        }
    }
    if (sub_14066d5c0(this)) UpdateFigure();
}

// Starts the fade, or remembers it while another fade is running.
int CharaBg::StartFadeOut() {
    Common::ScrFade* fade = g_141568230;
    if (fade->GetEnable()) {
        if (m_isFadeOutQueued208) return 0;
        m_isFadeOutQueued208 = 1;
        return 1;
    }
    if (!fade->IsFadeInFinished()) return 0;
    fade->SetDuration(Common::GetNominalFrameRate() * 0.2f);
    fade->StartFadeOut();
    fade->SetEnable(1);
    return 1;
}

// Gives the figure its look once it is loaded, then turns the camera to it and
// shows it one frame later.
void CharaBg::UpdateFigure() {
    if (m_figure1f8 < 0) return;
    CharaBgFigure* figure = g_1415681d0->sub_140668c10(m_figure1f8);
    if (figure == nullptr) return;
    if (!figure->sub_14065bb00(1) && !m_isFigureKept20c) {
        m_isLookSet1fc = 0;
        return;
    }
    if (!m_isLookSet1fc) {
        CharaBgLook look;
        Lobby::LobbyCharaEntry entry;
        g_141568240->GetEntry(entry, 0);
        const CharaBgParts& parts = reinterpret_cast<const CharaBgParts&>(entry);
        for (int i = 0; i < sizeof(look.parts) / sizeof(look.parts[0]); ++i) {
            look.parts[i] = parts.parts0c[i];
        }
        look.value28 = parts.value20;
        for (int i = 0; i < sizeof(look.colors) / sizeof(look.colors[0]); ++i) {
            look.colors[i] = parts.colors32[i];
        }
        look.valueac = parts.value04;
        figure->sub_14065cf60(&look, 0, 0, 0);
    }
    m_isLookSet1fc = 1;
    if (!m_param1e0.m_isShown0c) {
        if (figure->sub_14065bb00(2)) figure->sub_14065d790(2, 0);
        return;
    }
    if (!figure->sub_14065bb00(2)) {
        if (!m_isCameraSet200) {
            if (g_141587e10->sub_140659360()) {
                m_isCameraSet200 = 1;
                g_141587e10->sub_140659090(0.0f, m_figure1f8, 1, 1);
                m_isCameraDirty204 = 0;
            }
        } else {
            m_isCameraSet200 = 0;
            figure->sub_14065d790(2, 1);
        }
    } else if (m_isCameraDirty204) {
        m_isCameraDirty204 = 0;
        g_141587e10->sub_140659090(0.0f, m_figure1f8, 1, 1);
    }
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
