#pragma once
#include "XG/Heap.h"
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
    QTEBtlHudElementView m_element00;
    QTEBtlHudRecordView* m_link10;
    unsigned char m_opaque18[0x28];
};
static_assert(offsetof(QTEBtlHudRecordView, m_link10) == 0x10, "observed link field");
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
    virtual void vf03(); // Opaque shared slot; prototype not reviewed.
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

}}}
