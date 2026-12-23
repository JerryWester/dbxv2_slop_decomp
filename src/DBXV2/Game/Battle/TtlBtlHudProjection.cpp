#include "XG/Heap.h"
#include "Game/Battle/TtlBtlHudProjection.h"

#include "Game/Common/TtlSoundUtil.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {
enum { CUE_OPEN = 0x2f, LAST_LOW_VALUE = 2 };

inline int GetPanel(unsigned int value) {
    if (value > LAST_LOW_VALUE) return TtlBtlHudProjection::PANEL_HIGH;
    return TtlBtlHudProjection::PANEL_LOW;
}
}

const TtlBtlHudProjection::Animation TtlBtlHudProjection::s_animations[PANEL_COUNT][3] = {
    {{0, 0.0f, 40.0f}, {3, 0.0f, 800.0f}, {6, 0.0f, 20.0f}},
    {{2, 0.0f, 40.0f}, {5, 0.0f, 400.0f}, {8, 0.0f, 20.0f}},
    {{1, 0.0f, 40.0f}, {4, 0.0f, 400.0f}, {7, 0.0f, 20.0f}},
};

__forceinline void TtlBtlHudProjection::ChangeState(int panel, int state) {
    Item& item = m_items10[panel];
    if (state == item.state04) return;
    item.state04 = state;
    float frame = 0.0f;
    int is_visible = 0;
    int is_paused = 1;
    int node = -1;
    switch (state) {
        case STATE_CLOSED:
            break;
        case STATE_OPENING:
            item.animation18 = &s_animations[panel][0];
            frame = item.animation18->start04;
            node = item.animation18->node00;
            is_paused = 0;
            is_visible = 1;
            break;
        case STATE_OPEN:
            item.animation18 = &s_animations[panel][1];
            frame = item.animation18->start04;
            node = item.animation18->node00;
            is_paused = 0;
            is_visible = 1;
            break;
        case STATE_CLOSING:
            item.animation18 = &s_animations[panel][2];
            frame = item.animation18->start04;
            node = item.animation18->node00;
            is_paused = 0;
            is_visible = 1;
            break;
        default:
            item.animation18 = nullptr;
            break;
    }
    if (Sprite::Sprite* sprite = item.sprite08) {
        item.frame00 = frame;
        sprite->SetFrame(frame);
        sprite->SetPaused(is_paused);
        sprite->SetVisible(is_visible);
    }
    item.node10 = node;
}

inline void TtlBtlHudProjection::Release() {
    m_setup08 = 0;
    for (Item& item : m_items10) {
        if (item.sprite08 != nullptr) {
            delete item.sprite08;
            item.sprite08 = nullptr;
        }
    }
}

__forceinline void TtlBtlHudProjection::CloseAll() {
    for (int i = 0; i < PANEL_COUNT; ++i) ChangeState(i, STATE_CLOSED);
}

TtlBtlHudProjection::TtlBtlHudProjection() : m_value88(0) {
    Release();
    CloseAll();
    for (Item& item : m_items10) item.node10 = -1;
}

TtlBtlHudProjection::~TtlBtlHudProjection() {
    Release();
}

void TtlBtlHudProjection::Draw(Eva::EmDrawContext* context) {
    for (int i = 0; i < PANEL_COUNT; ++i) {
        const Item& item = m_items10[i];
        if (item.state04 != STATE_CLOSED && item.sprite08 != nullptr && item.node10 >= 0) {
            item.sprite08->DrawSimple(item.node10, item.frame00, nullptr, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, nullptr, -1.0f,
                                      -1.0f, -1.0f, nullptr, 0);
        }
    }
}

int TtlBtlHudProjection::IsOpen(int panel) {
    return m_items10[panel].state04 != STATE_CLOSED;
}

void TtlBtlHudProjection::ClosePanel(int panel, int immediately) {
    if (m_items10[panel].state04 == STATE_CLOSED || m_items10[panel].state04 == STATE_CLOSING) return;
    if (immediately) {
        SetState(panel, STATE_CLOSED);
    } else {
        ChangeState(panel, STATE_CLOSING);
    }
}

void TtlBtlHudProjection::Close(int immediately) {
    const int panel = PANEL_LOW + (m_value88 > LAST_LOW_VALUE);
    ClosePanel(panel, immediately);
}

void TtlBtlHudProjection::Reset() {
    CloseAll();
}

void TtlBtlHudProjection::Setup(void* provider, void* auxiliary) {
    if (m_setup08) return;
    for (int i = 0; i < PANEL_COUNT; ++i) {
        if (m_items10[i].sprite08 == nullptr) {
            Sprite::Sprite* sprite = new (nullptr, -1, nullptr) Sprite::Sprite();
            sprite->Bind(provider, auxiliary);
            sprite->SetFrame(0.0f);
            sprite->SetPaused(1);
            sprite->SetVisible(0);
            m_items10[i].sprite08 = sprite;
        }
        m_items10[i].node10 = -1;
    }
    m_setup08 = 1;
}

__forceinline void TtlBtlHudProjection::Open(int panel) {
    const int state = m_items10[panel].state04;
    if (state == STATE_CLOSED || state == STATE_CLOSING) {
        ChangeState(panel, STATE_OPENING);
        Menu::sub_1408a4a70(CUE_OPEN);
    } else {
        ChangeState(panel, STATE_OPEN);
    }
}

void TtlBtlHudProjection::OpenPanel(int panel) {
    Open(panel);
}

void TtlBtlHudProjection::Show(unsigned int value) {
    m_value88 = value;
    const int other = PANEL_LOW + (value <= LAST_LOW_VALUE);
    const int panel = GetPanel(value);
    if (m_items10[other].state04 != STATE_CLOSED) {
        if (m_items10[other].state04 != STATE_CLOSING) SetState(other, STATE_CLOSED);
        ChangeState(panel, STATE_OPEN);
    } else {
        Open(panel);
    }
}

void TtlBtlHudProjection::Update(float seconds) {
    const float frames = seconds * 60.0f;
    for (int i = 0; i < PANEL_COUNT; ++i) {
        Item& item = m_items10[i];
        if (item.animation18 == nullptr) continue;
        switch (item.state04) {
            case STATE_OPENING:
                item.frame00 += frames;
                if (item.frame00 >= item.animation18->end08) ChangeState(i, STATE_OPEN);
                break;
            case STATE_OPEN:
                item.frame00 += frames;
                if (item.frame00 >= item.animation18->end08) item.frame00 = item.animation18->start04;
                break;
            case STATE_CLOSING:
                item.frame00 += frames;
                if (item.frame00 >= item.animation18->end08) ChangeState(i, STATE_CLOSED);
                break;
        }
    }
    for (int i = 0; i < PANEL_COUNT; ++i) m_items10[i].sprite08->UpdateFrame();
}

void TtlBtlHudProjection::SetState(int panel, int state) {
    ChangeState(panel, state);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
