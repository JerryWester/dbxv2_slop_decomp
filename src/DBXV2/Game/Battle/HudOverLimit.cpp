#include "XG/Heap.h"
#include "Game/Battle/HudOverLimit.h"
#include "Game/Sprite/Sprite.h"
#include "Game/Sprite/System.h"

namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);  // 0x140158980
}  // namespace std

namespace XG {
namespace Game {

namespace Menu {
void sub_1402ab5d0(wchar_t* output, size_t count, const wchar_t* format, ...);  // swprintf
}

namespace Battle {

using Eva::EmMathConst;

// GUESS: the texts of the menu service with the names of the characters.
struct CharacterNames {
    const wchar_t* GetName(int chara, int costume);  // 0x140678360
};
struct MenuTexts {
    CharacterNames* GetNames();  // 0x140668cb0
};
extern MenuTexts* g_1415681d0;

namespace {

const float kShowTime = 3.0f;
const float kTextHeight = 32.0f;
const float kTextWidth = 640.0f;
const float kShownFrame = 50.0f;
const float kLoopFrame = 109.0f;
const float kLoopLength = 59.0f;
const float kClosingFrame = 110.0f;
const float kLastFrame = 119.0f;

inline unsigned int PackChannel(float value) {
    unsigned int v = static_cast<unsigned int>(value * 255.0f > 0.0f ? value * 255.0f : 0.0f);
    return v < 255 ? v : 255;
}
inline unsigned int PackColor(float red, float green, float blue, float alpha) {
    unsigned int r = PackChannel(red);
    unsigned int g = PackChannel(green);
    unsigned int b = PackChannel(blue);
    unsigned int a = PackChannel(alpha);
    return (((a << 8) | (r & 0xff)) << 16) | (((g << 8) | b) & 0xffffff);
}
inline unsigned int PackColor(const Eva::EmColor& color) { return PackColor(color.r, color.g, color.b, color.a); }

}  // namespace

const unsigned int HudOverLimit::kTextKinds[TEXT_NUM] = {0, 0};

HudOverLimit::HudOverLimit()
    : OggyBaseSe(0, 0), m_sprite(nullptr), m_state(CLOSED), m_show_time(kShowTime), m_time(0.0f),
      m_text_scale(kTextWidth) {
    for (int i = 0; i < PART_NUM; ++i) m_parts[i].Clear();
    for (int i = 0; i < TEXT_NUM; ++i) {
        m_strings[i] = L"";
        m_texts[i].ConfigureText(kTextKinds[i], L"", 1, 1, 0);
    }
}

HudOverLimit::~HudOverLimit() {
    for (int i = 0; i < TEXT_NUM; ++i) {
        if (m_texts[i].HasSlot()) m_texts[i].ReleaseSlot();
    }
    if (m_sprite) {
        delete m_sprite;
        m_sprite = nullptr;
    }
}

void HudOverLimit::DrawTexts(Eva::EmDrawContext* context) {
    if (HasMenuFlagMask(1)) return;
    for (int i = 0; i < PART_NUM; ++i) {
        if (m_parts[i].node >= 0 && m_parts[i].is_visible) {
            const int text = m_parts[i].placement.text;
            if (text >= 0 && m_texts[text].HasSlot()) {
                m_texts[text].CallCb690(reinterpret_cast<std::uintptr_t>(context));
            }
        }
    }
}

void HudOverLimit::DrawSprites() {
    if (HasMenuFlagMask(1)) return;
    for (int i = 0; i < PART_NUM; ++i) {
        if (m_parts[i].node >= 0 && m_parts[i].is_visible) {
            m_sprite->DrawSimple(m_parts[i].node, -1.0f, nullptr, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, nullptr, -1.0f, -1.0f,
                                 -1.0f, nullptr, 0);
        }
    }
}

int HudOverLimit::IsActive() const { return m_state != CLOSED; }

void HudOverLimit::Reset() {
    for (int i = 0; i < PART_NUM; ++i) m_parts[i].Clear();
    m_state = CLOSED;
    for (int i = 0; i < PART_NUM; ++i) m_parts[i].is_visible = 0;
    m_show_time = kShowTime;
    m_time = 0.0f;
}

void HudOverLimit::UpdateTexts() {
    for (int i = 0; i < PART_NUM; ++i) {
        if (m_parts[i].node < 0) continue;
        const int text = m_parts[i].placement.text;
        if (text < 0) continue;
        const unsigned int align_x = m_parts[i].placement.align_x;
        const unsigned int align_y = m_parts[i].placement.align_y;
        Common::Message::TextParam* param = m_texts[text].GetParam();
        param->SetWidth(kTextWidth);
        param->SetHeight(kTextHeight);
        param->SetWord30(0);
        param->SetWord28(align_x);
        param->SetWord2c(align_y);
        std::wstring markup(L"<font color=\"");
        const Eva::EmColor32 color(PackColor(m_parts[i].placement.color));
        wchar_t number[256];
        Menu::sub_1402ab5d0(number, 256, L"%02x%02x%02x", color.GetR(), color.GetG(), color.GetB());
        markup += number;
        markup += L"\">";
        markup += m_strings[text];
        markup += L"</font>";
        m_texts[text].CallCce80(reinterpret_cast<std::uintptr_t>(markup.c_str()));
    }
}

void HudOverLimit::Bind(void* provider, void* auxiliary) {
    if (m_sprite) return;
    m_sprite = new (nullptr, -1, nullptr) Sprite::Sprite;
    m_sprite->Bind(provider, auxiliary);
    m_sprite->SetFrame(0.0f);
    m_sprite->SetPaused(1);
    m_sprite->SetVisible(0);
}

inline void HudOverLimit::Hide() {
    m_state = CLOSED;
    for (int i = 0; i < PART_NUM; ++i) m_parts[i].is_visible = 0;
    m_sprite->SetVisible(0);
    m_sprite->SetPaused(1);
    m_sprite->SetFrame(0.0f);
    SetMenuFlagMask(1, 1);
}

inline void HudOverLimit::StartOpening() {
    m_state = OPENING;
    for (int i = 0; i < PART_NUM; ++i) m_parts[i].is_visible = m_parts[i].is_used;
    m_sprite->SetVisible(1);
    m_sprite->SetPaused(0);
    m_sprite->SetFrame(0.0f);
    SetMenuFlagMask(1, 0);
}

inline void HudOverLimit::StartShowing() {
    m_state = SHOWN;
    for (int i = 0; i < PART_NUM; ++i) m_parts[i].is_visible = m_parts[i].is_used;
    m_time = 0.0f;
    m_sprite->SetVisible(1);
    m_sprite->SetPaused(0);
    m_sprite->SetFrame(kShownFrame);
    SetMenuFlagMask(1, 0);
}

inline void HudOverLimit::StartClosing() {
    m_state = CLOSING;
    for (int i = 0; i < PART_NUM; ++i) m_parts[i].is_visible = m_parts[i].is_used;
    m_sprite->SetVisible(1);
    m_sprite->SetPaused(0);
    m_sprite->SetFrame(kClosingFrame);
    SetMenuFlagMask(1, 0);
}

void HudOverLimit::Open(int banner, const wchar_t* text, const wchar_t* name) {
    if (!text) return;
    for (int i = 0; i < PART_NUM; ++i) m_parts[i].Clear();
    switch (banner) {
        case FIRST_BANNER:
            m_parts[PART_FRAME].node = 0;
            m_parts[PART_NAME].node = 1;
            m_parts[PART_TEXT].node = 2;
            m_parts[PART_BASE].node = 3;
            m_parts[PART_FRAME].is_used = 1;
            m_parts[PART_NAME].is_used = 1;
            m_parts[PART_TEXT].is_used = 1;
            m_parts[PART_BASE].is_used = 1;
            m_parts[PART_NAME].placement.text = 1;
            m_parts[PART_TEXT].placement.text = 0;
            m_text_scale = 1.0f;
            break;
        case SECOND_BANNER:
            m_parts[PART_FRAME].node = 4;
            m_parts[PART_NAME].node = 5;
            m_parts[PART_TEXT].node = 6;
            m_parts[PART_BASE].node = 7;
            m_parts[PART_FRAME].is_used = 1;
            m_parts[PART_NAME].is_used = 1;
            m_parts[PART_TEXT].is_used = 1;
            m_parts[PART_BASE].is_used = 1;
            m_parts[PART_NAME].placement.text = 1;
            m_parts[PART_TEXT].placement.text = 0;
            m_text_scale = 1.0f;
            break;
    }
    m_strings[0] = text;
    m_strings[1] = name;
    UpdateTexts();
    StartOpening();
}

void HudOverLimit::OpenForCharacter(int banner, const wchar_t* text, int chara, int costume) {
    if (!text) return;
    Open(banner, text, g_1415681d0->GetNames()->GetName(chara, costume));
}

void HudOverLimit::vf09(float elapsed) {
    if (IsSuspended()) return;
    if (m_state == CLOSED) return;
    m_sprite->UpdateFrame();
    const float frame = m_sprite->GetFrameFloat();
    switch (m_state) {
        case OPENING:
            if (frame > kShownFrame) StartShowing();
            break;
        case SHOWN:
            if (frame > kLoopFrame) m_sprite->SetFrame(frame - kLoopLength);
            m_time += elapsed;
            if (m_time > m_show_time) {
                m_time = 0.0f;
                StartClosing();
            }
            break;
        case CLOSING:
            if (frame > kLastFrame) Hide();
            break;
    }
    for (int i = 0; i < PART_NUM; ++i) {
        if (m_parts[i].node >= 0) {
            const float now = m_sprite->GetFrameFloat();
            Sprite::sub_140365d00(&m_parts[i].placement.position, &m_parts[i].placement.color, &m_parts[i].placement.scale, nullptr,
                                  m_sprite, m_parts[i].node, now, now, now, 0);
        }
    }
    for (int i = 0; i < PART_NUM; ++i) {
        if (m_parts[i].node < 0 || !m_parts[i].is_visible) continue;
        const int text = m_parts[i].placement.text;
        if (text < 0) continue;
        Common::Message::TextParam* param = m_texts[text].GetParam();
        const float scale_y = m_parts[i].placement.scale.y;
        const float alpha = m_parts[PART_BASE].placement.color.a;
        const float scale_x = m_parts[i].placement.scale.x;
        float x = m_parts[i].placement.position.x + m_parts[PART_BASE].placement.position.x;
        const float y = m_parts[i].placement.position.y + m_parts[PART_BASE].placement.position.y - scale_y * kTextHeight;
        switch (param->GetWord28()) {
            case 1:
                x += -kTextWidth / 2.0f;
                break;
            case 2:
                x += -kTextWidth;
                break;
        }
        param->SetFloat08(x);
        param->SetFloat0c(y);
        param->SetFloat1c(scale_x * m_text_scale);
        param->SetFloat20(scale_y * m_text_scale);
        param->SetFloat24(alpha);
        m_texts[text].RefreshParameters();
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
