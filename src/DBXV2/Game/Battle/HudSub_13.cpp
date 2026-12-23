#include "XG/Heap.h"
#include "Game/Battle/HudSub_13.h"

namespace std {
extern template basic_string<wchar_t>::~basic_string();                                // 0x140049330
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);  // 0x140158980
}  // namespace std

namespace XG {
namespace Game {

namespace Menu {
void sub_1402ab5d0(wchar_t* output, size_t count, const wchar_t* format, ...);  // swprintf
}

namespace Battle {

using Eva::EmMathConst;

namespace {

const float kSmall = 1.1920929e-7f;
const float kLastFrame = 100.0f;

inline float Abs(float value) {
    *reinterpret_cast<unsigned int*>(&value) &= 0x7fffffff;
    return value;
}
// A missing whole counts as reached.
inline float GetShare(float part, float whole) {
    return Abs(whole) < kSmall ? 1.0f : part / whole;
}
inline float Clamp01(float value) {
    return value < 0.0f ? 0.0f : (value < 1.0f ? value : 1.0f);
}

}  // namespace

const HudSub_13::Source HudSub_13::kSources[SPRITE_NUM] = {
    {-1, -1, -1}, {0, -1, -1},  {1, -1, -1},  {-1, 2, 1},   {-1, 0, 0},
    {-1, 1, 2},   {-1, -1, -1}, {-1, -1, -1}, {-1, -1, -1}, {-1, -1, -1},
    {0, -1, -1},  {1, -1, -1},  {-1, -1, -1}, {-1, -1, -1}, {-1, -1, -1},
    {-1, -1, -1}, {-1, -1, -1}, {-1, -1, -1}, {-1, -1, -1}, {-1, -1, -1},
    {-1, -1, -1}, {-1, -1, -1}, {-1, -1, -1}, {-1, -1, -1}, {-1, -1, -1},
};
const int HudSub_13::kNodes[SPRITE_NUM] = {0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12,
                                           13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24};

HudSub_13::HudSub_13() : m_sprites(), m_plays(), m_texts(), m_written(), m_counts(), m_times(), m_states() {
    for (int i = 0; i < SPRITE_NUM; ++i) m_sprites[i] = nullptr;
    for (Play& play : m_plays) {
        play.frame = -1.0f;
        play.node = 0;
    }
    m_counts[0] = 0;
    m_counts[1] = 0;
    m_counts[COUNT_FULL] = 0;
    for (Time& time : m_times) time.Clear();
    m_states[0] = WAITING;
    m_states[1] = WAITING;
    Init();
}

HudSub_13::~HudSub_13() { Release(); }

void HudSub_13::DrawTexts(Eva::EmDrawContext* context) {
    for (HudText& text : m_texts.items) text.Draw(context);
}

void HudSub_13::DrawSprites() {
    for (int i = 0; i < SPRITE_NUM; ++i) {
        if (m_sprites[i]) {
            const Play& play = m_plays[i];
            m_sprites[i]->DrawSimple(play.node, -1.0f, nullptr, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, nullptr, -1.0f,
                                     play.frame, -1.0f, nullptr, 0);
        }
    }
}

void HudSub_13::Release() {
    for (int i = 0; i < COUNT_NUM; ++i) {
        m_texts.items[i].Release();
        m_written.items[i] = L"";
    }
    for (Sprite::Sprite*& sprite : m_sprites) {
        if (sprite) {
            delete sprite;
            sprite = nullptr;
        }
    }
}

void HudSub_13::Init() {
    Release();
    for (Sprite::Sprite*& sprite : m_sprites) sprite = new (nullptr, -1, nullptr) Sprite::Sprite;
    for (int i = 0; i <= 5; ++i) {
        Play& play = m_plays[i];
        play.frame = -1.0f;
        play.node = kNodes[i];
        SetShown(m_sprites[i], 1);
    }
    for (int i = 6; i <= 24; ++i) {
        Play& play = m_plays[i];
        play.frame = -1.0f;
        play.node = kNodes[i];
        SetShown(m_sprites[i], 0);
    }
    SetShown(m_sprites[24], 1);
    for (int i = 0; i < COUNT_NUM; ++i) {
        m_texts.items[i].SetVisible(1);
        m_counts[i] = 0;
    }
    for (Time& time : m_times) time.Clear();
    m_states[0] = WAITING;
    m_states[1] = WAITING;
}

void HudSub_13::Reset() {
    for (int i = 0; i <= 5; ++i) {
        Play& play = m_plays[i];
        play.node = kNodes[i];
        play.frame = -1.0f;
        SetShown(m_sprites[i], 1);
    }
    for (int i = 6; i <= 24; ++i) {
        Play& play = m_plays[i];
        play.node = kNodes[i];
        play.frame = -1.0f;
        SetShown(m_sprites[i], 0);
    }
    SetShown(m_sprites[24], 1);
    for (int i = 0; i < COUNT_NUM; ++i) {
        m_texts.items[i].SetVisible(1);
        m_counts[i] = 0;
    }
    for (Time& time : m_times) time.Clear();
    m_states[0] = WAITING;
    m_states[1] = WAITING;
}

void HudSub_13::Bind(int index, void* provider, void* auxiliary) {
    if (m_sprites[index] && provider && auxiliary) m_sprites[index]->Bind(provider, auxiliary);
}

void HudSub_13::Update() {
    UpdateCounts();
    UpdateTimes();
    for (int i = 0; i < SPRITE_NUM; ++i) {
        Sprite::Sprite* sprite = m_sprites[i];
        if (sprite) sprite->UpdateFrame();
    }
}

void HudSub_13::UpdateTimes() {
    for (int i = 0; i < SIDE_NUM; ++i) UpdateState(i);
    for (int i = 6; i <= 24; ++i) {
        const int side = kSources[i].value;
        if (side >= 0) {
            const Time& time = m_times[side];
            m_plays[i].frame = Clamp01(GetShare(time.left, time.full)) * kLastFrame;
        }
    }
}

// The marks of a side light up for each eighth of the full count that the other
// side has, up to a half.
void HudSub_13::UpdateState(int side) {
    const float time = GetShare(m_times[side].left, m_times[side].full);
    const int other = side == 0 ? 1 : 0;
    const float share = GetShare(static_cast<float>(m_counts[other]), static_cast<float>(m_counts[COUNT_FULL]));
    const int mark = side * 3;
    switch (m_states[side]) {
        case WAITING:
            SetShown(m_sprites[6 + side], 1);
            m_states[side] = STARTED;
            break;
        case STARTED:
            if (share >= 0.125f) {
                SetShown(m_sprites[14 + mark], 1);
                m_states[side] = FIRST;
            }
            break;
        case FIRST:
            if (share >= 0.25f) {
                SetShown(m_sprites[14 + mark], 0);
                SetShown(m_sprites[15 + mark], 1);
                m_states[side] = SECOND;
            }
            break;
        case SECOND:
            if (share >= 0.375f) {
                SetShown(m_sprites[15 + mark], 0);
                SetShown(m_sprites[16 + mark], 1);
                m_states[side] = THIRD;
            }
            break;
        case THIRD:
            if (share >= 0.5f) {
                SetShown(m_sprites[16 + mark], 0);
                SetShown(m_sprites[6 + side], 0);
                SetShown(m_sprites[10 + side], 1);
                SetShown(m_sprites[20 + side], 1);
                SetShown(m_sprites[8 + side], 1);
                m_states[side] = REACHED;
            }
            break;
        case REACHED:
            if (time <= 0.2f) {
                SetShown(m_sprites[12 + side], 1);
                m_states[side] = ENDING;
            }
            break;
    }
}

void HudSub_13::UpdateCounts() {
    for (int i = 0; i <= 5; ++i) {
        const int value = kSources[i].value;
        if (value >= 0) {
            m_plays[i].frame = Clamp01(GetShare(static_cast<float>(m_counts[value]),
                                                static_cast<float>(m_counts[COUNT_FULL]))) *
                               kLastFrame;
        }
        const int index = kSources[i].text;
        if (index >= 0) {
            HudText& text = m_texts.items[index];
            wchar_t buffer[8];
            Menu::sub_1402ab5d0(buffer, 8, L"%d", m_counts[index]);
            const unsigned int align = kSources[i].align < 0 ? 0 : kSources[i].align;
            if (text.IsReady()) {
                text.SetAlign(align, 2);
                if (m_written.items[index] != buffer) text.SetHtmlText(buffer, 1);
            } else {
                text.InitHtml(buffer, 1, align, 2, 2048.0f, 32.0f, 1, 1, 0);
            }
            m_written.items[index] = buffer;
            if (m_sprites[i]) {
                text.PlaceHtml(m_sprites[i], kNodes[i], EmMathConst::vZero, 1.0f, EmMathConst::vOne, 1);
            }
        }
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
