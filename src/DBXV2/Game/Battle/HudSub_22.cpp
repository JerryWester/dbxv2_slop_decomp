#include "Game/Battle/HudSub_22.h"
#include <string.h>
#include <string>
#include "Game/Common/InputMgr.h"
#include "Game/Sprite/System.h"
#include "XG/Heap.h"

std::wstring sub_1402e4870(int button, int size);  // markup of a button of the current device

namespace XG {
namespace Game {

extern Common::InputMgr* g_141568158;

namespace Battle {

HudSub_22::Range HudSub_22::s_ranges[STYLE_NUM * PHASE_NUM] = {
    {STYLE_NORMAL, PHASE_ENTER, 0.0f, 4.0f},    {STYLE_NORMAL, PHASE_WAIT, 5.0f, 34.0f},
    {STYLE_NORMAL, PHASE_LEAVE, 35.0f, 45.0f},  {STYLE_NORMAL, PHASE_CLOSE, 0.0f, 4.0f},
    {STYLE_GRAY, PHASE_ENTER, 0.0f, 4.0f},      {STYLE_GRAY, PHASE_WAIT, 5.0f, 24.0f},
    {STYLE_GRAY, PHASE_LEAVE, 25.0f, 29.0f},    {STYLE_GRAY, PHASE_CLOSE, 0.0f, 4.0f},
};

inline void HudSub_22::Release() {
    for (int i = 0; i < kSprites; ++i) {
        if (m_sprites00[i] != nullptr) {
            delete m_sprites00[i];
            m_sprites00[i] = nullptr;
        }
    }
}

HudSub_22::HudSub_22()
    : m_style1d8(STYLE_NORMAL), m_phase1dc(PHASE_NONE), m_waitRate1e0(0.0f), m_opaque1e4(0) {
    memset(m_sprites00, 0, sizeof(m_sprites00));
    memset(m_nodes58, 0, sizeof(m_nodes58));
    Release();
    Reset();
    for (int i = 0; i < kSprites; ++i) m_nodes58[i] = -1;
}

HudSub_22::~HudSub_22() {
    Release();
}

void HudSub_22::DrawTexts(Eva::EmDrawContext* context) {
    m_normalText88.Draw(context);
    m_grayTextf8.Draw(context);
    m_buttonText168.Draw(context);
}

void HudSub_22::DrawSprites() {
    for (int i = 0; i < kSprites; ++i) {
        Sprite::Sprite* sprite = m_sprites00[i];
        if (sprite == nullptr) continue;
        sprite->DrawSimple(m_nodes58[i], -1.0f, nullptr, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, nullptr, -1.0f, -1.0f,
                           -1.0f, nullptr, 0);
    }
}

int HudSub_22::IsPhaseDone() {
    const int phase = m_phase1dc;
    const int style = m_style1d8;
    const int played = GetPlayed(style, phase);
    if (played < 0) return 0;
    const Sprite::Sprite* sprite = m_sprites00[played];
    if (sprite == nullptr || phase == PHASE_NONE) return 1;
    float start;
    float end;
    GetRange(style, phase, &start, &end);
    return sprite->GetFrameFloat() >= end;
}

void HudSub_22::Play(int style, int phase) {
    if (style == STYLE_GRAY && phase == PHASE_LEAVE) style = STYLE_NORMAL;
    if (m_phase1dc == PHASE_LEAVE && phase == PHASE_CLOSE) return;
    if (style < 0 || style >= STYLE_NUM || phase < 0 || phase >= PHASE_NUM) return;
    m_style1d8 = style;
    m_phase1dc = phase;
    for (int i = 0; i < STYLE_NUM; ++i) {
        for (int j = 0; j < PHASE_NUM; ++j) {
            Sprite::Sprite* sprite = m_sprites00[GetPlayed(i, j)];
            if (sprite == nullptr) continue;
            sprite->SetFrame(0.0f);
            sprite->SetPaused(1);
            sprite->SetVisible(0);
        }
    }
    const int played = GetPlayed(style, phase);
    if (played < 0) return;
    Sprite::Sprite* sprite = m_sprites00[played];
    if (sprite == nullptr) return;
    float start;
    float end;
    GetRange(style, phase, &start, &end);
    m_waitRate1e0 = 0.0f;
    sprite->SetFrame(start);
    sprite->SetPaused(0);
    sprite->SetVisible(1);
    m_normalText88.SetVisible(style == STYLE_NORMAL);
    m_grayTextf8.SetVisible(style != STYLE_NORMAL);
    m_buttonText168.SetVisible(1);
}

void HudSub_22::Hide() {
    m_phase1dc = PHASE_NONE;
    for (int i = 0; i < STYLE_NUM; ++i) {
        for (int j = 0; j < PHASE_NUM; ++j) {
            Sprite::Sprite* sprite = m_sprites00[GetPlayed(i, j)];
            if (sprite == nullptr) continue;
            sprite->SetFrame(0.0f);
            sprite->SetPaused(1);
            sprite->SetVisible(0);
        }
    }
    m_normalText88.SetVisible(0);
    m_grayTextf8.SetVisible(0);
    m_buttonText168.SetVisible(0);
    m_waitRate1e0 = 0.0f;
}

void HudSub_22::Reset() {
    m_opaque1e4 = 0;
    m_style1d8 = STYLE_NORMAL;
    m_phase1dc = PHASE_NONE;
}

void HudSub_22::SetWaitRate(float rate) {
    m_waitRate1e0 = rate;
}

void HudSub_22::SetSprite(int index, void* provider, void* auxiliary, int node) {
    if (m_sprites00[index] != nullptr || node < 0) return;
    Sprite::Sprite* sprite = new (nullptr, -1, nullptr) Sprite::Sprite();
    sprite->Bind(provider, auxiliary);
    sprite->SetFrame(0.0f);
    sprite->SetPaused(1);
    sprite->SetVisible(0);
    m_sprites00[index] = sprite;
    m_nodes58[index] = node;
}

void HudSub_22::InitTexts(const Common::Message::MsgData* data) {
    if (data == nullptr) return;
    const wchar_t* text =
        reinterpret_cast<const wchar_t*>(Common::Message::MsgData::ResolveTextA(data, "BHD_OLM_000_00", 0));
    if (text != nullptr) {
        m_normalText88.InitHtml(text, 1, 0, 1, 1024.0f, 64.0f, 1, 1, 0);
        std::wstring gray = L"<font color=\"#999999\">";
        gray += text;
        gray += L"</font>";
        m_grayTextf8.InitHtml(gray.c_str(), 1, 0, 1, 1024.0f, 64.0f, 1, 0, 0);
    } else {
        m_normalText88.InitHtml(L"Unknown Message", 1, 0, 1, 1024.0f, 64.0f, 1, 1, 0);
        m_grayTextf8.InitHtml(L"<font color=\"#999999\">Unknown Message</font>", 1, 0, 1, 1024.0f, 64.0f, 1, 1, 0);
    }
    {
        const std::wstring button = sub_1402e4870(kButton, 1);
        m_buttonText168.InitHtml(button.c_str(), 1, 1, 1, 128.0f, 64.0f, 1, 1, 0);
    }
}

void HudSub_22::Update() {
    if (g_141568158->IsChanged()) {
        const std::wstring button = sub_1402e4870(kButton, 1);
        m_buttonText168.SetHtmlText(button.c_str(), 1);
    }

    const int played = GetPlayed(m_style1d8, m_phase1dc);
    if (played < 0) return;
    float frame = 0.0f;
    Sprite::Sprite* played_sprite = m_sprites00[played];
    if (played_sprite != nullptr) {
        float start;
        float end;
        const int phase = m_phase1dc;
        GetRange(m_style1d8, phase, &start, &end);
        if (phase == PHASE_WAIT) {
            frame = (end - start) * m_waitRate1e0 + start;
        } else {
            const float current = played_sprite->GetFrameFloat();
            frame = current > end ? end : (current > start ? current : start);
        }
        played_sprite->SetFrame(frame);
    }
    for (int i = 0; i < kSprites; ++i) {
        Sprite::Sprite* sprite = m_sprites00[i];
        if (sprite == nullptr) continue;
        switch (i) {
        case kNormalText: case kNormalTextParent: case kNormalButton: case kNormalButtonParent:
        case kGrayText: case kGrayTextParent: case kGrayButton: case kGrayButtonParent:
            sprite->SetFrame(frame);
            break;
        }
        sprite->UpdateFrame();
    }

    int place = m_style1d8 == STYLE_NORMAL ? kNormalText : kGrayText;
    int parent = m_style1d8 == STYLE_NORMAL ? kNormalTextParent : kGrayTextParent;
    if (m_phase1dc == PHASE_CLOSE) {
        place = kClose;
        parent = kClose;
    }
    const Sprite::Sprite* place_sprite = m_sprites00[place];
    const Sprite::Sprite* parent_sprite = m_sprites00[parent];
    if (place_sprite != nullptr && parent_sprite != nullptr) {
        const int node = m_nodes58[place];
        if (node != -1) {
            Eva::EmVector position(Eva::EmMathConst::vZero);
            Eva::EmVector scale(Eva::EmMathConst::vOne);
            Eva::EmColor color(Eva::EmMathConst::cOne);
            Sprite::sub_140365d00(&position, &color, &scale, nullptr, parent_sprite, m_nodes58[parent], frame, frame,
                                  frame, 0);
            m_normalText88.PlaceHtml(place_sprite, node, position, color.a, scale, 1);
            m_grayTextf8.PlaceHtml(place_sprite, node, position, color.a, scale, 1);
        }
    }

    place = m_style1d8 == STYLE_NORMAL ? kNormalButton : kGrayButton;
    parent = m_style1d8 == STYLE_NORMAL ? kNormalButtonParent : kGrayButtonParent;
    if (m_phase1dc == PHASE_CLOSE) {
        place = kClose;
        parent = kClose;
    }
    place_sprite = m_sprites00[place];
    parent_sprite = m_sprites00[parent];
    if (place_sprite != nullptr && parent_sprite != nullptr) {
        const int node = m_nodes58[place];
        if (node != -1) {
            Eva::EmVector position(Eva::EmMathConst::vZero);
            Eva::EmVector scale(Eva::EmMathConst::vOne);
            Eva::EmColor color(Eva::EmMathConst::cOne);
            Sprite::sub_140365d00(&position, &color, &scale, nullptr, parent_sprite, m_nodes58[parent], frame, frame,
                                  frame, 0);
            m_buttonText168.PlaceHtml(place_sprite, node, position, color.a, scale, 1);
        }
    }
}

void HudSub_22::GetRange(int style, int phase, float* start, float* end) {
    for (int i = 0; i < sizeof(s_ranges) / sizeof(s_ranges[0]); ++i) {
        if (s_ranges[i].style == style && s_ranges[i].phase == phase) {
            *start = s_ranges[i].start;
            *end = s_ranges[i].end;
        }
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
