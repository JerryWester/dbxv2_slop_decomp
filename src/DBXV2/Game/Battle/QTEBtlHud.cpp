#include "Game/Battle/QTEBtlHud.h"
#include "Game/Sprite/Sprite.h"
#include "Eva/EmMath.h"
#include <algorithm>

namespace XG { namespace Game { namespace Battle {

// Helpers use the minimum element view below and the shared Sprite declaration.
// Original element lifetime, allocation, ownership and complete API stay unknown.
void sub_1401f2d00(void* action, int value);
void sub_1401f3040(void* element, float elapsed);
void sub_1401f3080(void* element, float value);
void sub_1401f3090(void* element, int value);
void sub_1401f30b0(void* element, float value);
void sub_1401f30c0(void* element, int value);
void sub_1401f2550(void* action);
void sub_1401f1d60(void* hud);
void sub_1401f2b00(void* action);
// Caller-only pointer argument; the helper body and original API are unread.
void sub_1406630e0(void* receiver);
// Caller-only ABI view at external663cc0; its body and original API are unread.
void sub_140663cc0(void* output, void* pointer, unsigned int word,
                   Eva::EmVector* first, float scalar, Eva::EmVector* second,
                   unsigned int flag);

QTEBtlHudActionBase::QTEBtlHudActionBase() : m_word08(0) {}

QTEBtlCommandHudAction::QTEBtlCommandHudAction()
    : m_primary10(0), m_word18(-1), m_word1c(0), m_secondary20(0),
      m_word28(0), m_word2c(0) {}

QTEBtlGaugeHudAction::QTEBtlGaugeHudAction()
    : m_primary10(0), m_secondary18(0), m_value20(0.0f) {}

QTEBtlTimerHudAction::QTEBtlTimerHudAction()
    : m_groups10{}, m_extra50(0), m_value58(0.0f), m_threshold5c(0.0f),
      m_group60(0) {}

QTEBtlHudActionBase::~QTEBtlHudActionBase() {}
QTEBtlCommandHudAction::~QTEBtlCommandHudAction() {}
QTEBtlGaugeHudAction::~QTEBtlGaugeHudAction() {}
QTEBtlTimerHudAction::~QTEBtlTimerHudAction() {}

void QTEBtlCommandHudAction::vf02(int value) {
    QTEBtlHudActionBase::vf02(value);
    sub_1401f30c0(m_primary10, value);
    sub_1401f30c0(m_secondary20, value);
}

void QTEBtlGaugeHudAction::vf02(int value) {
    QTEBtlHudActionBase::vf02(value);
    sub_1401f30c0(m_primary10, value);
    sub_1401f30c0(m_secondary18, value);
}

void QTEBtlTimerHudAction::vf02(int value) {
    QTEBtlHudActionBase::vf02(value);
    sub_1401f2d00(this, value);
    sub_1401f30c0(m_extra50, value);
}

void QTEBtlCommandHudAction::vf01(float elapsed) {
    if (vf04() && m_word28 != 0 && m_word2c != 0) {
        sub_1401f3040(m_secondary20, elapsed);
    }
}

void QTEBtlGaugeHudAction::vf01(float elapsed) {
    if (!vf04()) return;
    QTEBtlHudActionBase::vf01(elapsed);
    float value = std::min(m_value20 * 100.0f, 100.0f);
    sub_1401f3080(m_primary10, value);
    if (value >= 100.0f) {
        sub_1401f30c0(m_secondary18, 1);
        sub_1401f3040(m_secondary18, elapsed);
    }
}

void QTEBtlTimerHudAction::vf01(float elapsed) {
    if (!vf04()) return;
    QTEBtlHudActionBase::vf01(elapsed);
    int previous = m_group60;
    if (previous != 1 && !(m_value58 > m_threshold5c)) {
        void** group = m_groups10[previous];
        for (unsigned int i = 0; i < 4; ++i, ++group) sub_1401f30c0(*group, 0);
        m_group60 = 1;
        group = m_groups10[1];
        for (unsigned int i = 0; i < 4; ++i, ++group) sub_1401f30c0(*group, 1);
        if (m_extra50) sub_1401f30b0(m_extra50, 1.0f);
    }
    int value = static_cast<int>(m_value58 * 100.0f);
    int divisor = 1;
    for (int i = 3; i >= 0; --i) {
        sub_1401f3090(m_groups10[m_group60][i], (value / divisor) % 10);
        divisor *= 10;
    }
}

void sub_1401f2d00(void* action, int value) {
    QTEBtlTimerHudAction* timer = static_cast<QTEBtlTimerHudAction*>(action);
    for (unsigned int group = 0; group < 2; ++group) {
        void** element = timer->m_groups10[group];
        for (unsigned int i = 0; i < 4; ++i, ++element) {
            sub_1401f30c0(*element, value);
        }
    }
}

void sub_1401f3040(void* element, float elapsed) {
    if (element) {
        QTEBtlHudElementView* view = static_cast<QTEBtlHudElementView*>(element);
        view->m_float0c += elapsed * 60.0f;
    }
}

void sub_1401f3080(void* element, float value) {
    if (element) static_cast<QTEBtlHudElementView*>(element)->m_float0c = value;
}

void sub_1401f3090(void* element, int value) {
    if (element) static_cast<QTEBtlHudElementView*>(element)->m_float08 = static_cast<float>(value);
}

void sub_1401f30b0(void* element, float value) {
    if (element) static_cast<QTEBtlHudElementView*>(element)->m_float08 = value;
}

void sub_1401f30c0(void* element, int value) {
    if (element) {
        Sprite::Sprite* sprite = static_cast<QTEBtlHudElementView*>(element)->m_sprite00;
        if (sprite) sprite->SetVisible(value);
    }
}

// These helpers reuse touched offsets from the action views. Their neutral
// names and parameter views do not assert a recovered original class API.
void sub_1401f2580(void* action, void* const* elements) {
    QTEBtlCommandHudAction* view = static_cast<QTEBtlCommandHudAction*>(action);
    view->m_primary10 = elements[0];
    view->m_word1c = 0;
    view->m_word18 = -1;
    view->m_secondary20 = elements[1];
    view->m_word28 = 0;
    view->vf02(0);
}

void sub_1401f2630(void* action, int value) {
    static_cast<QTEBtlCommandHudAction*>(action)->m_word2c = value;
}

void sub_1401f2840(void* action, float value) {
    QTEBtlGaugeHudAction* view = static_cast<QTEBtlGaugeHudAction*>(action);
    if (view->m_value20 < 1.0f) view->m_value20 = value;
}

void sub_1401f2cf0(void* action, float value) {
    static_cast<QTEBtlTimerHudAction*>(action)->m_value58 = value;
}

void sub_1401f3060(void* element, int value) {
    if (element) static_cast<QTEBtlHudElementView*>(element)->m_float0c = static_cast<float>(value);
}

namespace {
// Minimum touched-field view. Original HUD allocation, ownership and API
// remain unknown; the opaque action storage is used only as a call receiver.
struct QTEBtlHudStateView {
    unsigned char m_opaque00[0x14];
    int m_state14;
    unsigned char m_opaque18[8];
    QTEBtlHudRecordView m_records20[23];
    unsigned char m_opaque5e0[0x200];
    int m_word7e0;
};
static_assert(offsetof(QTEBtlHudStateView, m_state14) == 0x14, "observed state word");
static_assert(offsetof(QTEBtlHudStateView, m_records20) == 0x20, "observed record array");
static_assert(offsetof(QTEBtlHudStateView, m_opaque5e0) == 0x5e0, "observed record span");
static_assert(offsetof(QTEBtlHudStateView, m_word7e0) == 0x7e0, "observed HUD word");

// Minimum touched-field views for the opaque seven-argument call below.
// These are ABI views, not recovered owning classes or allocation sizes.
struct QTEBtlHudVectorView {
    unsigned char m_opaque00[0x20];
    Eva::EmVector m_vector20;
    float m_float30;
    float m_float34;
    float m_float38;
};
struct QTEBtlHudPointerView {
    void* m_pointer00;
    unsigned char m_opaque08[8];
    QTEBtlHudVectorView* m_vector10;
};
struct QTEBtlHudCallView {
    void* m_pointer00;
    unsigned char m_opaque08[0x70];
    QTEBtlHudPointerView* m_pointer78;
    unsigned int m_word80;
};
static_assert(offsetof(QTEBtlHudVectorView, m_vector20) == 0x20, "observed vector");
static_assert(offsetof(QTEBtlHudVectorView, m_float30) == 0x30, "observed scalar");
static_assert(offsetof(QTEBtlHudPointerView, m_vector10) == 0x10, "observed pointer");
static_assert(offsetof(QTEBtlHudCallView, m_pointer00) == 0x00, "observed pointer");
static_assert(offsetof(QTEBtlHudCallView, m_pointer78) == 0x78, "observed pointer");
static_assert(offsetof(QTEBtlHudCallView, m_word80) == 0x80, "observed word");
}

// The shared action type supplies only the observed slot+8 float-call view;
// the complete HUD API and the original subobject ownership remain unknown.
void sub_1401f23b0(void* hud, float elapsed) {
    QTEBtlHudStateView* view = static_cast<QTEBtlHudStateView*>(hud);
    sub_1401f3040(&view->m_records20[2].m_element00, elapsed);
    sub_1401f3040(&view->m_records20[7].m_element00, elapsed);
    sub_1401f3040(&view->m_records20[17].m_element00, elapsed);
    reinterpret_cast<QTEBtlHudActionBase*>(view->m_opaque5e0 + 0xb8)->vf01(elapsed);
    reinterpret_cast<QTEBtlHudActionBase*>(view->m_opaque5e0 + 0x120)->vf01(elapsed);
    reinterpret_cast<QTEBtlHudActionBase*>(view->m_opaque5e0 + 0x148)->vf01(elapsed);
    sub_1401f2b00(view->m_opaque5e0 + 0x178);
}

// This initializes only observed fields and returns the incoming receiver.
// Original construction, allocation and ownership contracts remain unknown.
void* sub_1401f2980(void* action) {
    QTEBtlHudCallView* view = static_cast<QTEBtlHudCallView*>(action);
    view->m_pointer00 = 0;
    sub_1406630e0(static_cast<char*>(action) + 8);
    view->m_pointer78 = 0;
    view->m_word80 = 0;
    return action;
}

void sub_1401f2b00(void* action) {
    QTEBtlHudCallView* view = static_cast<QTEBtlHudCallView*>(action);
    QTEBtlHudPointerView* pointer = view->m_pointer78;
    if (pointer) {
        Eva::EmVector first = Eva::EmMathConst::vZero;
        float scalar = 1.0f;
        Eva::EmVector second = Eva::EmMathConst::vOne;
        if (QTEBtlHudVectorView* vector = pointer->m_vector10) {
            first = vector->m_vector20;
            scalar = vector->m_float30;
            second.x = vector->m_float34;
            second.y = vector->m_float38;
        }
        sub_140663cc0(static_cast<char*>(action) + 8, pointer->m_pointer00,
                      view->m_word80, &first, scalar, &second, 1);
    }
}

void sub_1401f1a30(void* hud, int value) {
    static_cast<QTEBtlHudStateView*>(hud)->m_word7e0 = value;
}

void sub_1401f2550(void* action) {
    QTEBtlCommandHudAction* view = static_cast<QTEBtlCommandHudAction*>(action);
    sub_1401f3060(view->m_secondary20, 0);
    view->m_word28 = 0;
    sub_1401f30c0(view->m_secondary20, 0);
}

void sub_1401f25b0(void* action) {
    QTEBtlCommandHudAction* view = static_cast<QTEBtlCommandHudAction*>(action);
    if (view->m_word2c != 0 && view->m_secondary20) {
        sub_1401f3060(view->m_secondary20, 0);
        view->m_word28 = 1;
        sub_1401f30c0(view->m_secondary20, 1);
    }
}

void sub_1401f1d60(void* hud) {
    QTEBtlHudStateView* view = static_cast<QTEBtlHudStateView*>(hud);
    QTEBtlHudRecordView* first = &view->m_records20[0];
    view->m_records20[2].m_link10 = first;
    view->m_records20[3].m_link10 = first;
    view->m_records20[4].m_link10 = first;
    view->m_records20[5].m_link10 = first;
    view->m_records20[9].m_link10 = first;
    view->m_records20[10].m_link10 = first;
    view->m_records20[11].m_link10 = first;
    view->m_records20[12].m_link10 = first;
    view->m_records20[13].m_link10 = first;
    view->m_records20[14].m_link10 = first;
    view->m_records20[15].m_link10 = first;
    view->m_records20[16].m_link10 = first;
    view->m_records20[8].m_link10 = first;
    view->m_records20[18].m_link10 = first;
    view->m_records20[7].m_link10 = &view->m_records20[1];
}

void sub_1401f1540(void* hud, int state) {
    QTEBtlHudStateView* view = static_cast<QTEBtlHudStateView*>(hud);
    if (view->m_state14 == state) return;
    switch (state) {
    case 0:
        for (long long i = 0; i < 23; ++i) {
            if (static_cast<unsigned long long>(i) <= 22) {
                Sprite::Sprite* sprite = view->m_records20[i].m_element00.m_sprite00;
                if (sprite) sprite->SetVisible(0);
            }
        }
        break;
    case 1: {
        QTEBtlHudRecordView* first = &view->m_records20[0];
        if (first->m_element00.m_sprite00) first->m_element00.m_sprite00->SetVisible(1);
        QTEBtlHudRecordView* second = &view->m_records20[1];
        if (second->m_element00.m_sprite00) second->m_element00.m_sprite00->SetVisible(1);
        if (view->m_records20[2].m_element00.m_sprite00) view->m_records20[2].m_element00.m_sprite00->SetVisible(1);
        if (view->m_records20[7].m_element00.m_sprite00) view->m_records20[7].m_element00.m_sprite00->SetVisible(1);
        view->m_records20[2].m_link10 = first;
        view->m_records20[3].m_link10 = first;
        view->m_records20[4].m_link10 = first;
        view->m_records20[5].m_link10 = first;
        view->m_records20[9].m_link10 = first;
        view->m_records20[10].m_link10 = first;
        view->m_records20[11].m_link10 = first;
        view->m_records20[12].m_link10 = first;
        view->m_records20[13].m_link10 = first;
        view->m_records20[14].m_link10 = first;
        view->m_records20[15].m_link10 = first;
        view->m_records20[16].m_link10 = first;
        view->m_records20[8].m_link10 = first;
        view->m_records20[18].m_link10 = first;
        view->m_records20[7].m_link10 = second;
        break;
    }
    case 2:
        break;
    case 3: {
        sub_1401f2550(view->m_opaque5e0 + 0x148);
        QTEBtlHudRecordView* first = &view->m_records20[19];
        if (first->m_element00.m_sprite00) first->m_element00.m_sprite00->SetVisible(1);
        QTEBtlHudRecordView* second = &view->m_records20[20];
        if (second->m_element00.m_sprite00) second->m_element00.m_sprite00->SetVisible(1);
        QTEBtlHudRecordView* third = &view->m_records20[21];
        if (third->m_element00.m_sprite00) third->m_element00.m_sprite00->SetVisible(1);
        if (view->m_records20[22].m_element00.m_sprite00) view->m_records20[22].m_element00.m_sprite00->SetVisible(1);
        sub_1401f3080(&view->m_records20[1], 100.0f);
        if (view->m_word7e0 != 0) {
            view->m_records20[2].m_link10 = first;
            view->m_records20[3].m_link10 = first;
            view->m_records20[4].m_link10 = second;
            view->m_records20[5].m_link10 = second;
            view->m_records20[9].m_link10 = third;
            view->m_records20[10].m_link10 = third;
            view->m_records20[11].m_link10 = third;
            view->m_records20[12].m_link10 = third;
            view->m_records20[13].m_link10 = third;
            view->m_records20[14].m_link10 = third;
            view->m_records20[15].m_link10 = third;
            view->m_records20[16].m_link10 = third;
            view->m_records20[8].m_link10 = third;
            view->m_records20[18].m_link10 = third;
        } else {
            sub_1401f3080(&view->m_records20[0], 100.0f);
            sub_1401f1d60(hud);
        }
        break;
    }
    default:
        break;
    }
    view->m_state14 = state;
}

}}}
