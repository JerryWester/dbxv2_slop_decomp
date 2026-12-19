#include "Game/Battle/QTEBtlHud.h"
#include "Game/Battle/QTEHudInfo.h"
#include "Game/Sprite/Sprite.h"
#include "Game/Sprite/System.h"
#include "Game/Common/Message/File.h"
#include "Eva/EmMath.h"
#include <algorithm>
#include <cstring>
#include <unordered_map>

namespace XG { namespace Game { namespace Battle {

// Helpers use the minimum element view below and the shared Sprite declaration.
// Original element lifetime, allocation, ownership and complete API stay unknown.
void sub_1401f2d00(void* action, int value);
void sub_1401f3040(void* element, float elapsed);
void sub_1401f3080(void* element, float value);
void sub_1401f3090(void* element, int value);
void sub_1401f30b0(void* element, float value);
void sub_1401f30c0(void* element, int value);
void sub_1401f3060(void* element, int value);
// Only the explicitly prepared receiver is declared; arity and API are opaque.
void sub_14037d9d0(void* receiver);
void sub_1401f2550(void* action);
void sub_1401f1d60(void* hud);
void sub_1401f2b00(void* action);
void sub_1401f1540(void* hud, int state);
void sub_1401f2630(void* action, int value);
void sub_1401f2640(void* action, int type, int buttons);
void sub_1401f2e10(void* action, float value, float threshold);
void sub_1401f2c60(void* action, const void* elements);
// Caller-only views of the previously reviewed CallView helpers.
void sub_1401f2a10(void* action);
void sub_1401f29d0(void* action, int value);
// Reuse Command.cpp's minimal pad/key-configuration view. The providers and
// global contents remain opaque; only their 32-bit caller results are used.
struct CommandControlConfig {
    int GetControlType(); // 0x1402f2460
};
extern CommandControlConfig* g_141568158;
int sub_1402f2440(CommandControlConfig* config);
// Caller-only pointer argument; the helper body and original API are unread.
void sub_1406630e0(void* receiver);
void sub_140663110(void* receiver);
// Caller-only ABI view at external663cc0; its body and original API are unread.
void sub_140663cc0(void* output, void* pointer, unsigned int word,
                   Eva::EmVector* first, float scalar, Eva::EmVector* second,
                   unsigned int flag);
// Shared leaf identity only; its body and original getter name are unreviewed.
extern "C" int shared_vfunc_1402B53C0(void* receiver);

void sub_1401f17e0(void* hud) {
    QTEBtlHud* view = static_cast<QTEBtlHud*>(hud);
    if (view->m_state14 == 0) return;
    QTEBtlHudRecordView* record = view->m_records20;
    const unsigned int* indices = view->m_words5e0;
    for (ptrdiff_t count = 23; count != 0; --count, ++record, ++indices) {
        Sprite::Sprite* sprite = record->m_element00.m_sprite00;
        if (!sprite) continue;
        Eva::EmVector position = record->m_vector20;
        int index = static_cast<int>(*indices);
        float frame = record->m_element00.m_float0c;
        float channel3 = record->m_element00.m_float08;
        float alpha = record->m_float30;
        int visible = shared_vfunc_1402B53C0(sprite);
        QTEBtlHudRecordView* link = record->m_link10;
        float scaleX = record->m_float34;
        float scaleY = record->m_float38;
        if (link) {
            position = position + link->m_vector20;
            alpha *= link->m_float30;
            scaleX *= link->m_float34;
            scaleY *= link->m_float38;
        }
        if (index >= 0 && visible) {
            sprite->DrawSimple(index, frame, &position.x, alpha, 0.0f,
                               scaleX, scaleY, 1.0f, 1.0f, 0,
                               channel3, -1.0f, -1.0f, 0, 0);
        }
    }
}

void sub_1401f1e20(void* hud) {
    QTEBtlHud* view = static_cast<QTEBtlHud*>(hud);
    void* elements[9];
    std::fill_n(elements, 8, static_cast<void*>(0));
    const int first[4] = {9, 10, 11, 12};
    const int second[4] = {13, 14, 15, 16};
    for (int i = 0; i < 4; ++i) elements[i] = &view->m_records20[first[i]];
    for (int i = 0; i < 4; ++i) elements[i + 4] = &view->m_records20[second[i]];
    elements[8] = &view->m_records20[8];
    sub_1401f2c60(&view->m_timer698, elements);
}

// The record defaults and member initialization order are observed. The
// repeated pointer clears and zero fills are retained from the normal body.
QTEBtlHud::QTEBtlHud()
    : m_word10(0), m_state14(0), m_words5e0{}, m_words63c{},
      m_timer698(), m_gauge700(), m_command728(), m_call758() {
    m_word7e0 = 0;
    for (QTEBtlHudRecordView* record = m_records20;
         record != m_records20 + 23; ++record) {
        record->m_element00.m_sprite00 = 0;
    }
    m_word10 = 0;
    for (QTEBtlHudRecordView* record = m_records20;
         record != m_records20 + 23; ++record) {
        if (Sprite::Sprite* sprite = record->m_element00.m_sprite00) {
            delete sprite;
            record->m_element00.m_sprite00 = 0;
        }
    }
    std::memset(m_words5e0, 0, sizeof(m_words5e0));
    std::memset(m_words63c, 0, sizeof(m_words63c));
}


// The existing caller name is a guess. This resets record 17 and links record 18.
void QTEBtlHud::ShowPrompt() {
    sub_1401f3060(&m_records20[17].m_element00, 0);
    m_records20[18].m_link10 = &m_records20[17];
}

// Minimum caller views of the newly reviewed helpers. Their neutral names
// do not assert original API names, ownership or service semantics.
void sub_1401f2a40(void* action, int value) {
    QTEBtlHudCallView* view = static_cast<QTEBtlHudCallView*>(action);
    sub_14037d9d0(view->m_opaque08);
    sub_1401f30c0(view->m_pointer78, value);
}

void sub_1401f27f0(void* action, void* const* elements) {
    QTEBtlGaugeHudAction* view = static_cast<QTEBtlGaugeHudAction*>(action);
    view->m_primary10 = elements[0];
    view->m_secondary18 = elements[1];
    view->m_value20 = 0.0f;
    sub_1401f30c0(view->m_secondary18, 0);
    sub_1401f3080(view->m_secondary18, 0.0f);
    sub_1401f30c0(view->m_secondary18, 0);
}

void sub_1401f2c60(void* action, const void* elements) {
    QTEBtlTimerHudAction* view = static_cast<QTEBtlTimerHudAction*>(action);
    // The input supplies the two groups followed by the extra pointer.
    // Its original nominal type is unknown.
    void* const* links = static_cast<void* const*>(elements);
    std::memcpy(view->m_groups10, links, sizeof(view->m_groups10));
    view->m_extra50 = links[8];
    view->vf02(0);
    view->m_value58 = 0.0f;
}

void sub_1401f28a0(void* action) {
    QTEBtlGaugeHudAction* view = static_cast<QTEBtlGaugeHudAction*>(action);
    view->m_value20 = 0.0f;
    sub_1401f30c0(view->m_secondary18, 0);
    sub_1401f3080(view->m_secondary18, 0.0f);
    sub_1401f30c0(view->m_primary10, 1);
    view->vf03(1);
}

void sub_1401f2d80(void* action, float input) {
    QTEBtlTimerHudAction* view = static_cast<QTEBtlTimerHudAction*>(action);
    int value = static_cast<int>(input * 100.0f);
    int divisor = 1;
    for (ptrdiff_t index = 3; index >= 0; --index) {
        sub_1401f3090(view->m_groups10[view->m_group60][index],
                      (value / divisor) % 10);
        divisor *= 10;
    }
}

void sub_1401f2640(void* action, int type, int buttons) {
    QTEBtlCommandHudAction* view = static_cast<QTEBtlCommandHudAction*>(action);
    sub_1401f3090(view->m_primary10, 0);
    int base = 0;
    int offset = 0;
    if (type != 1) {
        if ((buttons & 0x402) != 0x402) {
            if (buttons & 2) {
                base = 1;
            } else if (buttons & 0x400) {
                base = 3;
            }
        }
    } else {
        base = 2;
    }
    int control = g_141568158->GetControlType();
    int layout = sub_1402f2440(g_141568158);
    if (control == 1 && static_cast<unsigned int>(layout) - 4u <=
                            static_cast<unsigned int>(control)) {
        offset = 4;
    } else if (control == 2) {
        offset = 12;
    }
    view->m_word18 = base;
    view->m_word1c = offset;
    sub_1401f3090(view->m_primary10, base + offset);
    view->vf02(0);
    sub_1401f30c0(view->m_primary10, 1);
}

void sub_1401f2e10(void* action, float value, float threshold) {
    QTEBtlTimerHudAction* view = static_cast<QTEBtlTimerHudAction*>(action);
    view->vf02(1);
    sub_1401f2d00(action, 0);
    void** group = view->m_groups10[view->m_group60];
    for (unsigned int i = 0; i < 4; ++i) {
        sub_1401f30c0(group[i], 0);
    }
    view->m_group60 = 0;
    group = view->m_groups10[0];
    for (unsigned int i = 0; i < 4; ++i) {
        sub_1401f30c0(group[i], 1);
    }
    if (view->m_extra50) sub_1401f30b0(view->m_extra50, 0.0f);
    sub_1401f2d80(action, static_cast<float>(static_cast<int>(value)));
    view->m_value58 = value;
    view->m_threshold5c = threshold;
    view->vf03(1);
}

void QTEBtlHud::Show(const QTEHudInfo& info) {
    if (m_state14 != 0) {
        for (long long i = 0; i < 23; ++i) {
            if (static_cast<unsigned long long>(i) <= 22) {
                Sprite::Sprite* sprite = m_records20[i].m_element00.m_sprite00;
                if (sprite) sprite->SetVisible(0);
            }
        }
        m_state14 = 0;
    }
    for (QTEBtlHudRecordView* record = m_records20;
         record != m_records20 + 23; ++record) {
        record->m_element00.m_float08 = 0.0f;
        record->m_element00.m_float0c = 0.0f;
    }
    if (info.m_flags10 & 1) {
        sub_1401f2e10(&m_timer698, info.m_time04, info.m_time08);
    } else {
        m_timer698.vf03(0);
    }
    if (info.m_flags10 & 2) {
        sub_1401f28a0(&m_gauge700);
    } else {
        m_gauge700.vf03(0);
    }
    sub_1401f2630(&m_command728,
                  (static_cast<unsigned int>(info.m_flags10) >> 2) & 1);
    sub_1401f2640(&m_command728, info.m_type00, info.m_buttons0c);
    m_command728.vf03(1);
    sub_1401f2a10(&m_call758);
    sub_1401f29d0(&m_call758, info.m_layout14);
    sub_1401f2a40(&m_call758, 1);
    m_word7e0 = 0;
    sub_1401f1540(this, 1);
    if (info.m_flags10 & 8) m_records20[18].m_link10 = &m_records20[17];
}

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

// The containing HUD constructs and cleans up this member at +0x758.
// Its +8 service remains opaque; the type name is a minimum source view.
QTEBtlHudCallView::QTEBtlHudCallView() {
    m_pointer00 = 0;
    sub_1406630e0(m_opaque08);
    m_pointer78 = 0;
    m_word80 = 0;
}

QTEBtlHudCallView::~QTEBtlHudCallView() {
    sub_140663110(m_opaque08);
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

// The caller exposes two borrowed resource pointers. This is only the touched
// prefix of its carrier; it is independent of the provisional QTEHudInfo.
namespace {
struct QTEBtlHudResourceView {
    void* m_provider00;
    void* m_auxiliary08;
};
static_assert(offsetof(QTEBtlHudResourceView, m_auxiliary08) == 8, "observed resource pointer");
}

// Four hashed key bytes and the node's DWORD value identify this standard map.
// The original global name and its contents remain unknown.
extern std::unordered_map<unsigned int, unsigned int> g_141581740;

void sub_1401f1a40(void* hud, const void* resources) {
    QTEBtlHud* view = static_cast<QTEBtlHud*>(hud);
    const QTEBtlHudResourceView* resource = static_cast<const QTEBtlHudResourceView*>(resources);
    if (view->m_word10 != 0) return;
    QTEBtlHudRecordView* record = view->m_records20;
    for (ptrdiff_t count = 23; count != 0; --count, ++record) {
        if (!record->m_element00.m_sprite00) {
            Sprite::Sprite* sprite = XG_NEW Sprite::Sprite;
            sprite->Bind(resource->m_provider00, resource->m_auxiliary08);
            sprite->SetFrame(0.0f);
            sprite->SetPaused(1);
            sprite->SetVisible(0);
            record->m_element00.m_sprite00 = sprite;
        }
    }
    for (int key = 0; key < 23; ++key) {
        if (g_141581740.find(key) != g_141581740.end()) {
            view->m_words5e0[key] = g_141581740.at(key);
        }
    }
    view->m_words63c[0] = 1;
    view->m_words63c[1] = 1;
    view->m_words63c[17] = 1;
    view->m_words63c[19] = 1;
    view->m_words63c[20] = 1;
    view->m_words63c[21] = 1;
    view->m_records20[2].m_link10 = &view->m_records20[0];
    view->m_records20[3].m_link10 = &view->m_records20[0];
    view->m_records20[4].m_link10 = &view->m_records20[0];
    view->m_records20[5].m_link10 = &view->m_records20[0];
    view->m_records20[9].m_link10 = &view->m_records20[0];
    view->m_records20[10].m_link10 = &view->m_records20[0];
    view->m_records20[11].m_link10 = &view->m_records20[0];
    view->m_records20[12].m_link10 = &view->m_records20[0];
    view->m_records20[13].m_link10 = &view->m_records20[0];
    view->m_records20[14].m_link10 = &view->m_records20[0];
    view->m_records20[15].m_link10 = &view->m_records20[0];
    view->m_records20[16].m_link10 = &view->m_records20[0];
    view->m_records20[8].m_link10 = &view->m_records20[0];
    view->m_records20[18].m_link10 = &view->m_records20[0];
    view->m_records20[7].m_link10 = &view->m_records20[1];
    sub_1401f1e20(view);
    void* elements[2] = {&view->m_records20[4], &view->m_records20[5]};
    sub_1401f27f0(&view->m_gauge700, elements);
    elements[0] = &view->m_records20[3];
    elements[1] = &view->m_records20[6];
    sub_1401f2580(&view->m_command728, elements);
    view->m_word10 = 1;
}

void sub_1401f2150(void* hud, float elapsed) {
    QTEBtlHud* view = static_cast<QTEBtlHud*>(hud);
    QTEBtlHudRecordView* record = view->m_records20;
    const unsigned int* indices = view->m_words5e0;
    const unsigned int* enabled = view->m_words63c;
    for (ptrdiff_t count = 23; count != 0; --count, ++record, ++indices, ++enabled) {
        if (Sprite::Sprite* sprite = record->m_element00.m_sprite00) sprite->UpdateFrame();
        if (*enabled) {
            float frame = record->m_element00.m_float0c;
            Eva::EmColor color = Eva::EmMathConst::cZero;
            Eva::EmVector scale = Eva::EmMathConst::vOne;
            Sprite::sub_140365d00(&record->m_vector20, &color, &scale, nullptr,
                                  record->m_element00.m_sprite00, static_cast<int>(*indices),
                                  frame, frame, frame, 0);
            record->m_float30 = color.a;
            record->m_float38 = scale.y;
            record->m_float34 = scale.x;
        }
    }
    switch (view->m_state14) {
    case 0:
        break;
    case 1:
        sub_1401f3040(&view->m_records20[0].m_element00, elapsed);
        sub_1401f3040(&view->m_records20[1].m_element00, elapsed);
        sub_1401f23b0(view, elapsed);
        if (!(50.0f > view->m_records20[0].m_element00.m_float0c) && view->m_state14 != 2) {
            view->m_state14 = 2;
        }
        break;
    case 2:
        sub_1401f23b0(view, elapsed);
        break;
    case 3: {
        float time;
        if (view->m_word7e0 != 0) {
            sub_1401f3040(&view->m_records20[19].m_element00, elapsed);
            sub_1401f3040(&view->m_records20[20].m_element00, elapsed);
            sub_1401f3040(&view->m_records20[21].m_element00, elapsed);
            sub_1401f3040(&view->m_records20[22].m_element00, elapsed);
            sub_1401f3040(&view->m_records20[1].m_element00, elapsed);
            time = view->m_records20[19].m_element00.m_float0c;
        } else {
            sub_1401f3040(&view->m_records20[0].m_element00, elapsed);
            sub_1401f3040(&view->m_records20[1].m_element00, elapsed);
            time = view->m_records20[0].m_element00.m_float0c - 100.0f;
        }
        if (time >= 50.0f && view->m_state14 != 0) {
            for (long long i = 0; i < 23; ++i) {
                if (static_cast<unsigned long long>(i) <= 22) {
                    if (Sprite::Sprite* sprite = view->m_records20[i].m_element00.m_sprite00) sprite->SetVisible(0);
                }
            }
            view->m_state14 = 0;
        }
        sub_1401f2b00(&view->m_call758);
        break;
    }
    default:
        break;
    }
}

// Address-only and scalar references observed in the closed callers. Their
// original names, contents and the fixed byte object's extent are unknown.
extern const unsigned char g_140f68388[];
extern const float g_140f8405c;
extern const float g_140f84060;

// Caller-only service contracts. Provider implementations remain unread.
void sub_140663450(void* receiver);
void sub_140663770(void* receiver, const void* data, int value);
int sub_1406634e0(void* receiver);
void sub_1406632c0(void* receiver, const void* data, int first, int second,
                   int third, float fourth, float fifth, int sixth,
                   int seventh, int eighth);

void sub_1401f2a30(void* action) {
    QTEBtlHudCallView* view = static_cast<QTEBtlHudCallView*>(action);
    sub_140663450(view->m_opaque08);
}

void sub_1401f2a10(void* action) {
    QTEBtlHudCallView* view = static_cast<QTEBtlHudCallView*>(action);
    sub_140663770(view->m_opaque08, g_140f68388, 1);
}

void sub_1401f29d0(void* action, int value) {
    QTEBtlHudCallView* view = static_cast<QTEBtlHudCallView*>(action);
    if (view->m_pointer00) {
        const void* text = Common::Message::MsgData::GetText(
            static_cast<const Common::Message::MsgData*>(view->m_pointer00),
            static_cast<unsigned int>(value), 0);
        if (text) sub_140663770(view->m_opaque08, text, 1);
    }
}

void QTEBtlHud::SetLayout(int layout) {
    sub_1401f29d0(&m_call758, layout);
}

// #734 identified this QTEActionFactory HUD-helper callee. It requests state3
// unless the HUD is inactive; the established public name remains a guess.
void QTEBtlHud::Hide() {
    if (m_state14 != 0) sub_1401f1540(this, 3);
}

// #723 identified the +0x728 forward, the tail target of QTERepeatedAction::vf03.
void QTEBtlHud::Pulse() {
    sub_1401f25b0(&m_command728);
}

void QTEBtlHud::SetGauge(float value) {
    sub_1401f2840(&m_gauge700, value);
}

void QTEBtlHud::SetTime(float time) {
    sub_1401f2cf0(&m_timer698, time);
}

void sub_1401f17c0(void* hud) {
    QTEBtlHud* view = static_cast<QTEBtlHud*>(hud);
    if (view->m_state14 != 0) sub_1401f2a30(&view->m_call758);
}

namespace {
// Only this shared input prefix is observed by the wrapper and consumer.
// Its original nominal type, full extent and ownership remain unreviewed.
struct QTEBtlHudCallInputView {
    void* m_pointer00;
    void* m_pointer08;
    unsigned int m_word10;
};
static_assert(offsetof(QTEBtlHudCallInputView, m_pointer08) == 8, "observed pointer");
static_assert(offsetof(QTEBtlHudCallInputView, m_word10) == 16, "observed word");
}

void sub_1401f2a70(void* action, const void* input) {
    QTEBtlHudCallView* view = static_cast<QTEBtlHudCallView*>(action);
    const QTEBtlHudCallInputView* carrier = static_cast<const QTEBtlHudCallInputView*>(input);
    if (carrier->m_pointer00) {
        view->m_pointer00 = carrier->m_pointer00;
        view->m_pointer78 = static_cast<QTEBtlHudPointerView*>(carrier->m_pointer08);
        view->m_word80 = carrier->m_word10;
        void* receiver = view->m_opaque08;
        if (sub_1406634e0(receiver) == 0) {
            sub_1406632c0(receiver, g_140f68388, 1, 1, 2,
                           g_140f84060, g_140f8405c, 1, 0, 0);
        }
    }
}

void sub_1401f1de0(void* hud, void* pointer) {
    QTEBtlHud* view = static_cast<QTEBtlHud*>(hud);
    QTEBtlHudCallInputView input = {pointer, &view->m_records20[18], view->m_words5e0[18]};
    sub_1401f2a70(&view->m_call758, &input);
}

}}}
