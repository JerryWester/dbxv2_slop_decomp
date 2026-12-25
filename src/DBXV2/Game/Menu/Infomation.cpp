#include "XG/Heap.h"
#include "Game/Menu/Infomation.h"
#include "Game/Sprite/Sprite.h"
#include "Game/Sprite/System.h"

namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);  // 0x140158980
}  // namespace std

namespace XG {
namespace Game {
namespace Menu {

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
const float kClosingFrame = 100.0f;
const float kLastFrame = 149.0f;

}  // namespace

const unsigned int Infomation::kTextKinds[TEXT_NUM] = {0, 0};

Infomation::Infomation()
    : OggyBaseSe(0, 0), m_sprite(nullptr), m_state(CLOSED), m_show_time(kShowTime), m_time(0.0f),
      m_text_scale(kTextWidth) {
    for (int i = 0; i < PART_NUM; ++i) m_parts[i].Clear();
    for (int i = 0; i < TEXT_NUM; ++i) {
        m_strings[i] = L"";
        m_texts[i].ConfigureText(kTextKinds[i], L"", 1, 1, 0);
    }
}

Infomation::~Infomation() {
    for (int i = 0; i < TEXT_NUM; ++i) {
        if (m_texts[i].HasSlot()) m_texts[i].ReleaseSlot();
    }
    if (m_sprite) {
        delete m_sprite;
        m_sprite = nullptr;
    }
}

inline void Infomation::Hide() {
    m_state = CLOSED;
    for (int i = 0; i < PART_NUM; ++i) m_parts[i].is_visible = 0;
    m_sprite->SetVisible(0);
    m_sprite->SetPaused(1);
    m_sprite->SetFrame(0.0f);
    SetMenuFlagMask(1, 1);
}

inline void Infomation::StartOpening() {
    m_state = OPENING;
    for (int i = 0; i < PART_NUM; ++i) m_parts[i].is_visible = m_parts[i].is_used;
    m_sprite->SetVisible(1);
    m_sprite->SetPaused(0);
    m_sprite->SetFrame(0.0f);
    SetMenuFlagMask(1, 0);
}

inline void Infomation::StartShowing() {
    m_state = SHOWN;
    for (int i = 0; i < PART_NUM; ++i) m_parts[i].is_visible = m_parts[i].is_used;
    m_time = 0.0f;
    m_sprite->SetVisible(1);
    m_sprite->SetPaused(1);
    m_sprite->SetFrame(kShownFrame);
    SetMenuFlagMask(1, 0);
}

void Infomation::Close() {
    if (m_state == CLOSING || m_state == CLOSED) return;
    m_state = CLOSING;
    for (int i = 0; i < PART_NUM; ++i) m_parts[i].is_visible = m_parts[i].is_used;
    m_sprite->SetVisible(1);
    m_sprite->SetPaused(0);
    m_sprite->SetFrame(kClosingFrame);
    SetMenuFlagMask(1, 0);
}

void Infomation::Open(int type, const wchar_t* text, const wchar_t* name) {
    if (!text) return;
    for (int i = 0; i < PART_NUM; ++i) m_parts[i].Clear();
    switch (type) {
        case WITHOUT_SPEAKER:
            m_parts[PART_FRAME].node = 4;
            m_parts[PART_NAME].node = -1;
            m_parts[PART_TEXT].node = 5;
            m_parts[PART_BASE].node = 6;
            m_parts[PART_FRAME].is_used = 1;
            m_parts[PART_NAME].is_used = 0;
            m_parts[PART_TEXT].is_used = 1;
            m_parts[PART_BASE].is_used = 1;
            m_parts[PART_NAME].placement.text = -1;
            m_parts[PART_TEXT].placement.text = 0;
            m_text_scale = 1.0f;
            break;
        case WITH_SPEAKER:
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
    }
    m_strings[0] = text;
    m_strings[1] = name;
    UpdateTexts();
    StartOpening();
}

void Infomation::Open(int type, const wchar_t* text) {
    if (!text) return;
    Open(type, text, L"");
}

void Infomation::OpenForCharacter(int type, const wchar_t* text, int chara, int costume) {
    if (!text) return;
    Open(type, text, g_1415681d0->GetNames()->GetName(chara, costume));
}

void Infomation::vf09(float elapsed) {
    if (IsSuspended()) return;
    if (m_state == CLOSED) return;
    for (int i = 0; i < PART_NUM; ++i) {
        if (m_parts[i].node >= 0) m_sprite->UpdateFrame();
    }
    const float frame = m_sprite->GetFrameFloat();
    switch (m_state) {
        case OPENING:
            if (frame > kShownFrame) StartShowing();
            break;
        case SHOWN:
            m_time += elapsed;
            if (m_time > m_show_time) {
                m_time = 0.0f;
                Close();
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
        const float scale_y = m_parts[PART_BASE].placement.scale.y;
        const float alpha = m_parts[PART_BASE].placement.color.a;
        const float scale_x = m_parts[PART_BASE].placement.scale.x;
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

}  // namespace Menu
}  // namespace Game
}  // namespace XG
