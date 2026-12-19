#pragma once
#include "XG/Heap.h"
#include "Eva/EmMath.h"
#include "Game/Sprite/Sprite.h"
#include <stddef.h>

namespace XG { namespace Game { namespace Sprite { class Sprite; }}}

namespace XG { namespace Game { namespace Battle {

// Minimum helper receiver view, not a recovered original class or allocation.
// Sprite and element lifetime and ownership remain unreviewed.
struct QTEBtlHudElementView {
    Sprite::Sprite* m_sprite00;
    float m_float08;
    float m_float0c;
};
static_assert(offsetof(QTEBtlHudElementView, m_sprite00) == 0x00, "observed Sprite receiver");
static_assert(offsetof(QTEBtlHudElementView, m_float08) == 0x08, "observed float field");
static_assert(offsetof(QTEBtlHudElementView, m_float0c) == 0x0c, "observed float field");

// Minimum record view for the observed 23-entry, 0x40-stride HUD array.
// The link is an observed record address; ownership and lifetime are unknown.
// The elapsed dispatcher updates records 2, 7 and 17 through the element view.
struct QTEBtlHudRecordView {
    QTEBtlHudElementView m_element00{};
    QTEBtlHudRecordView* m_link10 = 0;
    unsigned char m_opaque18[8];
    Eva::EmVector m_vector20 = Eva::EmMathConst::vZero;
    float m_float30 = 1.0f;
    float m_float34 = 1.0f;
    float m_float38 = 1.0f;
    unsigned char m_opaque3c[4];
};
static_assert(offsetof(QTEBtlHudRecordView, m_link10) == 0x10, "observed link field");
static_assert(offsetof(QTEBtlHudRecordView, m_vector20) == 0x20, "observed vector field");
static_assert(offsetof(QTEBtlHudRecordView, m_float30) == 0x30, "observed scalar field");
static_assert(sizeof(QTEBtlHudRecordView) == 0x40, "observed record stride");


// Minimum action-family view within the QTEBtlHud TU. The base constructor
// clears word08 and installs its table. Gauge construction also clears its
// element links and value20. Command construction clears its links and words,
// and sets word18 to -1. Timer construction clears its group and extra links,
// both floats and group60. Pointee lifetime, ownership, the original API and
// the complete HUD layout remain unreviewed.
class QTEBtlHudActionBase {
public:
    QTEBtlHudActionBase();
    virtual ~QTEBtlHudActionBase();
    virtual void vf01(float elapsed);
    virtual void vf02(int value);
    virtual void vf03(int value); // Observed 32-bit argument; shared target stays opaque.
    virtual int vf04();  // Caller observes a 32-bit result; meaning unproved.

    int m_word08;
    unsigned char m_opaque0c[4];
};

class QTEBtlCommandHudAction : public QTEBtlHudActionBase {
public:
    QTEBtlCommandHudAction();
    ~QTEBtlCommandHudAction() override;
    void vf01(float elapsed) override;
    void vf02(int value) override;

    void* m_primary10;
    int m_word18;
    int m_word1c;
    void* m_secondary20;
    int m_word28;
    int m_word2c;
};

class QTEBtlGaugeHudAction : public QTEBtlHudActionBase {
public:
    QTEBtlGaugeHudAction();
    ~QTEBtlGaugeHudAction() override;
    void vf01(float elapsed) override;
    void vf02(int value) override;

    void* m_primary10;
    void* m_secondary18;
    float m_value20;
};

class QTEBtlTimerHudAction : public QTEBtlHudActionBase {
public:
    QTEBtlTimerHudAction();
    ~QTEBtlTimerHudAction() override;
    void vf01(float elapsed) override;
    void vf02(int value) override;

    void* m_groups10[2][4];
    void* m_extra50;
    float m_value58;
    float m_threshold5c;
    int m_group60;
};

static_assert(offsetof(QTEBtlHudActionBase, m_word08) == 0x08, "observed base word");
static_assert(offsetof(QTEBtlCommandHudAction, m_word18) == 0x18, "observed reset word");
static_assert(offsetof(QTEBtlCommandHudAction, m_word1c) == 0x1c, "observed reset word");
static_assert(sizeof(QTEBtlHudActionBase) == 0x10, "minimum action base view");
static_assert(offsetof(QTEBtlCommandHudAction, m_primary10) == 0x10, "observed offset");
static_assert(offsetof(QTEBtlCommandHudAction, m_secondary20) == 0x20, "observed offset");
static_assert(offsetof(QTEBtlCommandHudAction, m_word28) == 0x28, "observed offset");
static_assert(sizeof(QTEBtlCommandHudAction) == 0x30, "observed member span");
static_assert(offsetof(QTEBtlGaugeHudAction, m_value20) == 0x20, "observed offset");
static_assert(sizeof(QTEBtlGaugeHudAction) == 0x28, "observed member span");
static_assert(offsetof(QTEBtlTimerHudAction, m_extra50) == 0x50, "observed offset");
static_assert(offsetof(QTEBtlTimerHudAction, m_value58) == 0x58, "observed offset");
static_assert(offsetof(QTEBtlTimerHudAction, m_group60) == 0x60, "observed offset");
static_assert(sizeof(QTEBtlTimerHudAction) == 0x68, "observed member span");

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
    QTEBtlHudCallView();
    ~QTEBtlHudCallView();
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

// Minimum HUD layout from the reviewed constructor/cleanup and standalone
// RTTI. Only the destructor is virtual. The caller names below are existing
// guesses; full API, allocation size and ownership remain unreviewed.
struct QTEHudInfo;
class QTEBtlHud {
public:
    QTEBtlHud();
    virtual ~QTEBtlHud() {
        m_word10 = 0;
        for (QTEBtlHudRecordView* record = m_records20;
             record != m_records20 + 23; ++record) {
            if (Sprite::Sprite* sprite = record->m_element00.m_sprite00) {
                delete sprite;
                record->m_element00.m_sprite00 = 0;
            }
        }
    }
    void SetLayout(int layout);           // sub_1401f17b0
    void Hide();                          // sub_1401f19b0
    void ShowPrompt();                    // sub_1401f19d0
    void Pulse();                         // sub_1401f1a00: +0x728
    void SetGauge(float value);           // sub_1401f1a10: +0x700
    void SetTime(float time);             // sub_1401f1a20: +0x698
    void SetResult(int result);           // sub_1401f1a30: +0x7e0
    void Show(const QTEHudInfo& info);    // sub_1401f1fe0
    int GetMode() const;                  // ICF 0x1400431e0: +0x14

    // MSVC supplies the untouched +8 gap as natural vptr padding.
    int m_word10;
    int m_state14;
    unsigned char m_opaque18[8];
    QTEBtlHudRecordView m_records20[23];
    unsigned int m_words5e0[23];
    unsigned int m_words63c[23];
    QTEBtlTimerHudAction m_timer698;
    QTEBtlGaugeHudAction m_gauge700;
    QTEBtlCommandHudAction m_command728;
    QTEBtlHudCallView m_call758;
    int m_word7e0;
};
static_assert(offsetof(QTEBtlHudCallView, m_opaque08) == 8, "opaque service receiver");
static_assert(sizeof(QTEBtlHudCallView) == 0x88, "minimum member view span");
static_assert(offsetof(QTEBtlHud, m_word10) == 0x10, "observed word");
static_assert(offsetof(QTEBtlHud, m_state14) == 0x14, "existing caller state word");
static_assert(offsetof(QTEBtlHud, m_records20) == 0x20, "observed record array");
static_assert(offsetof(QTEBtlHud, m_words5e0) == 0x5e0, "first 92-byte zeroed span");
static_assert(offsetof(QTEBtlHud, m_words63c) == 0x63c, "second 92-byte zeroed span");
static_assert(offsetof(QTEBtlHud, m_timer698) == 0x698, "observed Timer member");
static_assert(offsetof(QTEBtlHud, m_gauge700) == 0x700, "observed Gauge member");
static_assert(offsetof(QTEBtlHud, m_command728) == 0x728, "observed Command member");
static_assert(offsetof(QTEBtlHud, m_call758) == 0x758, "observed opaque call member");
static_assert(offsetof(QTEBtlHud, m_word7e0) == 0x7e0, "observed result word");

}}}
