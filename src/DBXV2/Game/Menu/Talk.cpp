#include "XG/Heap.h"
#include "Game/Menu/Talk.h"
#include "Afx/IFramework.h"
#include "Eva/EmCanvas.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmDrawUtil.h"
#include "Eva/EmTexture.h"
#include "Eva/EmTextureContainer.h"
#include "Game/Common/PortraitManager.h"
#include "Game/Sound/Handle.h"
#include "Game/Sprite/Sprite.h"
#include "Game/Sprite/System.h"
#include "RenderPass/RenderPass.h"
#include <cstring>

// The strings use the shared out-of-line assign(const wchar_t*) (0x140158980).
namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
}

namespace XG { namespace Game {
extern void* g_1415681c0;  // battle system

namespace Menu {
extern void* g_1415681d0;  // menu service
extern const int g_menu_event_cues_1410e0b28[];

int sub_14007d030(OggyBase* self, int mask);  // tests the flags at +0x1b4
int sub_14066d5d0(OggyBase* self);
int sub_1403613f0(void* handle, int cue, int priority, int mode, int unused, int flags);
// Names of the characters.
void* sub_140668cb0(void* service);
const wchar_t* sub_140678360(void* names, int chara, int costume);
const wchar_t* sub_1406786f0(void* names, const wchar_t* key);

using Common::Message::TextDraw;
using Common::Message::TextParam;

enum {
    kSpriteWindow = 0,
    kSpriteShadow = 1,
    kSpriteName = 2,
    kSpriteText = 3,
    kSpriteChoice = 4,
    kSpriteChoiceMove = 9,
    kSpriteChoiceText = 14,
    kSpriteWindowMove = 16,
    kSpriteFace = 17,
    kSpriteNextPage = 18
};
enum { kTextName = 0, kTextMessage = 1, kTextChoice = 2 };
enum { kPartChoiceWindow = 8, kPartChoiceNormal = 9, kPartChoiceSelected = 10, kPartChoiceDecided = 11 };
enum { kWaitFrames = 30 };

static const int kChoiceMoveParts[Talk::kChoiceCount] = {18, 19, 20, 21, 22};

__forceinline void RestartSprite(Sprite::Sprite* sprite) {
    if (sprite) {
        sprite->SetFrame(0.0f);
        sprite->SetPaused(0);
        sprite->SetVisible(1);
    }
}

__forceinline void HideSprite(Sprite::Sprite* sprite) {
    if (sprite) {
        sprite->SetPaused(1);
        sprite->SetVisible(0);
    }
}

Talk::Talk()
    : OggyBaseSe(0, 0), m_selected2d4(0), m_phase2d8(0), m_offset2e0(Eva::EmMathConst::vZero),
      m_position2f0(Eva::EmMathConst::vZero), m_scale300(Eva::EmMathConst::vOne), m_color310(Eva::EmMathConst::cOne),
      m_face_position3c0(Eva::EmMathConst::vZero), m_page3d0(0), m_page_count3d4(1), m_chara3d8(-1),
      m_choice_count3dc(-1), m_face760(-1), m_faces768(nullptr), m_portrait770(-1), m_wait790(0),
      m_hide_window794(0) {
    std::memset(m_sprites1f0, 0, sizeof(m_sprites1f0));
    std::memset(m_parts288, 0, sizeof(m_parts288));
    std::memset(m_is_visible728, 0, sizeof(m_is_visible728));
    std::memset(m_has_text744, 0, sizeof(m_has_text744));
    Talk::vf03();
}

inline Talk::~Talk() { Talk::vf04(); }

inline void Talk::vf03() {
    vf04();
    Reset();
    int* part = m_parts288;
    for (int i = 0; i < kSpriteCount; ++i) *part++ = -1;
    m_samplers778.Initialize(1);
    m_samplers778.CreateSampler(0, static_cast<Eva::EmTextureAddress>(3), static_cast<Eva::EmTextureAddress>(3),
                                static_cast<Eva::EmTextureFilter>(2), static_cast<Eva::EmTextureFilter>(2),
                                static_cast<Eva::EmTextureFilter>(2));
}

inline void Talk::vf04() {
    m_samplers778.Finalize();
    for (int i = 0; i < kTextCount; ++i) {
        if (m_text_draws4c0[i].HasSlot()) m_text_draws4c0[i].ReleaseSlot();
    }
    for (int i = 0; i < kSpriteCount; ++i) {
        if (m_sprites1f0[i]) {
            delete m_sprites1f0[i];
            m_sprites1f0[i] = nullptr;
        }
    }
}

void Talk::CallTextCb5c0(int index) { m_text_draws4c0[index].CallCb5c0(); }

// A color of four bytes in the order of a packed 0xAARRGGBB value.
struct PackedColor {
    PackedColor(unsigned char r_, unsigned char g_, unsigned char b_, unsigned char a_) {
        r = r_;
        g = g_;
        b = b_;
        a = a_;
    }
    operator unsigned int() const { return value; }
    union {
        unsigned int value;
        struct {
            unsigned char b, g, r, a;
        };
    };
};

void Talk::DrawFace(Eva::EmDrawContext* context) {
    if (sub_14007d030(this, 1) || HasStateMask(kMaskHidden)) return;
    if (!m_sprites1f0[kSpriteWindow]->IsVisible() || m_parts288[kSpriteFace] < 0) return;
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    if (!device || !m_sprites1f0[kSpriteFace]) return;
    Eva::EmTextureContainer* masks = static_cast<Eva::EmTextureContainer*>(m_sprites1f0[kSpriteFace]->GetAuxiliary());
    if (!masks) return;

    void* face;
    Eva::EmTexture* mask;
    float left;
    float top;
    float width;
    float height;
    if (m_faces768) {
        if (m_face760 < 0 || m_faces768->GetSize() <= m_face760) return;
        Eva::EmTexture* texture = m_faces768->GetTexture(m_face760);
        if (!texture) return;
        face = texture->GetRawTexture();
        if (!face) return;
        mask = masks->GetTexture(0);
        if (!mask) return;
        width = 256.0f;
        unsigned int mask_width = 0;
        unsigned int mask_height = 0;
        mask->GetPixelSize(&mask_width, &mask_height);
        height = mask_height * width / mask_width;
        left = width * -0.5f;
        top = height * -0.5f;
    } else {
        if (m_portrait770 == -1 || !g_1415681c0 || !Common::PortraitManager::GetInstancePtr()) return;
        const Common::PortraitData portrait =
            Common::PortraitManager::GetInstancePtr()->GetPortraitCanvasUV(m_portrait770);
        if (portrait.canvas == 0xffffffff) return;
        Eva::EmCanvas* canvas = Eva::EmCanvasPortfolio::GetInstance()->GetCanvas(portrait.canvas);
        if (!canvas) return;
        face = canvas->GetTextureBuffer();
        if (!face) return;
        mask = masks->GetTexture(1);
        if (!mask) return;
        width = 512.0f;
        unsigned int mask_width = 0;
        unsigned int mask_height = 0;
        mask->GetPixelSize(&mask_width, &mask_height);
        height = mask_height * width / mask_width;
        left = width * -0.75f;
        top = height * -0.25f;
    }

    context->SetCommonMaterial(RenderPass::GetTechIndex(static_cast<RenderPass::RenderTechniqueId>(0xb6)));
    context->ApplyCommonMaterial(3);
    context->SetMaterialEnable(0);
    GE::Blend old_blend;
    old_blend.value = 0x1220122;
    device->GetBlendState(0, old_blend);
    device->SetAlphaTestState(0);
    device->ApplyAlphaTestState();
    GE::Blend blend;
    blend.value = 0x6250625;
    device->SetBlendState(0, blend);
    device->ApplyBlendState(0);
    device->SetTexture(0, face);
    device->SetTexture(1, mask->GetRawTexture());
    m_samplers778.SetSampler(context, 0, 0, static_cast<GE::ShaderStage>(4));
    m_samplers778.SetSampler(context, 1, 0, static_cast<GE::ShaderStage>(4));

    const float x = m_position2f0.x + m_offset2e0.x + m_face_position3c0.x + left;
    const float y = m_position2f0.y + m_offset2e0.y + m_face_position3c0.y + top;
    Eva::EmRectFloat rect(x, y, x + width, y + height);
    const Afx::ScreenInfo screen = *Afx::IFramework::GetInstance()->DoGetScreenInfo(0);
    const float scale_x = screen.client_width * (1.0f / 1280.0f);
    const float scale_y = screen.client_height * (1.0f / 720.0f);
    rect.left *= scale_x;
    rect.right *= scale_x;
    rect.top *= scale_y;
    rect.bottom *= scale_y;
    const Eva::EmRectFloat uv(0.0f, 0.0f, 1.0f, 1.0f);
    const Eva::EmRectColor colors(PackedColor(255, 255, 255, static_cast<unsigned int>(m_color310.a * 255.0f)),
                                  PackedColor(255, 255, 255, static_cast<unsigned int>(m_color310.a * 255.0f)),
                                  PackedColor(255, 255, 255, static_cast<unsigned int>(m_color310.a * 255.0f)),
                                  PackedColor(255, 255, 255, static_cast<unsigned int>(m_color310.a * 255.0f)));
    Eva::EmDrawUtil::SetVertexDeclaration(context, Eva::EMDU_VERTEX_PCT);
    Eva::EmDrawUtil::ApplyMatrix2D(context);
    Eva::EmDrawUtil::DrawFillRect2DBase(context, rect, uv, colors, 0.0f);
    device->SetBlendState(0, blend);
    device->ApplyBlendState(0);
    context->SetMaterialEnable(1);
}

void Talk::DrawMessage(Eva::EmDrawContext* context) {
    if (sub_14007d030(this, 1) || HasStateMask(kMaskHidden)) return;
    for (int i = 0; i < kTextCount; ++i) {
        if (m_is_visible728[i] && m_has_text744[i] && m_text_draws4c0[i].HasSlot())
            m_text_draws4c0[i].CallCb690(reinterpret_cast<std::uintptr_t>(context));
    }
}

void Talk::DrawSprites(Eva::EmDrawContext* context) {
    if (sub_14007d030(this, 1) || HasStateMask(kMaskHidden)) return;
    for (int i = 0; i < kSpriteCount; ++i) {
        Sprite::Sprite* sprite = m_sprites1f0[i];
        const int part = m_parts288[i];
        if (!sprite || part < 0) continue;
        Eva::EmVector position = m_offset2e0;
        float alpha = 1.0f;
        switch (i) {
        case kSpriteWindow:
            if (m_hide_window794) continue;
            break;
        case kSpriteShadow:
        case kSpriteName:
        case kSpriteText:
        case kSpriteChoiceText:
        case kSpriteChoiceText + 1:
            continue;
        case kSpriteNextPage:
            position = position + m_position2f0;
            alpha = m_color310.a;
            break;
        default: {
            int choice = 0;
            if (i >= kSpriteChoice && i < kSpriteChoiceMove) choice = i - kSpriteChoice;
            position = position + m_choice_positions320[choice];
            alpha = m_choice_colors370[choice].a;
            break;
        }
        }
        sprite->DrawSimple(part, -1.0f, &position.x, alpha, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, nullptr, -1.0f, -1.0f, -1.0f,
                           nullptr, 0);
    }
}

void Talk::Close() {
    if (!IsSuspended()) SetStateMask(kMaskClose, 1);
}

int Talk::GetPage() const { return m_page3d0; }
int Talk::GetSelected() {
    if (!GetMenuFlag2()) return -1;
    return m_selected2d4;
}
int Talk::GetPhase() const { return m_phase2d8; }

void Talk::Reset() {
    m_selected2d4 = 0;
    m_phase2d8 = kPhaseClosed;
    m_position2f0 = Eva::EmMathConst::vZero;
    m_color310 = Eva::EmMathConst::cOne;
    m_scale300 = Eva::EmMathConst::vOne;
    m_page3d0 = 0;
    m_page_count3d4 = 1;
    m_chara3d8 = -1;
    SetMenuFlagMask(1, 0);
    SetMenuFlagMask(4, 0);
    SetMenuFlagMask(2, 0);
    ClearStateFlags();
    m_offset2e0 = Eva::EmMathConst::vZero;
    m_face_position3c0 = Eva::EmMathConst::vZero;
    m_faces768 = nullptr;
    m_face760 = -1;
    m_portrait770 = -1;
    for (std::size_t i = 0; i < kTextCount; ++i) {
        m_is_visible728[i] = 0;
        m_has_text744[i] = 0;
    }
    m_choice_count3dc = 0;
    m_hide_window794 = 0;
    m_saved_x798 = 0.0f;
}

__forceinline bool operator==(const Eva::EmVector& a, const Eva::EmVector& b) {
    return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
}

void Talk::PlaceText(TextDraw* text) {
    float alpha = m_color310.a;
    Eva::EmVector position;
    if (HasStateMask(kMaskHidden)) {
        alpha = 0.0f;
    } else {
        position = m_offset2e0;
        position = position + m_position2f0;
        if (position == Eva::EmMathConst::vZero) alpha = 0.0f;
    }
    position = m_position2f0;
    position = position + m_offset2e0;
    PlaceTextOnSprite(text, kSpriteText, position, alpha, m_scale300, 1.0f);
}

void Talk::SetText(const wchar_t* text) { SetTextAt(kTextMessage, text, false); }

void Talk::SetChoice(int index, const wchar_t* text) {
    if (index >= 0 && m_choice_count3dc > index) SetTextAt(index + kTextChoice, text, true);
}

void Talk::BindSprite(int index, Eva::IEmSpriteContainer* sprites, Eva::EmTextureContainer* textures) {
    if (m_sprites1f0[index]) return;
    Sprite::Sprite* sprite = XG_NEW Sprite::Sprite();
    sprite->Bind(sprites, textures);
    sprite->SetFrame(0.0f);
    sprite->SetPaused(1);
    sprite->SetVisible(0);
    m_sprites1f0[index] = sprite;
    ConfigureText(&m_text_draws4c0[kTextName], kSpriteName, L"", 4, 0, 0, 0);
    ConfigureText(&m_text_draws4c0[kTextMessage], kSpriteText, L"", 0, 0, 1, 1);
    for (int i = 0; i < kChoiceCount; ++i) {
        TextDraw& text = m_text_draws4c0[kTextChoice + i];
        ConfigureText(&text, kSpriteText, L"", 0, 0, 0, 0);
        TextParam* param = text.GetParam();
        param->SetWidth(540.0f);
        text.RefreshParameters();
    }
}

void Talk::Start(int page_count, int style, int chara, int costume, int choice_count, int no_cancel, const wchar_t* name,
                 Eva::EmTextureContainer* faces, int face, int portrait, int hide_name, int hide_window) {
    Reset();
    m_phase2d8 = kPhaseOpening;
    m_page_count3d4 = page_count;
    if (!name) name = sub_140678360(sub_140668cb0(g_1415681d0), chara, costume);
    if (hide_name || hide_window) name = L"";
    if (style == 6) name = sub_1406786f0(sub_140668cb0(g_1415681d0), L"chara_event_000");
    if (m_chara3d8 != chara || m_texts3e0[kTextName].empty() || m_texts3e0[kTextName] != name) {
        m_chara3d8 = chara;
        SetTextAt(kTextName, name, false);
    }
    switch (style) {
    case 0:
    case 5:
    case 6:
        m_parts288[kSpriteWindow] = 0;
        m_parts288[kSpriteShadow] = -1;
        m_parts288[kSpriteName] = 3;
        m_parts288[kSpriteText] = 4;
        for (std::size_t i = 0; i < kChoiceCount; ++i) {
            m_parts288[kSpriteChoice + i] = -1;
            m_parts288[kSpriteChoiceMove + i] = -1;
        }
        m_parts288[kSpriteChoiceText] = -1;
        m_parts288[kSpriteChoiceText + 1] = -1;
        m_parts288[kSpriteWindowMove] = 7;
        m_parts288[kSpriteFace] = 5;
        m_parts288[kSpriteNextPage] = -1;
        m_choice_count3dc = 0;
        break;
    case 1:
        m_parts288[kSpriteWindow] = 2;
        m_parts288[kSpriteShadow] = -1;
        m_parts288[kSpriteName] = 3;
        m_parts288[kSpriteText] = 4;
        for (std::size_t i = 0; i < kChoiceCount; ++i) {
            m_parts288[kSpriteChoice + i] = -1;
            m_parts288[kSpriteChoiceMove + i] = -1;
        }
        m_parts288[kSpriteChoiceText] = -1;
        m_parts288[kSpriteChoiceText + 1] = -1;
        m_parts288[kSpriteWindowMove] = 7;
        m_parts288[kSpriteFace] = 5;
        m_parts288[kSpriteNextPage] = -1;
        m_choice_count3dc = 0;
        break;
    case 2:
    case 3:
        m_parts288[kSpriteWindow] = kPartChoiceWindow;
        m_parts288[kSpriteShadow] = -1;
        m_parts288[kSpriteName] = 13;
        m_parts288[kSpriteText] = 14;
        for (int i = 0; i < kChoiceCount; ++i) {
            m_parts288[kSpriteChoice + i] = kPartChoiceNormal;
            m_parts288[kSpriteChoiceMove + i] = i < choice_count ? kChoiceMoveParts[kChoiceCount - choice_count + i] : -1;
        }
        m_parts288[kSpriteChoiceText] = 15;
        m_parts288[kSpriteChoiceText + 1] = 16;
        m_parts288[kSpriteWindowMove] = 17;
        m_parts288[kSpriteFace] = -1;
        m_parts288[kSpriteNextPage] = 12;
        m_choice_count3dc = choice_count;
        m_hide_window794 = hide_window;
        break;
    }
    SetStateMask(kMaskStart, 1);
    SetStateMask(kMaskNoCancel, no_cancel);
    m_faces768 = faces;
    m_face760 = face;
    m_portrait770 = portrait;
}

void Talk::vf09(float) {
    if (IsSuspended()) return;
    if (HasStateMask(kMaskStart)) {
        RestartSprite(m_sprites1f0[kSpriteWindow]);
        for (int i = 0; i < kChoiceCount; ++i) {
            Sprite::Sprite* sprite = m_sprites1f0[kSpriteChoice + i];
            if (sprite) {
                sprite->SetFrame(0.0f);
                sprite->SetPaused(1);
                sprite->SetVisible(0);
            }
        }
        Sprite::Sprite* move = m_sprites1f0[kSpriteWindowMove];
        if (move) {
            move->SetFrame(0.0f);
            move->SetPaused(0);
        }
        m_is_visible728[kTextMessage] = 1;
        m_is_visible728[kTextName] = 1;
        for (int i = 0; i < kChoiceCount; ++i) m_is_visible728[kTextChoice + i] = 0;
        m_phase2d8 = kPhaseOpening;
        SetStateMask(kMaskStart, 0);
    }
    for (int i = 0; i < kSpriteCount; ++i) {
        if (m_sprites1f0[i]) m_sprites1f0[i]->UpdateFrame();
    }
    Sprite::Sprite* move = m_sprites1f0[kSpriteWindowMove];
    if (move) {
        if (m_parts288[kSpriteWindowMove] >= 0) {
            const float frame = move->GetFrameFloat();
            Sprite::sub_140365d00(&m_position2f0, &m_color310, &m_scale300, nullptr, move, m_parts288[kSpriteWindowMove],
                                  frame, frame, frame, 0);
        }
        Sprite::Sprite* face = m_sprites1f0[kSpriteFace];
        if (face && m_parts288[kSpriteFace] >= 0) {
            Sprite::sub_140365d00(&m_face_position3c0, nullptr, nullptr, nullptr, face, m_parts288[kSpriteFace],
                                  move->GetFrameFloat(), 0.0f, 0.0f, 0);
        }
    }
    switch (m_phase2d8) {
    case kPhaseOpening:
        UpdateOpening();
        break;
    case kPhaseOpen:
        UpdateOpen();
        break;
    case kPhaseClosing: {
        Sprite::Sprite* window = m_sprites1f0[kSpriteWindowMove];
        if (!window) break;
        Eva::EmVector position = m_position2f0;
        position = position + m_offset2e0;
        RefreshText(&m_text_draws4c0[kTextName], kSpriteName, position, m_color310.a, m_scale300,
                    0.8f);
        position = m_position2f0;
        position = position + m_offset2e0;
        RefreshText(&m_text_draws4c0[kTextMessage], kSpriteText, position, m_color310.a,
                    m_scale300, 1.0f);
        if (window->GetFrameFloat() >= 119.0f) {
            m_phase2d8 = kPhaseClosed;
            HideSprite(m_sprites1f0[kSpriteWindow]);
            HideSprite(m_sprites1f0[kSpriteShadow]);
            for (std::size_t i = 0; i < kTextCount; ++i) m_texts3e0[i].erase(0);
            SetMenuFlagMask(1, 1);
        }
        break;
    }
    }
}

__forceinline int Talk::IsSelectable() const {
    if (m_choice_count3dc <= 0) return 0;
    if (m_phase2d8 != kPhaseOpen) return 0;
    if (m_page3d0 < m_page_count3d4 - 1) return 0;
    for (int i = 0; i < kChoiceCount; ++i) {
        if (m_parts288[kSpriteChoice + i] == kPartChoiceDecided) return 0;
    }
    return 1;
}

void Talk::SelectChoice(int index) {
    if (!IsSelectable()) return;
    const int previous = m_selected2d4;
    if (static_cast<unsigned int>(previous) < static_cast<unsigned int>(m_choice_count3dc)) {
        m_parts288[kSpriteChoice + previous] = kPartChoiceNormal;
        RestartSprite(m_sprites1f0[kSpriteChoice + previous]);
        const int text = m_selected2d4 + kTextChoice;
        if (!m_texts3e0[text].empty()) {
            m_text_draws4c0[text].CallCce80(reinterpret_cast<std::uintptr_t>(m_texts3e0[text].c_str()));
            m_has_text744[text] = 1;
        }
    }
    if (static_cast<unsigned int>(index) < static_cast<unsigned int>(m_choice_count3dc)) {
        m_parts288[kSpriteChoice + index] = kPartChoiceSelected;
        RestartSprite(m_sprites1f0[kSpriteChoice + index]);
        const int text = index + kTextChoice;
        if (!m_texts3e0[text].empty()) {
            std::wstring markup = L"<font color=\"#000000\">";
            markup += m_texts3e0[text];
            markup += L"</font>";
            m_text_draws4c0[text].CallCce80(reinterpret_cast<std::uintptr_t>(markup.c_str()));
            m_has_text744[text] = 1;
        }
    }
    m_selected2d4 = static_cast<unsigned int>(index) < static_cast<unsigned int>(m_choice_count3dc) ? index : -1;
}

inline void Talk::ConfigureText(TextDraw* text, int sprite, const wchar_t* value, unsigned int kind, unsigned int word28,
                                unsigned int word74, unsigned int fallback_value) {
    if (text->HasSlot() || !m_sprites1f0[sprite]) return;
    text->ConfigureTextSlot(kind, value, 1, 0, fallback_value, word74, 0);
    TextParam* param = text->GetParam();
    param->SetWidth(word74 ? 660.0f : 1024.0f);
    param->SetHeight(32.0f);
    param->SetWord30(0);
    param->SetWord28(word28);
    param->SetWord2c(0);
    RefreshText(text, sprite, Eva::EmMathConst::vZero, 1.0f, Eva::EmMathConst::vOne, 1.0f);
}

int Talk::IsWaiting() { return !sub_14066d5d0(this) || m_wait790 < kWaitFrames; }

void Talk::PlaceTextOnSprite(TextDraw* text, int sprite_index, const Eva::EmVector& position, float alpha,
                             const Eva::EmVector& scale, float size) {
    if (!text->HasSlot()) return;
    Sprite::Sprite* sprite = m_sprites1f0[sprite_index];
    const int part = m_parts288[sprite_index];
    Eva::EmVector sprite_position = Eva::EmMathConst::vZero;
    Eva::EmColor sprite_color = Eva::EmMathConst::cOne;
    Eva::EmVector sprite_scale = Eva::EmMathConst::vOne;
    if (sprite && part >= 0) {
        const float frame = sprite->GetFrameFloat();
        Sprite::sub_140365d00(&sprite_position, &sprite_color, &sprite_scale, nullptr, sprite, part, frame, frame, frame,
                              0);
    }
    TextParam* param = text->GetParam();
    int width = 1024;
    const float scale_x = sprite_scale.x * scale.x * size;
    const float scale_y = sprite_scale.y * scale.y * size;
    const float text_alpha = sprite_color.a * alpha;
    if (text->GetEntryWord74()) width = 660;
    float x = sprite_position.x + position.x;
    const float y = sprite_position.y + position.y - sprite_scale.y * 32.0f;
    switch (param->GetWord28()) {
    case 1:
        x -= width / 2;
        break;
    case 2:
        x -= width;
        break;
    }
    param->SetFloat08(x);
    param->SetFloat0c(y);
    param->SetFloat1c(scale_x);
    param->SetFloat20(scale_y);
    param->SetFloat24(text_alpha);
}

inline void Talk::SetTextAt(int index, const wchar_t* text, bool plain) {
    if (index >= kTextCount || !text) return;
    m_texts3e0[index].assign(text);
    if (plain)
        m_text_draws4c0[index].CallCce80(reinterpret_cast<std::uintptr_t>(m_texts3e0[index].c_str()));
    else
        m_text_draws4c0[index].SetHtmlText(m_texts3e0[index].c_str());
    m_has_text744[index] = !m_texts3e0[index].empty();
}

void Talk::StartClosing() {
    Sprite::Sprite* window = m_sprites1f0[kSpriteWindow];
    if (window) {
        window->SetFrame(110.0f);
        window->SetPaused(0);
    }
    Sprite::Sprite* move = m_sprites1f0[kSpriteWindowMove];
    if (move) {
        move->SetFrame(110.0f);
        move->SetPaused(0);
    }
    for (int i = 0; i < kChoiceCount; ++i) {
        HideSprite(m_sprites1f0[kSpriteChoice + i]);
        m_is_visible728[kTextChoice + i] = 0;
    }
    if (m_parts288[kSpriteNextPage] >= 0) HideSprite(m_sprites1f0[kSpriteNextPage]);
    m_phase2d8 = kPhaseClosing;
}

int Talk::UpdateChoices() {
    if (!sub_14066d5d0(this) || m_wait790 < kWaitFrames) {
        ++m_wait790;
        if (sub_14066d5d0(this) && m_wait790 >= kWaitFrames) SelectChoice(0);
    }
    int is_finished = 0;
    for (int i = 0; i < kChoiceCount; ++i) {
        Sprite::Sprite* sprite = m_sprites1f0[kSpriteChoice + i];
        if (!sprite) continue;
        if (m_texts3e0[kTextChoice + i].empty()) {
            m_is_visible728[kTextChoice + i] = 0;
            sprite->SetVisible(0);
            sprite->SetPaused(1);
            continue;
        }
        m_is_visible728[kTextChoice + i] = 1;
        sprite->SetVisible(1);
        Sprite::Sprite* move = m_sprites1f0[kSpriteChoiceMove + i];
        if (move) {
            const float frame = move->GetFrameFloat();
            if (m_parts288[kSpriteChoiceMove + i] != kPartChoiceDecided && frame > 9.0f && frame < 110.0f)
                move->SetPaused(1);
            if (m_parts288[kSpriteChoiceMove + i] >= 0) {
                Sprite::sub_140365d00(&m_choice_positions320[i], &m_choice_colors370[i], nullptr, nullptr, move,
                                      m_parts288[kSpriteChoiceMove + i], frame, frame, 0.0f, 0);
            }
        }
        const int selected = m_selected2d4;
        RefreshText(&m_text_draws4c0[kTextChoice + i],
                    kSpriteChoiceText + (selected != i), m_choice_positions320[i] + m_offset2e0, m_choice_colors370[i].a, Eva::EmMathConst::vOne, 1.0f);
        if (m_selected2d4 == i && m_parts288[kSpriteChoice + i] == kPartChoiceDecided &&
            sprite->IsFinished(kPartChoiceDecided, -1.0f))
            is_finished = 1;
    }
    return is_finished;
}

void Talk::UpdateOpen() {
    const int is_decided = HasStateMask(kMaskDecide);
    const int is_canceled = HasStateMask(kMaskCancel);
    const int is_next_page = HasStateMask(kMaskNextPage);
    const int is_previous = HasStateMask(kMaskPrevious);
    const int is_next = HasStateMask(kMaskNext);
    SetStateMask(kMaskDecide, 0);
    SetStateMask(kMaskCancel, 0);
    SetStateMask(kMaskPrevious, 0);
    SetStateMask(kMaskNext, 0);
    SetStateMask(kMaskNextPage, 0);
    if (m_position2f0.x != m_saved_x798 && m_position2f0.x != 0.0f) {
        if (m_saved_x798 <= 0.0f) {
            m_saved_x798 = m_position2f0.x;
        } else {
            m_position2f0.x = m_saved_x798;
            RefreshText(&m_text_draws4c0[kTextMessage], kSpriteText, m_offset2e0 + m_position2f0, m_color310.a,
                        m_scale300, 1.0f);
        }
    }
    if (m_parts288[kSpriteNextPage] >= 0) {
        Sprite::Sprite* mark = m_sprites1f0[kSpriteNextPage];
        if (mark) {
            int is_shown = 1;
            if (m_parts288[kSpriteWindow] != kPartChoiceWindow || m_page3d0 >= m_page_count3d4 - 1 ||
                HasStateMask(kMaskNoPageMark))
                is_shown = 0;
            mark->SetVisible(is_shown);
        }
    }
    if (HasStateMask(kMaskClose)) {
        SetStateMask(kMaskClose, 0);
        StartClosing();
    } else if (m_parts288[kSpriteWindow] != kPartChoiceWindow) {
        SetStateMask(kMaskNoPageMark, 1);
        if (m_page3d0 >= m_page_count3d4)
            StartClosing();
        else if (is_next_page)
            ++m_page3d0;
    } else if (m_choice_count3dc > 0) {
        if (m_page3d0 < m_page_count3d4 - 1) {
            if (is_decided || is_canceled) ++m_page3d0;
        } else {
            if (m_phase2d8 == kPhaseOpen && !m_is_visible728[kTextChoice]) {
                for (int i = 0; m_choice_count3dc > i; ++i) {
                    Sprite::Sprite* move = m_sprites1f0[kSpriteChoiceMove + i];
                    if (!move->IsVisible()) {
                        move->SetFrame(0.0f);
                        move->SetPaused(0);
                    }
                }
                m_wait790 = 0;
                SelectChoice(-1);
                if (m_parts288[kSpriteNextPage] >= 0) HideSprite(m_sprites1f0[kSpriteNextPage]);
            }
            if (!IsWaiting()) {
                if (is_decided) {
                    if (IsSelectable()) {
                        const int selected = m_selected2d4;
                        m_parts288[kSpriteChoice + selected] = kPartChoiceDecided;
                        RestartSprite(m_sprites1f0[kSpriteChoice + selected]);
                        SetMenuFlagMask(4, 1);
                        sub_1403613f0(m_se_fields.service_handle, g_menu_event_cues_1410e0b28[0], 0, 0, 0, 0);
                    }
                } else if (is_canceled) {
                    if (!HasStateMask(kMaskNoCancel)) {
                        StartClosing();
                        sub_1403613f0(m_se_fields.service_handle, g_menu_event_cues_1410e0b28[1], 0, 0, 0, 0);
                    }
                    return;
                } else if (is_previous && m_choice_count3dc >= 2) {
                    int previous = m_selected2d4 - 1;
                    if (previous < 0) previous = m_choice_count3dc - 1;
                    SelectChoice(previous);
                    sub_1403613f0(m_se_fields.service_handle, g_menu_event_cues_1410e0b28[3], 0, 0, 0, 0);
                } else if (is_next && m_choice_count3dc >= 2) {
                    const int next = m_selected2d4 + 1;
                    SelectChoice(next < m_choice_count3dc ? next : 0);
                    sub_1403613f0(m_se_fields.service_handle, g_menu_event_cues_1410e0b28[3], 0, 0, 0, 0);
                }
            }
            if (UpdateChoices()) StartClosing();
        }
    } else if (m_page3d0 >= m_page_count3d4) {
        StartClosing();
    } else {
        if (is_decided || is_canceled) ++m_page3d0;
    }
}

void Talk::UpdateOpening() {
    SetStateMask(kMaskDecide, 0);
    SetStateMask(kMaskCancel, 0);
    SetStateMask(kMaskPrevious, 0);
    SetStateMask(kMaskNext, 0);
    Sprite::Sprite* move = m_sprites1f0[kSpriteWindowMove];
    if (!move) return;
    Eva::EmVector position = m_position2f0;
    position = position + m_offset2e0;
    RefreshText(&m_text_draws4c0[kTextName], kSpriteName, position, m_color310.a, m_scale300, 0.8f);
    position = m_position2f0;
    position = position + m_offset2e0;
    RefreshText(&m_text_draws4c0[kTextMessage], kSpriteText, position, m_color310.a, m_scale300,
                1.0f);
    if (move->GetFrameFloat() >= 9.0f) {
        if (m_sprites1f0[kSpriteWindow]) m_sprites1f0[kSpriteWindow]->SetPaused(1);
        if (m_sprites1f0[kSpriteWindowMove]) m_sprites1f0[kSpriteWindowMove]->SetPaused(1);
        if (m_parts288[kSpriteNextPage] >= 0) {
            Sprite::Sprite* mark = m_sprites1f0[kSpriteNextPage];
            if (mark) {
                mark->SetFrame(0.0f);
                mark->SetPaused(0);
                mark->SetVisible(0);
            }
        }
        m_phase2d8 = kPhaseOpen;
    }
}

inline void Talk::RefreshText(TextDraw* text, int sprite, const Eva::EmVector& position, float alpha,
                              const Eva::EmVector& scale, float size) {
    if (text->HasSlot()) {
        PlaceTextOnSprite(text, sprite, position, alpha, scale, size);
        text->RefreshParameters();
    }
}
}}}  // namespace XG::Game::Menu
